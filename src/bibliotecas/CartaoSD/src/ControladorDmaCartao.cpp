#include "ControladorDmaCartao.h"
#include <hardware/structs/dma.h>
#include "RegistroDepuracao.h"

namespace cartao_sd
{

    ControladorDmaCartao::CanalDma::CanalDma()
        : identificador(-1),
          configuracao(dma_channel_get_default_config(0))
    {
    }

    constexpr uint8_t ControladorDmaCartao::VALOR_OCIOSO;

    ControladorDmaCartao::ControladorDmaCartao()
        : canaisConfigurados(false),
          interrupcaoConfigurada(false),
          numeroIrqConfigurado(0u),
          tratadorConfigurado(nullptr),
          byteDescarte(0u),
          mascaraInterrupcaoRegistrada(0u)
    {
    }

    ControladorDmaCartao::~ControladorDmaCartao()
    {
        desabilitarInterrupcaoCanais();
        liberarRecursos();
    }

    bool ControladorDmaCartao::configurar(int dreq_tx, int dreq_rx)
    {
        if (canaisConfigurados)
        {
            return true;
        }

        canalTx.identificador = dma_claim_unused_channel(false);
        if (canalTx.identificador < 0)
        {
            LOG_CARTAO_SD("[DMA] Falha ao reservar canal TX.\n");
            return false;
        }

        canalRx.identificador = dma_claim_unused_channel(false);
        if (canalRx.identificador < 0)
        {
            dma_channel_unclaim(canalTx.identificador);
            canalTx.identificador = -1;
            LOG_CARTAO_SD("[DMA] Falha ao reservar canal RX.\n");
            return false;
        }

        canalTx.configuracao = dma_channel_get_default_config(canalTx.identificador);
        channel_config_set_transfer_data_size(&canalTx.configuracao, DMA_SIZE_8);
        channel_config_set_dreq(&canalTx.configuracao, dreq_tx);
        channel_config_set_read_increment(&canalTx.configuracao, false);
        channel_config_set_write_increment(&canalTx.configuracao, false);

        canalRx.configuracao = dma_channel_get_default_config(canalRx.identificador);
        channel_config_set_transfer_data_size(&canalRx.configuracao, DMA_SIZE_8);
        channel_config_set_dreq(&canalRx.configuracao, dreq_rx);
        channel_config_set_read_increment(&canalRx.configuracao, false);
        channel_config_set_write_increment(&canalRx.configuracao, false);

        canaisConfigurados = true;
        LOG_CARTAO_SD("[DMA] Canais configurados: TX=%d RX=%d.\n", canalTx.identificador, canalRx.identificador);
        return true;
    }

    bool ControladorDmaCartao::configurarTransferencia(
        const uint8_t *origem,
        bool incrementar_origem,
        uint8_t *destino,
        bool incrementar_destino,
        size_t quantidade,
        volatile void *registro_dados)
    {
        if (!canaisConfigurados || quantidade == 0 || registro_dados == nullptr)
        {
            return false;
        }

        dma_channel_config configuracao_tx = canalTx.configuracao;
        dma_channel_config configuracao_rx = canalRx.configuracao;

        bool incrementar_origem_dma = incrementar_origem;
        bool incrementar_destino_dma = incrementar_destino;

        const uint8_t *origem_dma = origem;
        if (origem_dma == nullptr)
        {
            origem_dma = &VALOR_OCIOSO;
            incrementar_origem_dma = false;
        }

        uint8_t *destino_dma = destino;
        if (destino_dma == nullptr)
        {
            destino_dma = &byteDescarte;
            incrementar_destino_dma = false;
        }

        channel_config_set_read_increment(&configuracao_tx, incrementar_origem_dma);
        channel_config_set_write_increment(&configuracao_rx, incrementar_destino_dma);

        dma_channel_configure(
            canalRx.identificador,
            &configuracao_rx,
            reinterpret_cast<void *>(destino_dma),
            registro_dados,
            quantidade,
            false);

        dma_channel_configure(
            canalTx.identificador,
            &configuracao_tx,
            registro_dados,
            origem_dma,
            quantidade,
            false);

        return true;
    }

    void ControladorDmaCartao::iniciarTransferencia() const
    {
        if (!canaisConfigurados)
        {
            return;
        }

        dma_start_channel_mask((1u << canalTx.identificador) | (1u << canalRx.identificador));
    }

    void ControladorDmaCartao::aguardarConclusao() const
    {
        if (!canaisConfigurados)
        {
            return;
        }

        dma_channel_wait_for_finish_blocking(canalTx.identificador);
        dma_channel_wait_for_finish_blocking(canalRx.identificador);
    }

    bool ControladorDmaCartao::configurarInterrupcao(uint numero_irq, irq_handler_t tratador)
    {
        if (!canaisConfigurados || tratador == nullptr)
        {
            LOG_CARTAO_SD("[DMA] Configuracao de IRQ ignorada (canais=%d tratador=%p).\n", canaisConfigurados, reinterpret_cast<const void *>(tratador));
            return false;
        }

        desabilitarInterrupcaoCanais();

        numeroIrqConfigurado = numero_irq;
        tratadorConfigurado = tratador;

        dma_channel_acknowledge_irq0(canalTx.identificador);
        dma_channel_acknowledge_irq0(canalRx.identificador);
        dma_channel_set_irq0_enabled(canalTx.identificador, true);
        dma_channel_set_irq0_enabled(canalRx.identificador, true);

        irq_add_shared_handler(numero_irq, tratador, PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
        irq_set_enabled(numero_irq, true);

        interrupcaoConfigurada = true;
        LOG_CARTAO_SD("[DMA] IRQ configurada em DMA_IRQ_%u.\n", static_cast<unsigned>(numero_irq));
        return true;
    }

    void ControladorDmaCartao::desabilitarInterrupcao()
    {
        desabilitarInterrupcaoCanais();
    }

    bool ControladorDmaCartao::estaConfigurado() const
    {
        return canaisConfigurados;
    }

    int ControladorDmaCartao::obterCanalTx() const
    {
        return canalTx.identificador;
    }

    int ControladorDmaCartao::obterCanalRx() const
    {
        return canalRx.identificador;
    }

    bool ControladorDmaCartao::interrupcaoAtiva() const
    {
        return interrupcaoConfigurada;
    }

    bool ControladorDmaCartao::processarInterrupcao()
    {
        mascaraInterrupcaoRegistrada = 0u;

        if (!canaisConfigurados || !interrupcaoConfigurada)
        {
            return false;
        }

        uint32_t mascara_canais = 0u;
        if (canalTx.identificador >= 0)
        {
            mascara_canais |= (1u << canalTx.identificador);
        }
        if (canalRx.identificador >= 0)
        {
            mascara_canais |= (1u << canalRx.identificador);
        }

        uint32_t pendentes = dma_hw->ints0 & mascara_canais;
        if (pendentes == 0u)
        {
            return false;
        }

        dma_hw->ints0 = pendentes;
        mascaraInterrupcaoRegistrada = pendentes;
        return true;
    }

    uint32_t ControladorDmaCartao::obterMascaraInterrupcaoRegistrada() const
    {
        return mascaraInterrupcaoRegistrada;
    }

    void ControladorDmaCartao::limparMascaraInterrupcaoRegistrada()
    {
        mascaraInterrupcaoRegistrada = 0u;
    }

    void ControladorDmaCartao::liberarRecursos()
    {
        if (canalTx.identificador >= 0)
        {
            dma_channel_unclaim(canalTx.identificador);
            canalTx.identificador = -1;
        }

        if (canalRx.identificador >= 0)
        {
            dma_channel_unclaim(canalRx.identificador);
            canalRx.identificador = -1;
        }

        canaisConfigurados = false;
    }

    void ControladorDmaCartao::desabilitarInterrupcaoCanais()
    {
        if (!interrupcaoConfigurada)
        {
            return;
        }

        dma_channel_set_irq0_enabled(canalTx.identificador, false);
        dma_channel_set_irq0_enabled(canalRx.identificador, false);

        dma_channel_acknowledge_irq0(canalTx.identificador);
        dma_channel_acknowledge_irq0(canalRx.identificador);

        if (tratadorConfigurado != nullptr)
        {
            irq_remove_handler(numeroIrqConfigurado, tratadorConfigurado);
        }

        irq_set_enabled(numeroIrqConfigurado, false);

        mascaraInterrupcaoRegistrada = 0u;

        tratadorConfigurado = nullptr;
        interrupcaoConfigurada = false;
    }

}
