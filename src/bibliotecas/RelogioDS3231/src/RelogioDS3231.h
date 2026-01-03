#ifndef RelogioDS3231_H
#define RelogioDS3231_H

#include <cstddef>
#include <cstdint>
#include <ctime>

#include "hardware/i2c.h"
#include "pico/types.h"

class HorarioRTC {
public:
    uint8_t obterSegundos() const;
    void definirSegundos(uint8_t valor_segundos);

    uint8_t obterMinutos() const;
    void definirMinutos(uint8_t valor_minutos);

    uint8_t obterHoras() const;
    void definirHoras(uint8_t valor_horas);

    uint8_t obterDiaSemana() const;
    void definirDiaSemana(uint8_t valor_dia_semana);

    uint8_t obterDiaMes() const;
    void definirDiaMes(uint8_t valor_dia_mes);

    uint8_t obterMes() const;
    void definirMes(uint8_t valor_mes);

    uint16_t obterAno() const;
    void definirAno(uint16_t valor_ano);

    bool estaValido() const;
    void definirEstadoValido(bool estado_valido);

    const char *obterDataFormatada() const;
    const char *obterHoraFormatada() const;
    const char *obterDataHoraFormatada() const;

private:
    static constexpr size_t TAMANHO_TEXTO_DATA = 24U;
    static constexpr size_t TAMANHO_TEXTO_HORA = 24U;
    static constexpr size_t TAMANHO_TEXTO_DATA_HORA = 48U;

    uint8_t segundos = 0U;
    uint8_t minutos = 0U;
    uint8_t horas = 0U;
    uint8_t diaSemana = 1U;
    uint8_t diaMes = 1U;
    uint8_t mes = 1U;
    uint16_t ano = 2000U;
    bool leituraValida = false;

    mutable char textoData[TAMANHO_TEXTO_DATA] = {0};
    mutable char textoHora[TAMANHO_TEXTO_HORA] = {0};
    mutable char textoDataHora[TAMANHO_TEXTO_DATA_HORA] = {0};
};

class RelogioDS3231 {
public:
    static constexpr time_t TIMESTAMP_INVALIDO = static_cast<time_t>(-1);

    RelogioDS3231() = default;
    explicit RelogioDS3231(i2c_inst_t *interface_i2c, uint8_t endereco_dispositivo = ENDERECO_PADRAO_DS3231);

    RelogioDS3231 &setarInterfaceI2c(i2c_inst_t *interface_i2c);
    RelogioDS3231 &setarEndereco(uint8_t endereco_dispositivo);

    bool iniciar();

    bool definirHorario(const HorarioRTC &leitura) const;
    bool definirHorario(uint8_t dia_mes, uint8_t mes, uint16_t ano, uint8_t horas, uint8_t minutos, uint8_t segundos) const;
    bool definirHorarioUnix(time_t timestamp_segundos) const;
    static time_t converterRTCParaUnix(uint8_t dia_mes, uint8_t mes, uint16_t ano, uint8_t horas, uint8_t minutos, uint8_t segundos);
    static time_t converterRTCParaUnix(const HorarioRTC &leitura);
    static HorarioRTC converterUnixParaRTC(time_t timestamp_segundos);

    HorarioRTC lerHorario() const;

    bool lerTemperatura(float &temperatura_celsius) const;

private:
    static constexpr uint16_t ANO_BASE = 2000U;
    static constexpr uint8_t INTERVALO_ANO_MAXIMO = 99U;
    static constexpr uint8_t TAMANHO_MAXIMO_BUFFER = 8U;
    static constexpr uint8_t ENDERECO_PADRAO_DS3231 = 0x68U;

    i2c_inst_t *interfaceI2c = nullptr;
    uint8_t enderecoDispositivo = ENDERECO_PADRAO_DS3231;

    bool escreverRegistros(uint8_t registro_inicial, const uint8_t *dados, size_t quantidade) const;
    bool lerRegistros(uint8_t registro_inicial, uint8_t *destino, size_t quantidade) const;
    bool limparFlagOsciladorParado() const;
    bool garantirModoVinteQuatroHoras() const;

    static uint8_t converterParaBcd(uint8_t valor_decimal);
    static uint8_t converterDeBcd(uint8_t valor_bcd);
    static bool validarHorario(const HorarioRTC &leitura);
    static bool ehAnoBissexto(uint16_t ano);
    static uint8_t obterDiasNoMes(uint8_t indice_mes, uint16_t ano);
    static uint8_t calcularDiaSemana(uint8_t dia_mes, uint8_t mes, uint16_t ano);
    static bool montarHorario(uint8_t dia_mes, uint8_t mes, uint16_t ano, uint8_t horas, uint8_t minutos, uint8_t segundos, HorarioRTC &destino);
    static bool calcularTimestampUnix(uint8_t dia_mes, uint8_t mes, uint16_t ano, uint8_t horas, uint8_t minutos, uint8_t segundos, time_t &timestamp_destino);
};

#endif
