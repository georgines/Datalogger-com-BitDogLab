#ifndef CONTROLADORDMACARTAO_H
#define CONTROLADORDMACARTAO_H

#include <stddef.h>
#include <stdint.h>
#include <hardware/dma.h>
#include <hardware/irq.h>

namespace cartao_sd
{

    class ControladorDmaCartao
    {
    public:
        ControladorDmaCartao();
        ~ControladorDmaCartao();

        bool configurar(int dreq_tx, int dreq_rx);
        bool configurarTransferencia(
            const uint8_t *origem,
            bool incrementar_origem,
            uint8_t *destino,
            bool incrementar_destino,
            size_t quantidade,
            volatile void *registro_dados);
        void iniciarTransferencia() const;
        void aguardarConclusao() const;
        bool configurarInterrupcao(uint numero_irq, irq_handler_t tratador);
        void desabilitarInterrupcao();
        bool estaConfigurado() const;
        int obterCanalTx() const;
        int obterCanalRx() const;
        bool interrupcaoAtiva() const;
        bool processarInterrupcao();
        uint32_t obterMascaraInterrupcaoRegistrada() const;
        void limparMascaraInterrupcaoRegistrada();

    private:
        struct CanalDma
        {
            int identificador;
            dma_channel_config configuracao;
            CanalDma();
        };

        CanalDma canalTx;
        CanalDma canalRx;
        bool canaisConfigurados;
        bool interrupcaoConfigurada;
        uint numeroIrqConfigurado;
        irq_handler_t tratadorConfigurado;
        uint8_t byteDescarte;
        volatile uint32_t mascaraInterrupcaoRegistrada;
        static constexpr uint8_t VALOR_OCIOSO = 0xFFu;

        void liberarRecursos();
        void desabilitarInterrupcaoCanais();
    };

}

#endif
