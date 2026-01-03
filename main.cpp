#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/time.h"
#include "hardware/i2c.h"
#include "BH1750.h"
#include "Aht10.h"
#include "CartaoSD.h"
#include "PortaSerial.h"
#include "RelogioDS3231.h"

#define INTERFACE_I2C i2c0
#define PINO_SDA 0U
#define PINO_SCL 1U
#define FREQUENCIA_I2C 100000U
#define INTERVALO_LEITURA_MS 1000U

#define SPI_CARTAO spi0
#define PINO_SPI_MISO_CARTAO 16u
#define PINO_SPI_MOSI_CARTAO 19u
#define PINO_SPI_SCK_CARTAO 18u
#define PINO_SPI_CS_CARTAO 17u
#define DMA_CARTAO_OBRIGATORIO true

#define INTERFACE_UART uart1
#define TAXA_BPS_UART 115200u
#define PINO_UART_TX 8u
#define PINO_UART_RX 9u


#define NOME_ARQUIVO_LOG "datalogger.txt"
#define TAMANHO_LINHA_BUFFER 128u
#define TAMANHO_STRING_DADOS TAMANHO_LINHA_BUFFER

#define ATRASO_ESCRITA_LOG_MS 4999u
#define ATRASO_LOOP_PRINCIPAL_MS 1u

struct DadosAmbiente
{
    float temperatura;
    float umidade;
    float luminosidade;
};

bool timer_registro_callback(repeating_timer_t *rt)
{
    if (rt && rt->user_data)
    {
        volatile bool *flag = (volatile bool *)rt->user_data;
        *flag = true;
    }
    return true;
}

bool escreverRegistroNoArquivo(CartaoSD &cartao, const char *nome_arquivo, const char *dados)
{

    ArquivoSd arquivo_log = cartao.abrir(nome_arquivo, MODO_ESCRITA | MODO_ACRESCENTAR);
    bool arquivo_aberto = arquivo_log.estaAberto();
    if (!arquivo_aberto)
    {
        printf("Falha ao abrir o arquivo %s\n", nome_arquivo);
        return false;
    }

    bool escrita_realizada = arquivo_log.escreverTexto(dados);
    bool sincronizado = arquivo_log.sincronizar();
    arquivo_log.fechar();

    bool falha_escrita = (!escrita_realizada) || (!sincronizado);
    if (falha_escrita)
    {
        printf("Falha ao gravar no arquivo %s\n", nome_arquivo);
        return false;
    }

    return true;
}

void lerRegistrosDoArquivo(CartaoSD &cartao, const char *nome_arquivo)
{
    ArquivoSd arquivo_log = cartao.abrir(nome_arquivo, MODO_LEITURA);
    bool arquivo_aberto = arquivo_log.estaAberto();
    if (!arquivo_aberto)
    {
        printf("Falha ao abrir o arquivo %s para leitura\n", nome_arquivo);
        return;
    }

    char buffer[TAMANHO_LINHA_BUFFER];
    while (!arquivo_log.estaNoFim())
    {
        bool linha_lida = arquivo_log.lerLinha(buffer, sizeof(buffer));
        if (linha_lida)
        {
            printf("Registro: %s", buffer);
            continue;
        }
        printf("Falha ao ler linha do arquivo %s\n", nome_arquivo);
        break;
    }

    arquivo_log.fechar();
}

int main()
{
    PortaSerial porta_serial(INTERFACE_UART, TAXA_BPS_UART, PINO_UART_TX, PINO_UART_RX);
    porta_serial.iniciar();
    printf("Inicializando datalogger...\n");

    i2c_init(INTERFACE_I2C, FREQUENCIA_I2C);
    gpio_set_function(PINO_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PINO_SCL, GPIO_FUNC_I2C);

    CartaoSD cartao(SPI_CARTAO, PINO_SPI_MISO_CARTAO, PINO_SPI_MOSI_CARTAO, PINO_SPI_SCK_CARTAO, PINO_SPI_CS_CARTAO, DMA_CARTAO_OBRIGATORIO);
    cartao.iniciarSpi();
    if (!cartao.montarSistemaArquivos())
    {
        printf("Falha ao montar o sistema de arquivos do cartão SD\n");
        return -1;
    }

    BH1750 sensorLuz(INTERFACE_I2C, PINO_SDA, PINO_SCL);
    sensorLuz.inicializarSensor();

    Aht10 sensorClima(INTERFACE_I2C, PINO_SDA, PINO_SCL);
    sensorClima.inicializar();

    RelogioDS3231 relogio(INTERFACE_I2C);
    relogio.iniciar();

    bool log_automatico = true;

    volatile bool registro_periodico_flag = false;

    repeating_timer_t registro_timer;
    if (!add_repeating_timer_ms(ATRASO_ESCRITA_LOG_MS, timer_registro_callback, (void *)&registro_periodico_flag, &registro_timer))
    {
        printf("Falha ao criar timer repetitivo\n");
    }

    while (true)
    {

        if (porta_serial.haDadosDisponiveis())
        {
            char comando;
            porta_serial.lerCaractere(comando);
            switch (comando)
            {
            case 'r':
                log_automatico = true;
                printf("Registro automático ativado.\n");
                break;
            case 'p':
                log_automatico = false;
                printf("Registro automático pausado.\n");
                break;
            case 'l':
                printf("Lendo registros do arquivo:\n");
                lerRegistrosDoArquivo(cartao, NOME_ARQUIVO_LOG);
                break;
            default:
                break;
            }
        }

        if (registro_periodico_flag && sensorClima.disponivel() && log_automatico)
        {
            registro_periodico_flag = false;
            DadosAmbiente dados{};
            dados.luminosidade = sensorLuz.lerIntensidadeLuminosaLux();
            dados.temperatura = sensorClima.obterTemperaturaCelsius();
            dados.umidade = sensorClima.obterUmidadeRelativa();
            HorarioRTC horario = relogio.lerHorario();

            const char *horario_str = horario.obterDataHoraFormatada();
            char dados_str[TAMANHO_STRING_DADOS];
            sprintf(dados_str, "%s Temp: %.2f C, Umi: %.2f %%, Lum: %.2f lux\n", horario_str, dados.temperatura, dados.umidade, dados.luminosidade);

            printf("Dados lidos: %s", dados_str);
            escreverRegistroNoArquivo(cartao, NOME_ARQUIVO_LOG, dados_str);
        }

        sleep_ms(ATRASO_LOOP_PRINCIPAL_MS);
    }
}
