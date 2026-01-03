#ifndef CONTROLADORSPICARTAO_H
#define CONTROLADORSPICARTAO_H

#include <stddef.h>
#include <stdint.h>
#include <hardware/spi.h>
#include "pico/mutex.h"
#include "ControladorDmaCartao.h"

namespace cartao_sd
{

    class ControladorSpiCartao
    {
    public:
        ControladorSpiCartao(
            spi_inst_t *instancia_spi,
            uint8_t gpio_miso,
            uint8_t gpio_mosi,
            uint8_t gpio_sck,
            uint8_t gpio_cs,
            uint32_t frequencia_baixa_hz,
            uint32_t frequencia_alta_hz,
            bool dma_obrigatorio);

        ~ControladorSpiCartao();

        bool configurarHardware();
        volatile bool dmaTransferenciaConcluida;
        static ControladorSpiCartao *instanciaInterrupcao;

        void ajustarFrequenciaBaixa();
        void ajustarFrequenciaAlta();
        void enviarClocksInicializacao();
        void adquirirBarramento();
        static void tratarInterrupcaoDma();
        void lidarInterrupcaoDma();
        void liberarBarramento();
        void desselecionarPulso();
        uint8_t transferirByte(uint8_t dado);
        bool transferirBuffer(const uint8_t *origem, uint8_t *destino, size_t quantidade);
        uint8_t obterGpioCs() const;

    private:
        spi_inst_t *instanciaSpi;
        uint8_t gpioMiso;
        uint8_t gpioMosi;
        uint8_t gpioSck;
        uint8_t gpioCs;
        uint32_t frequenciaBaixaHz;
        uint32_t frequenciaAltaHz;
        bool hardwareInicializado;
        mutex_t mutexAcesso;
        ControladorDmaCartao controladorDma;
        bool dmaConfigurado;
        bool dmaObrigatorio;
        volatile bool dmaInterrupcaoRecebida;
        volatile bool dmaInterrupcaoTratada;

        void selecionar();
        void desselecionar();
        bool configurarCanaisDma();
        bool executarTransferenciaDma(const uint8_t *origem, uint8_t *destino, size_t quantidade);
    };

} // namespace cartao_sd

#endif
