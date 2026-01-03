#include "ControladorSpiCartao.h"
#include <string.h>
#include <hardware/dma.h>
#include <hardware/gpio.h>
#include <hardware/structs/spi.h>
#include "pico/stdlib.h"
#include "RegistroDepuracao.h"

namespace cartao_sd
{

    namespace
    {
        constexpr uint8_t VALOR_SPI_OCIOSO = 0xFFu;
    }

    ControladorSpiCartao *ControladorSpiCartao::instanciaInterrupcao = nullptr;

    ControladorSpiCartao::ControladorSpiCartao(
        spi_inst_t *instancia_spi,
        uint8_t gpio_miso,
        uint8_t gpio_mosi,
        uint8_t gpio_sck,
        uint8_t gpio_cs,
        uint32_t frequencia_baixa_hz,
        uint32_t frequencia_alta_hz,
        bool dma_obrigatorio)
        : instanciaSpi(instancia_spi),
          gpioMiso(gpio_miso),
          gpioMosi(gpio_mosi),
          gpioSck(gpio_sck),
          gpioCs(gpio_cs),
          frequenciaBaixaHz(frequencia_baixa_hz),
          frequenciaAltaHz(frequencia_alta_hz),
          hardwareInicializado(false),
          dmaConfigurado(false),
          dmaObrigatorio(dma_obrigatorio),
          dmaTransferenciaConcluida(false),
          dmaInterrupcaoRecebida(false),
          dmaInterrupcaoTratada(false)
    {
        mutex_init(&mutexAcesso);
    }

    ControladorSpiCartao::~ControladorSpiCartao()
    {
        controladorDma.desabilitarInterrupcao();
        if (instanciaInterrupcao == this)
        {
            instanciaInterrupcao = nullptr;
        }
    }

    bool ControladorSpiCartao::configurarHardware()
    {
        if (hardwareInicializado)
        {
            if (dmaObrigatorio && !dmaConfigurado)
            {
                dmaConfigurado = configurarCanaisDma();
                if (!dmaConfigurado)
                {
                    return false;
                }
            }

            return true;
        }

        gpio_init(gpioCs);
        gpio_set_dir(gpioCs, GPIO_OUT);
        gpio_put(gpioCs, 1);

        spi_init(instanciaSpi, frequenciaBaixaHz);
        gpio_set_function(gpioMiso, GPIO_FUNC_SPI);
        gpio_set_function(gpioMosi, GPIO_FUNC_SPI);
        gpio_set_function(gpioSck, GPIO_FUNC_SPI);
        spi_set_format(instanciaSpi, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

        hardwareInicializado = true;

        if (dmaObrigatorio)
        {
            dmaConfigurado = configurarCanaisDma();
            if (!dmaConfigurado)
            {
                return false;
            }
        }
        else
        {
            dmaConfigurado = false;
        }
        return true;
    }

    void ControladorSpiCartao::ajustarFrequenciaBaixa()
    {
        if (!hardwareInicializado)
        {
            return;
        }

        spi_set_baudrate(instanciaSpi, frequenciaBaixaHz);
    }

    void ControladorSpiCartao::ajustarFrequenciaAlta()
    {
        if (!hardwareInicializado)
        {
            return;
        }

        spi_set_baudrate(instanciaSpi, frequenciaAltaHz);
    }

    void ControladorSpiCartao::enviarClocksInicializacao()
    {
        if (!hardwareInicializado)
        {
            return;
        }

        gpio_put(gpioCs, 1);

        uint8_t sequencia[10];
        memset(sequencia, VALOR_SPI_OCIOSO, sizeof(sequencia));
        transferirBuffer(sequencia, nullptr, sizeof(sequencia));
    }

    void ControladorSpiCartao::selecionar()
    {
        gpio_put(gpioCs, 0);
        transferirByte(VALOR_SPI_OCIOSO);
    }

    void ControladorSpiCartao::desselecionar()
    {
        gpio_put(gpioCs, 1);
        transferirByte(VALOR_SPI_OCIOSO);
    }

    void ControladorSpiCartao::adquirirBarramento()
    {
        mutex_enter_blocking(&mutexAcesso);
        selecionar();
    }

    void ControladorSpiCartao::liberarBarramento()
    {
        desselecionar();
        mutex_exit(&mutexAcesso);
    }

    void ControladorSpiCartao::desselecionarPulso()
    {
        desselecionar();
        sleep_us(2);
        selecionar();
    }

    uint8_t ControladorSpiCartao::transferirByte(uint8_t dado)
    {
        if (dmaObrigatorio)
        {
            uint8_t recebido_dma = VALOR_SPI_OCIOSO;
            if (transferirBuffer(&dado, &recebido_dma, 1u))
            {
                return recebido_dma;
            }

            return VALOR_SPI_OCIOSO;
        }

        uint8_t recebido = 0u;
        spi_write_read_blocking(instanciaSpi, &dado, &recebido, 1);
        return recebido;
    }

    bool ControladorSpiCartao::transferirBuffer(const uint8_t *origem, uint8_t *destino, size_t quantidade)
    {
        if (quantidade == 0)
        {
            return true;
        }

        if (origem == nullptr && destino == nullptr)
        {
            return false;
        }

        if (dmaObrigatorio)
        {
            if (!dmaConfigurado)
            {
                return false;
            }

            if (!executarTransferenciaDma(origem, destino, quantidade))
            {
                return false;
            }

            return true;
        }

        const uint8_t *ponteiro_origem = origem;
        uint8_t *ponteiro_destino = destino;
        size_t indice = 0;

        while (indice < quantidade)
        {
            uint8_t dado_envio = VALOR_SPI_OCIOSO;
            if (ponteiro_origem != nullptr)
            {
                dado_envio = ponteiro_origem[indice];
            }

            uint8_t recebido = VALOR_SPI_OCIOSO;
            spi_write_read_blocking(instanciaSpi, &dado_envio, &recebido, 1);

            if (ponteiro_destino != nullptr)
            {
                ponteiro_destino[indice] = recebido;
            }

            indice = indice + 1;
        }

        return true;
    }

    uint8_t ControladorSpiCartao::obterGpioCs() const
    {
        return gpioCs;
    }

    bool ControladorSpiCartao::configurarCanaisDma()
    {
        if (dmaConfigurado)
        {
            return true;
        }
        int requisicao_tx = spi_get_dreq(instanciaSpi, true);
        int requisicao_rx = spi_get_dreq(instanciaSpi, false);

        bool configurou = controladorDma.configurar(requisicao_tx, requisicao_rx);
        if (!configurou)
        {
            return false;
        }

        bool configurou_irq = controladorDma.configurarInterrupcao(DMA_IRQ_0, &ControladorSpiCartao::tratarInterrupcaoDma);
        if (configurou_irq)
        {
            instanciaInterrupcao = this;
            LOG_CARTAO_SD("[SPI] IRQ DMA configurada com sucesso.\n");
        }
        else
        {
            controladorDma.desabilitarInterrupcao();
            LOG_CARTAO_SD("[SPI] IRQ DMA nao configurada, usando caminho bloqueante.\n");
        }

        dmaConfigurado = true;
        return true;
    }

    bool ControladorSpiCartao::executarTransferenciaDma(const uint8_t *origem, uint8_t *destino, size_t quantidade)
    {
        if (!dmaConfigurado || quantidade == 0)
        {
            return false;
        }

        bool incrementar_origem = origem != nullptr;
        bool incrementar_destino = destino != nullptr;

        volatile void *registro_dados = reinterpret_cast<volatile void *>(&spi_get_hw(instanciaSpi)->dr);

        bool configurou_transferencia = controladorDma.configurarTransferencia(origem,
                                                                               incrementar_origem,
                                                                               destino,
                                                                               incrementar_destino,
                                                                               quantidade,
                                                                               registro_dados);
        if (!configurou_transferencia)
        {
            return false;
        }

        dmaTransferenciaConcluida = false;
        dmaInterrupcaoRecebida = false;
        dmaInterrupcaoTratada = false;
        controladorDma.limparMascaraInterrupcaoRegistrada();
        controladorDma.processarInterrupcao();
        controladorDma.limparMascaraInterrupcaoRegistrada();

        LOG_CARTAO_SD("[SPI] Transferencia DMA iniciada (%u bytes, origem=%p, destino=%p).\n",
                      static_cast<unsigned>(quantidade),
                      origem,
                      destino);

        controladorDma.iniciarTransferencia();

        if (controladorDma.interrupcaoAtiva())
        {
            LOG_CARTAO_SD("[SPI] Aguardando IRQ de conclusao.\n");
            while (!dmaTransferenciaConcluida)
            {
                tight_loop_contents();
            }
            LOG_CARTAO_SD("[SPI] Loop de espera por IRQ finalizado.\n");
        }
        else
        {
            controladorDma.aguardarConclusao();
            dmaTransferenciaConcluida = true;
            LOG_CARTAO_SD("[SPI] Transferencia concluida via espera bloqueante.\n");
        }

        uint32_t mascara_irq = controladorDma.obterMascaraInterrupcaoRegistrada();
        controladorDma.processarInterrupcao();

        if (controladorDma.interrupcaoAtiva())
        {
            LOG_CARTAO_SD("[SPI] IRQ recebida=%d tratada=%d (mascara=0x%08lx).\n",
                          dmaInterrupcaoRecebida ? 1 : 0,
                          dmaInterrupcaoTratada ? 1 : 0,
                          static_cast<unsigned long>(mascara_irq));
            if (!dmaInterrupcaoRecebida)
            {
                LOG_CARTAO_SD("[SPI] Nenhuma IRQ pendente detectada apos transferencia.\n");
            }
        }

        return true;
    }

    void ControladorSpiCartao::tratarInterrupcaoDma()
    {
        ControladorSpiCartao *controlador = instanciaInterrupcao;
        if (controlador == nullptr)
        {
            return;
        }

        controlador->lidarInterrupcaoDma();
    }

    void ControladorSpiCartao::lidarInterrupcaoDma()
    {
        bool houve_interrupcao = controladorDma.processarInterrupcao();
        if (!houve_interrupcao)
        {
            return;
        }

        dmaInterrupcaoRecebida = true;

        int canal_tx = controladorDma.obterCanalTx();
        int canal_rx = controladorDma.obterCanalRx();

        bool tx_ativo = (canal_tx >= 0) ? dma_channel_is_busy(canal_tx) : false;
        bool rx_ativo = (canal_rx >= 0) ? dma_channel_is_busy(canal_rx) : false;

        if (!tx_ativo && !rx_ativo)
        {
            dmaTransferenciaConcluida = true;
            dmaInterrupcaoTratada = true;
        }
    }

}
