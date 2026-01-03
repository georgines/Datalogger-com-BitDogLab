#include "RelogioDS3231.h"

#include <cstdint>
#include <cstdio>
#include <limits>

#include "pico/types.h"

namespace {
static constexpr uint8_t REGISTRO_SEGUNDOS = 0x00U;
static constexpr uint8_t REGISTRO_HORAS = 0x02U;
static constexpr uint8_t REGISTRO_CONTROLE = 0x0EU;
static constexpr uint8_t REGISTRO_STATUS = 0x0FU;
static constexpr uint8_t REGISTRO_TEMP_MSB = 0x11U;

static constexpr uint8_t MASCARA_MODO_DOZE_HORAS = 0x40U;
static constexpr uint8_t MASCARA_INDICADOR_PM = 0x20U;
static constexpr uint8_t MASCARA_OSCILADOR_PARADO = 0x80U;
static constexpr uint8_t MASCARA_DESLIGA_OSCILADOR = 0x80U;
static constexpr uint8_t MASCARA_SAIDA_BBSQW = 0x40U;
static constexpr uint8_t MASCARA_DIA_SEMANA = 0x07U;
static constexpr uint8_t MASCARA_DIA_MES = 0x3FU;
static constexpr uint8_t MASCARA_MES = 0x1FU;
static constexpr uint8_t MASCARA_SEGUNDOS = 0x7FU;
static constexpr uint8_t MASCARA_MINUTOS = 0x7FU;
static constexpr uint8_t MASCARA_HORAS = 0x3FU;

static constexpr uint8_t VALOR_MAX_SEGUNDOS = 60U;
static constexpr uint8_t VALOR_MAX_MINUTOS = 60U;
static constexpr uint8_t VALOR_MAX_HORAS = 24U;
static constexpr uint8_t VALOR_MIN_DIA = 1U;
static constexpr uint8_t VALOR_MAX_DIA = 31U;
static constexpr uint8_t VALOR_MIN_MES = 1U;
static constexpr uint8_t VALOR_MAX_MES = 12U;
static constexpr uint8_t VALOR_MIN_DIA_SEMANA = 1U;
static constexpr uint8_t VALOR_MAX_DIA_SEMANA = 7U;
static constexpr float RESOLUCAO_TEMPERATURA = 0.25F;
static constexpr uint8_t BITS_FRACAO_TEMPERATURA = 6U;
static constexpr uint8_t HORAS_EM_MEIO_DIA = 12U;
static constexpr uint8_t BASE_DECIMAL = 10U;
static constexpr uint8_t DESLOCAMENTO_DEZENAS_BCD = 4U;
static constexpr uint8_t MASCARA_UNIDADES_BCD = 0x0FU;
static constexpr uint16_t ANO_EPOCA_UNIX = 1970U;
static constexpr uint16_t DIAS_ANO_PADRAO = 365U;
static constexpr uint16_t DIAS_ANO_BISSEXTO = 366U;
static constexpr uint32_t SEGUNDOS_POR_MINUTO = 60U;
static constexpr uint32_t SEGUNDOS_POR_HORA = 3600U;
static constexpr uint32_t SEGUNDOS_POR_DIA = 86400U;
static constexpr uint8_t OFFSET_DIA_SEMANA_UNIX = 4U;
static constexpr uint16_t DIVISOR_CEM_ANOS = 100U;
static constexpr uint16_t DIVISOR_QUATROCENTOS_ANOS = 400U;
static constexpr uint8_t DIAS_POR_MES_PADRAO[12U] = {31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U};
static constexpr uint8_t AJUSTE_MES_SAKAMOTO[12U] = {0U, 3U, 2U, 5U, 0U, 3U, 5U, 1U, 4U, 6U, 2U, 4U};
}

uint8_t HorarioRTC::obterSegundos() const {
    return segundos;
}

void HorarioRTC::definirSegundos(uint8_t valor_segundos) {
    segundos = valor_segundos;
}

uint8_t HorarioRTC::obterMinutos() const {
    return minutos;
}

void HorarioRTC::definirMinutos(uint8_t valor_minutos) {
    minutos = valor_minutos;
}

uint8_t HorarioRTC::obterHoras() const {
    return horas;
}

void HorarioRTC::definirHoras(uint8_t valor_horas) {
    horas = valor_horas;
}

uint8_t HorarioRTC::obterDiaSemana() const {
    return diaSemana;
}

void HorarioRTC::definirDiaSemana(uint8_t valor_dia_semana) {
    diaSemana = valor_dia_semana;
}

uint8_t HorarioRTC::obterDiaMes() const {
    return diaMes;
}

void HorarioRTC::definirDiaMes(uint8_t valor_dia_mes) {
    diaMes = valor_dia_mes;
}

uint8_t HorarioRTC::obterMes() const {
    return mes;
}

void HorarioRTC::definirMes(uint8_t valor_mes) {
    mes = valor_mes;
}

uint16_t HorarioRTC::obterAno() const {
    return ano;
}

void HorarioRTC::definirAno(uint16_t valor_ano) {
    ano = valor_ano;
}

bool HorarioRTC::estaValido() const {
    return leituraValida;
}

void HorarioRTC::definirEstadoValido(bool estado_valido) {
    leituraValida = estado_valido;
}

const char *HorarioRTC::obterDataFormatada() const {
    std::snprintf(
        textoData,
        TAMANHO_TEXTO_DATA,
        "Data %02u/%02u/%04u",
        static_cast<unsigned int>(diaMes),
        static_cast<unsigned int>(mes),
        static_cast<unsigned int>(ano));

    return textoData;
}

const char *HorarioRTC::obterHoraFormatada() const {
    std::snprintf(
        textoHora,
        TAMANHO_TEXTO_HORA,
        "Hora %02u:%02u:%02u",
        static_cast<unsigned int>(horas),
        static_cast<unsigned int>(minutos),
        static_cast<unsigned int>(segundos));

    return textoHora;
}

const char *HorarioRTC::obterDataHoraFormatada() const {
    std::snprintf(
        textoDataHora,
        TAMANHO_TEXTO_DATA_HORA,
        "Data %02u/%02u/%04u Hora %02u:%02u:%02u",
        static_cast<unsigned int>(diaMes),
        static_cast<unsigned int>(mes),
        static_cast<unsigned int>(ano),
        static_cast<unsigned int>(horas),
        static_cast<unsigned int>(minutos),
        static_cast<unsigned int>(segundos));

    return textoDataHora;
}

RelogioDS3231::RelogioDS3231(i2c_inst_t *interface_i2c, uint8_t endereco_dispositivo) {
    setarInterfaceI2c(interface_i2c);
    setarEndereco(endereco_dispositivo);
}

RelogioDS3231 &RelogioDS3231::setarInterfaceI2c(i2c_inst_t *interface_i2c) {
    interfaceI2c = interface_i2c;
    return *this;
}

RelogioDS3231 &RelogioDS3231::setarEndereco(uint8_t endereco_dispositivo) {
    enderecoDispositivo = endereco_dispositivo;
    return *this;
}

bool RelogioDS3231::iniciar() {
    bool interface_valida = interfaceI2c != nullptr;
    if (!interface_valida) {
        return false;
    }

    bool status_limpo = limparFlagOsciladorParado();
    if (!status_limpo) {
        return false;
    }

    return garantirModoVinteQuatroHoras();
}

bool RelogioDS3231::definirHorario(const HorarioRTC &leitura) const {
    bool horario_valido = validarHorario(leitura);
    if (!horario_valido) {
        return false;
    }

    uint8_t dados[7U] = {0};
    dados[0] = converterParaBcd(leitura.obterSegundos());
    dados[1] = converterParaBcd(leitura.obterMinutos());
    dados[2] = converterParaBcd(leitura.obterHoras());
    dados[3] = converterParaBcd(static_cast<uint8_t>(leitura.obterDiaSemana() & MASCARA_DIA_SEMANA));
    dados[4] = converterParaBcd(static_cast<uint8_t>(leitura.obterDiaMes() & MASCARA_DIA_MES));
    dados[5] = converterParaBcd(static_cast<uint8_t>(leitura.obterMes() & MASCARA_MES));

    uint16_t diferenca_ano = static_cast<uint16_t>(leitura.obterAno() - ANO_BASE);
    dados[6] = converterParaBcd(static_cast<uint8_t>(diferenca_ano));

    return escreverRegistros(REGISTRO_SEGUNDOS, dados, 7U);
}

bool RelogioDS3231::definirHorario(uint8_t dia_mes, uint8_t mes, uint16_t ano, uint8_t horas, uint8_t minutos, uint8_t segundos) const {
    HorarioRTC leitura_destino;
    bool horario_montado = montarHorario(dia_mes, mes, ano, horas, minutos, segundos, leitura_destino);
    if (!horario_montado) {
        return false;
    }

    return definirHorario(leitura_destino);
}

bool RelogioDS3231::definirHorarioUnix(time_t timestamp_segundos) const {
    HorarioRTC leitura_convertido = converterUnixParaRTC(timestamp_segundos);
    bool conversao_valida = leitura_convertido.estaValido();
    if (!conversao_valida) {
        return false;
    }

    return definirHorario(leitura_convertido);
}

time_t RelogioDS3231::converterRTCParaUnix(uint8_t dia_mes, uint8_t mes, uint16_t ano, uint8_t horas, uint8_t minutos, uint8_t segundos) {
    HorarioRTC leitura_temporaria;
    bool horario_montado = montarHorario(dia_mes, mes, ano, horas, minutos, segundos, leitura_temporaria);
    if (!horario_montado) {
        return TIMESTAMP_INVALIDO;
    }

    time_t timestamp_calculado = static_cast<time_t>(0);
    bool timestamp_ok = calcularTimestampUnix(dia_mes, mes, ano, horas, minutos, segundos, timestamp_calculado);
    if (!timestamp_ok) {
        return TIMESTAMP_INVALIDO;
    }

    return timestamp_calculado;
}

time_t RelogioDS3231::converterRTCParaUnix(const HorarioRTC &leitura) {
    HorarioRTC leitura_validada = leitura;
    uint8_t dia_semana_atual = leitura_validada.obterDiaSemana();
    bool dia_semana_intervalo = dia_semana_atual >= VALOR_MIN_DIA_SEMANA && dia_semana_atual <= VALOR_MAX_DIA_SEMANA;
    if (!dia_semana_intervalo) {
        uint8_t dia_calculado = calcularDiaSemana(
            leitura_validada.obterDiaMes(),
            leitura_validada.obterMes(),
            leitura_validada.obterAno());
        leitura_validada.definirDiaSemana(dia_calculado);
    }

    bool horario_valido = validarHorario(leitura_validada);
    if (!horario_valido) {
        return TIMESTAMP_INVALIDO;
    }

    return converterRTCParaUnix(
        leitura_validada.obterDiaMes(),
        leitura_validada.obterMes(),
        leitura_validada.obterAno(),
        leitura_validada.obterHoras(),
        leitura_validada.obterMinutos(),
        leitura_validada.obterSegundos());
}

HorarioRTC RelogioDS3231::lerHorario() const {
    HorarioRTC leitura_destino;
    uint8_t dados[7U] = {0};
    bool leitura_ok = lerRegistros(REGISTRO_SEGUNDOS, dados, 7U);
    if (!leitura_ok) {
        leitura_destino.definirEstadoValido(false);
        return leitura_destino;
    }

    uint8_t segundos = converterDeBcd(static_cast<uint8_t>(dados[0] & MASCARA_SEGUNDOS));
    uint8_t minutos = converterDeBcd(static_cast<uint8_t>(dados[1] & MASCARA_MINUTOS));
    uint8_t horas_brutas = static_cast<uint8_t>(dados[2] & MASCARA_HORAS);
    uint8_t horas = converterDeBcd(static_cast<uint8_t>(horas_brutas & static_cast<uint8_t>(~MASCARA_MODO_DOZE_HORAS)));
    uint8_t dia_semana = converterDeBcd(static_cast<uint8_t>(dados[3] & MASCARA_DIA_SEMANA));
    uint8_t dia_mes = converterDeBcd(static_cast<uint8_t>(dados[4] & MASCARA_DIA_MES));
    uint8_t mes = converterDeBcd(static_cast<uint8_t>(dados[5] & MASCARA_MES));

    uint8_t ano_bruto = converterDeBcd(dados[6]);
    uint16_t ano = static_cast<uint16_t>(ANO_BASE + ano_bruto);

    leitura_destino.definirSegundos(segundos);
    leitura_destino.definirMinutos(minutos);
    leitura_destino.definirHoras(horas);
    leitura_destino.definirDiaSemana(dia_semana);
    leitura_destino.definirDiaMes(dia_mes);
    leitura_destino.definirMes(mes);
    leitura_destino.definirAno(ano);
    leitura_destino.definirEstadoValido(true);

    return leitura_destino;
}

bool RelogioDS3231::lerTemperatura(float &temperatura_celsius) const {
    uint8_t dados[2U] = {0};
    bool leitura_ok = lerRegistros(REGISTRO_TEMP_MSB, dados, 2U);
    if (!leitura_ok) {
        return false;
    }

    int8_t parte_inteira = static_cast<int8_t>(dados[0]);
    uint8_t fracao_bruta = static_cast<uint8_t>(dados[1] >> BITS_FRACAO_TEMPERATURA);
    float fracao = static_cast<float>(fracao_bruta) * RESOLUCAO_TEMPERATURA;
    float temperatura_total = static_cast<float>(parte_inteira) + fracao;

    temperatura_celsius = temperatura_total;

    return true;
}

bool RelogioDS3231::escreverRegistros(uint8_t registro_inicial, const uint8_t *dados, size_t quantidade) const {
    if (interfaceI2c == nullptr) {
        return false;
    }

    if (dados == nullptr) {
        return false;
    }

    if (quantidade == 0U) {
        return false;
    }

    if (quantidade > TAMANHO_MAXIMO_BUFFER) {
        return false;
    }

    uint8_t buffer[TAMANHO_MAXIMO_BUFFER + 1U] = {0};
    buffer[0] = registro_inicial;

    size_t indice = 0U;
    while (indice < quantidade) {
        buffer[indice + 1U] = dados[indice];
        indice++;
    }

    size_t quantidade_total = quantidade + 1U;
    int resultado_envio = i2c_write_blocking(interfaceI2c, enderecoDispositivo, buffer, quantidade_total, false);
    bool envio_completo = resultado_envio == static_cast<int>(quantidade_total);

    return envio_completo;
}

bool RelogioDS3231::lerRegistros(uint8_t registro_inicial, uint8_t *destino, size_t quantidade) const {
    if (interfaceI2c == nullptr) {
        return false;
    }

    if (destino == nullptr) {
        return false;
    }

    if (quantidade == 0U) {
        return false;
    }

    int resultado_endereco = i2c_write_blocking(interfaceI2c, enderecoDispositivo, &registro_inicial, 1U, true);
    bool endereco_ok = resultado_endereco == 1;
    if (!endereco_ok) {
        return false;
    }

    int resultado_leitura = i2c_read_blocking(interfaceI2c, enderecoDispositivo, destino, quantidade, false);
    bool leitura_completa = resultado_leitura == static_cast<int>(quantidade);

    return leitura_completa;
}

bool RelogioDS3231::limparFlagOsciladorParado() const {
    uint8_t status = 0U;
    bool leitura_status = lerRegistros(REGISTRO_STATUS, &status, 1U);
    if (!leitura_status) {
        return false;
    }

    bool oscilador_parado = (status & MASCARA_OSCILADOR_PARADO) != 0U;
    if (oscilador_parado) {
        uint8_t status_atualizado = static_cast<uint8_t>(status & static_cast<uint8_t>(~MASCARA_OSCILADOR_PARADO));
        bool escrita_status = escreverRegistros(REGISTRO_STATUS, &status_atualizado, 1U);
        if (!escrita_status) {
            return false;
        }
    }

    uint8_t controle = 0U;
    bool leitura_controle = lerRegistros(REGISTRO_CONTROLE, &controle, 1U);
    if (!leitura_controle) {
        return false;
    }

    uint8_t controle_atualizado = static_cast<uint8_t>(controle & static_cast<uint8_t>(~MASCARA_DESLIGA_OSCILADOR));
    controle_atualizado = static_cast<uint8_t>(controle_atualizado & static_cast<uint8_t>(~MASCARA_SAIDA_BBSQW));
    bool controle_igual = controle_atualizado == controle;
    if (controle_igual) {
        return true;
    }

    return escreverRegistros(REGISTRO_CONTROLE, &controle_atualizado, 1U);
}

bool RelogioDS3231::garantirModoVinteQuatroHoras() const {
    uint8_t registro_horas = 0U;
    bool leitura_horas = lerRegistros(REGISTRO_HORAS, &registro_horas, 1U);
    if (!leitura_horas) {
        return false;
    }

    bool modo_doze_horas = (registro_horas & MASCARA_MODO_DOZE_HORAS) != 0U;
    if (!modo_doze_horas) {
        return true;
    }

    uint8_t horas_bcd = static_cast<uint8_t>(registro_horas & MASCARA_HORAS);
    uint8_t horas_decimais = converterDeBcd(horas_bcd);
    uint8_t horas_ajustadas = static_cast<uint8_t>(horas_decimais % HORAS_EM_MEIO_DIA);

    bool periodo_pm = (registro_horas & MASCARA_INDICADOR_PM) != 0U;
    if (periodo_pm) {
        horas_ajustadas = static_cast<uint8_t>(horas_ajustadas + HORAS_EM_MEIO_DIA);
    }

    uint8_t horas_24h = converterParaBcd(horas_ajustadas);

    return escreverRegistros(REGISTRO_HORAS, &horas_24h, 1U);
}

uint8_t RelogioDS3231::converterParaBcd(uint8_t valor_decimal) {
    uint8_t dezenas = static_cast<uint8_t>(valor_decimal / BASE_DECIMAL);
    uint8_t unidades = static_cast<uint8_t>(valor_decimal % BASE_DECIMAL);

    return static_cast<uint8_t>((dezenas << DESLOCAMENTO_DEZENAS_BCD) | unidades);
}

uint8_t RelogioDS3231::converterDeBcd(uint8_t valor_bcd) {
    uint8_t dezenas = static_cast<uint8_t>((valor_bcd >> DESLOCAMENTO_DEZENAS_BCD) & MASCARA_UNIDADES_BCD);
    uint8_t unidades = static_cast<uint8_t>(valor_bcd & MASCARA_UNIDADES_BCD);

    return static_cast<uint8_t>((dezenas * BASE_DECIMAL) + unidades);
}

bool RelogioDS3231::validarHorario(const HorarioRTC &leitura) {
    if (leitura.obterSegundos() >= VALOR_MAX_SEGUNDOS) {
        return false;
    }

    if (leitura.obterMinutos() >= VALOR_MAX_MINUTOS) {
        return false;
    }

    if (leitura.obterHoras() >= VALOR_MAX_HORAS) {
        return false;
    }

    uint8_t dia_semana = leitura.obterDiaSemana();
    bool dia_semana_valido = dia_semana >= VALOR_MIN_DIA_SEMANA && dia_semana <= VALOR_MAX_DIA_SEMANA;
    if (!dia_semana_valido) {
        return false;
    }

    uint8_t mes = leitura.obterMes();
    bool mes_valido = mes >= VALOR_MIN_MES && mes <= VALOR_MAX_MES;
    if (!mes_valido) {
        return false;
    }

    uint16_t ano = leitura.obterAno();
    bool ano_no_intervalo = ano >= ANO_BASE && ano <= static_cast<uint16_t>(ANO_BASE + INTERVALO_ANO_MAXIMO);
    if (!ano_no_intervalo) {
        return false;
    }

    uint8_t indice_mes = static_cast<uint8_t>(mes - 1U);
    uint8_t dias_no_mes = obterDiasNoMes(indice_mes, ano);

    uint8_t dia_mes = leitura.obterDiaMes();
    bool dia_valido = dia_mes >= VALOR_MIN_DIA && dia_mes <= dias_no_mes;
    if (!dia_valido) {
        return false;
    }

    return true;
}

HorarioRTC RelogioDS3231::converterUnixParaRTC(time_t timestamp_segundos) {
    HorarioRTC leitura_destino;
    leitura_destino.definirEstadoValido(false);

    bool timestamp_negativo = timestamp_segundos < static_cast<time_t>(0);
    if (timestamp_negativo) {
        return leitura_destino;
    }

    uint64_t segundos_totais = static_cast<uint64_t>(timestamp_segundos);
    uint64_t segundos_por_dia_64 = static_cast<uint64_t>(SEGUNDOS_POR_DIA);
    uint64_t dias_totais_desde_epoch = segundos_totais / segundos_por_dia_64;
    uint64_t segundos_hoje = segundos_totais % segundos_por_dia_64;

    uint8_t segundos = static_cast<uint8_t>(segundos_hoje % SEGUNDOS_POR_MINUTO);
    uint64_t minutos_totais = segundos_hoje / SEGUNDOS_POR_MINUTO;
    uint8_t minutos = static_cast<uint8_t>(minutos_totais % VALOR_MAX_MINUTOS);
    uint8_t horas = static_cast<uint8_t>(segundos_hoje / SEGUNDOS_POR_HORA);

    uint64_t dias_restantes = dias_totais_desde_epoch;
    uint16_t ano_corrente = ANO_EPOCA_UNIX;
    bool ano_encontrado = false;
    uint16_t ano_limite = static_cast<uint16_t>(ANO_BASE + INTERVALO_ANO_MAXIMO);

    while (!ano_encontrado) {
        bool ano_atingiu_limite = ano_corrente > ano_limite;
        if (ano_atingiu_limite) {
            return leitura_destino;
        }

        bool ano_eh_bissexto = ehAnoBissexto(ano_corrente);
        uint16_t dias_ano = ano_eh_bissexto ? DIAS_ANO_BISSEXTO : DIAS_ANO_PADRAO;
        uint64_t dias_ano_64 = static_cast<uint64_t>(dias_ano);
        bool dias_para_subtrair = dias_restantes >= dias_ano_64;
        if (!dias_para_subtrair) {
            ano_encontrado = true;
        } else {
            dias_restantes = static_cast<uint64_t>(dias_restantes - dias_ano_64);
            ano_corrente = static_cast<uint16_t>(ano_corrente + 1U);
        }
    }

    bool ano_na_faixa_ds3231 = ano_corrente >= ANO_BASE;
    if (!ano_na_faixa_ds3231) {
        return leitura_destino;
    }

    uint8_t indice_mes = 0U;
    bool mes_encontrado = false;
    while (!mes_encontrado) {
        uint8_t dias_mes = obterDiasNoMes(indice_mes, ano_corrente);
        uint64_t dias_mes_64 = static_cast<uint64_t>(dias_mes);

        bool dias_no_mes = dias_restantes < dias_mes_64;
        if (dias_no_mes) {
            mes_encontrado = true;
        } else {
            dias_restantes = static_cast<uint64_t>(dias_restantes - dias_mes_64);
            indice_mes = static_cast<uint8_t>(indice_mes + 1U);
        }
    }

    uint8_t dia_mes = static_cast<uint8_t>(dias_restantes + 1U);
    uint8_t mes = static_cast<uint8_t>(indice_mes + 1U);

    uint64_t dia_semana_modulo = static_cast<uint64_t>(VALOR_MAX_DIA_SEMANA);
    uint64_t dia_semana_soma = static_cast<uint64_t>(dias_totais_desde_epoch + OFFSET_DIA_SEMANA_UNIX);
    uint8_t dia_semana_indice = static_cast<uint8_t>(dia_semana_soma % dia_semana_modulo);
    uint8_t dia_semana_ds3231 = static_cast<uint8_t>(dia_semana_indice + 1U);

    leitura_destino.definirSegundos(segundos);
    leitura_destino.definirMinutos(minutos);
    leitura_destino.definirHoras(horas);
    leitura_destino.definirDiaSemana(dia_semana_ds3231);
    leitura_destino.definirDiaMes(dia_mes);
    leitura_destino.definirMes(mes);
    leitura_destino.definirAno(ano_corrente);
    leitura_destino.definirEstadoValido(true);

    return leitura_destino;
}

bool RelogioDS3231::ehAnoBissexto(uint16_t ano) {
    bool divisivel_por_quatro = (ano % 4U) == 0U;
    if (!divisivel_por_quatro) {
        return false;
    }

    bool divisivel_por_cem = (ano % DIVISOR_CEM_ANOS) == 0U;
    if (!divisivel_por_cem) {
        return true;
    }

    bool divisivel_por_quatrocentos = (ano % DIVISOR_QUATROCENTOS_ANOS) == 0U;
    return divisivel_por_quatrocentos;
}

uint8_t RelogioDS3231::obterDiasNoMes(uint8_t indice_mes, uint16_t ano) {
    uint8_t dias_mes = DIAS_POR_MES_PADRAO[indice_mes];
    bool mes_fevereiro = indice_mes == 1U;
    if (!mes_fevereiro) {
        return dias_mes;
    }

    bool ano_bissexto = ehAnoBissexto(ano);
    if (ano_bissexto) {
        dias_mes = static_cast<uint8_t>(dias_mes + 1U);
    }

    return dias_mes;
}

uint8_t RelogioDS3231::calcularDiaSemana(uint8_t dia_mes, uint8_t mes, uint16_t ano) {
    bool mes_valido = mes >= VALOR_MIN_MES && mes <= VALOR_MAX_MES;
    if (!mes_valido) {
        return VALOR_MIN_DIA_SEMANA;
    }

    uint16_t ano_ajustado = ano;
    bool mes_janeiro_fevereiro = mes < 3U;
    if (mes_janeiro_fevereiro) {
        ano_ajustado = static_cast<uint16_t>(ano_ajustado - 1U);
    }

    uint8_t indice_mes = static_cast<uint8_t>(mes - 1U);
    uint8_t ajuste_mes = AJUSTE_MES_SAKAMOTO[indice_mes];
    uint32_t soma = static_cast<uint32_t>(ano_ajustado + ano_ajustado / 4U - ano_ajustado / 100U + ano_ajustado / 400U + dia_mes + ajuste_mes);
    uint8_t resultado = static_cast<uint8_t>(soma % 7U);

    return static_cast<uint8_t>(resultado + 1U);
}

bool RelogioDS3231::montarHorario(uint8_t dia_mes, uint8_t mes, uint16_t ano, uint8_t horas, uint8_t minutos, uint8_t segundos, HorarioRTC &destino) {
    HorarioRTC temporario;
    temporario.definirDiaMes(dia_mes);
    temporario.definirMes(mes);
    temporario.definirAno(ano);
    temporario.definirHoras(horas);
    temporario.definirMinutos(minutos);
    temporario.definirSegundos(segundos);

    uint8_t dia_semana = calcularDiaSemana(dia_mes, mes, ano);
    temporario.definirDiaSemana(dia_semana);

    bool horario_valido = validarHorario(temporario);
    if (!horario_valido) {
        return false;
    }

    destino = temporario;
    return true;
}

bool RelogioDS3231::calcularTimestampUnix(uint8_t dia_mes, uint8_t mes, uint16_t ano, uint8_t horas, uint8_t minutos, uint8_t segundos, time_t &timestamp_destino) {
    bool ano_minimo = ano >= ANO_EPOCA_UNIX;
    if (!ano_minimo) {
        return false;
    }

    uint16_t ano_limite = static_cast<uint16_t>(ANO_BASE + INTERVALO_ANO_MAXIMO);
    bool ano_maximo = ano <= ano_limite;
    if (!ano_maximo) {
        return false;
    }

    uint64_t dias_totais = 0U;
    uint16_t ano_corrente = ANO_EPOCA_UNIX;
    while (ano_corrente < ano) {
        bool ano_bissexto = ehAnoBissexto(ano_corrente);
        uint16_t dias_ano = ano_bissexto ? DIAS_ANO_BISSEXTO : DIAS_ANO_PADRAO;
        uint64_t dias_ano_64 = static_cast<uint64_t>(dias_ano);
        dias_totais = static_cast<uint64_t>(dias_totais + dias_ano_64);
        ano_corrente = static_cast<uint16_t>(ano_corrente + 1U);
    }

    uint8_t indice_mes = 0U;
    uint8_t mes_limite = static_cast<uint8_t>(mes - 1U);
    while (indice_mes < mes_limite) {
        uint8_t dias_mes = obterDiasNoMes(indice_mes, ano);
        uint64_t dias_mes_64 = static_cast<uint64_t>(dias_mes);
        dias_totais = static_cast<uint64_t>(dias_totais + dias_mes_64);
        indice_mes = static_cast<uint8_t>(indice_mes + 1U);
    }

    uint64_t dias_completos = static_cast<uint64_t>(dia_mes - 1U);
    dias_totais = static_cast<uint64_t>(dias_totais + dias_completos);

    uint64_t segundos_diarios = static_cast<uint64_t>(horas) * SEGUNDOS_POR_HORA;
    segundos_diarios = static_cast<uint64_t>(segundos_diarios + static_cast<uint64_t>(minutos) * SEGUNDOS_POR_MINUTO);
    segundos_diarios = static_cast<uint64_t>(segundos_diarios + segundos);

    uint64_t segundos_from_dias = static_cast<uint64_t>(dias_totais * SEGUNDOS_POR_DIA);
    uint64_t segundos_totais = static_cast<uint64_t>(segundos_from_dias + segundos_diarios);

    uint64_t limite_superior = static_cast<uint64_t>(std::numeric_limits<time_t>::max());
    bool excede_limite = segundos_totais > limite_superior;
    if (excede_limite) {
        return false;
    }

    timestamp_destino = static_cast<time_t>(segundos_totais);

    return true;
}
