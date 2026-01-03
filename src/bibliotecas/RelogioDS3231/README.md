# RelogioDS3231
Biblioteca em C++ para controlar o RTC DS3231 no Raspberry Pi Pico W utilizando o Pico SDK, fornecendo leitura e escrita de data/hora e acesso à temperatura interna do módulo sem interferir na configuração do barramento I2C da aplicação.

## Recursos principais
- Garante o modo 24 horas limpando flags de parada do oscilador sem reconfigurar a I2C já inicializada.
- Define a data e a hora com validação completa de intervalos e meses bissextos.
- Lê data, hora e dia da semana em formato decimal simples para uso direto na aplicação.
- Lê a temperatura interna do DS3231 com resolução de 0,25 °C para monitoramento rápido.
- Exposição em estilo *builder*, permitindo configurar interface I2C e endereço antes da inicialização.
- Aceita ajuste do relógio usando `HorarioRTC` completo ou diretamente por um timestamp UNIX.
- Oferece conversões públicas entre data/hora (via `HorarioRTC` ou campos individuais) e timestamp UNIX para sincronizar com servidores externos.

## Requisitos
- Raspberry Pi Pico W (RP2040) ou compatível.
- Pico SDK 2.2.0.
- Toolchain GCC fornecida pela extensão Pico SDK Support.
- Barramento I2C com o DS3231 conectado aos pinos definidos na aplicação (padrão GP0/GP1 com I2C0).

## Como adicionar ao projeto
1. Copie a pasta `RelogioDS3231` para a raiz do seu projeto.
2. No `CMakeLists.txt` principal, inclua a biblioteca e faça o link:

```cmake
add_subdirectory(RelogioDS3231)

target_link_libraries(main
    RelogioDS3231
)
```

## Exemplo rápido de uso
```cpp
#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"

#include "RelogioDS3231.h"

#define INTERFACE_I2C i2c0
#define PINO_SDA 0U
#define PINO_SCL 1U
#define FREQUENCIA_I2C 100000U
#define INTERVALO_LEITURA_MS 1000U

int main() {
  stdio_init_all();

  i2c_init(INTERFACE_I2C, FREQUENCIA_I2C);
  gpio_set_function(PINO_SDA, GPIO_FUNC_I2C);
  gpio_set_function(PINO_SCL, GPIO_FUNC_I2C);
  gpio_pull_up(PINO_SDA);
  gpio_pull_up(PINO_SCL);

  RelogioDS3231 relogio(INTERFACE_I2C);
  bool iniciou = relogio.iniciar();
  if (!iniciou) {
    printf("DS3231 nao iniciou\n");
    while (true) {
      sleep_ms(INTERVALO_LEITURA_MS);
    }
  }

  while (true) {
    HorarioRTC leitura = relogio.lerHorario();
    if (leitura.estaValido()) {
      printf("%s\n", leitura.obterDataHoraFormatada());
    }

    float temperatura_c = 0.0F;
    if (relogio.lerTemperatura(temperatura_c)) {
      printf("Temperatura RTC %.2f C\n", static_cast<double>(temperatura_c));
    }

    sleep_ms(INTERVALO_LEITURA_MS);
  }
}
```

## Documentação da API
- `class HorarioRTC`
  - Utilize `definir*` (`definirSegundos`, `definirMes`, `definirAno` etc.) para preencher os dados antes de gravar no RTC.
  - Utilize `obter*`, `estaValido()` e os métodos de texto (`obterDataFormatada()`, `obterHoraFormatada()`, `obterDataHoraFormatada()`) para ler e exibir os valores retornados por `lerHorario()`.
- `RelogioDS3231`
  ### Construtores
  - `RelogioDS3231()` – Mantém o estilo builder clássico, exigindo chamadas `setar*` antes de `iniciar()`.
  - `RelogioDS3231(i2c_inst_t *interface, uint8_t endereco = 0x68U)` – Registra a interface e permite informar o endereço no próprio construtor. Se o endereço não for passado, o padrão 0x68 é aplicado automaticamente.

  ### Métodos principais
  - `setarInterfaceI2c(i2c_inst_t *interface)` – Define qual I2C do RP2040 será utilizada, útil mesmo após usar os construtores.
    ```cpp
    relogio.setarInterfaceI2c(i2c0); // i2c0 já deve ter sido inicializada via i2c_init
    ```

  - `setarEndereco(uint8_t endereco)` – Ajusta o endereço I2C do módulo (padrão 0x68).
    ```cpp
    relogio.setarEndereco(0x69U); // use ao trabalhar com DS3231 configurado em outro endereço
    ```

  - `iniciar()` – Usa a I2C já configurada para limpar flags e garantir modo 24h sem reconfigurar o barramento.
    ```cpp
    bool iniciou = relogio.iniciar(); // só prossiga se retornar true
    ```

  - `definirHorario(const HorarioRTC &leitura)` – Escreve novo horário após validar intervalos.
    ```cpp
    HorarioRTC horario_manual;
    horario_manual.definirAno(2025U);
    horario_manual.definirMes(1U);
    horario_manual.definirDiaMes(1U);
    horario_manual.definirDiaSemana(3U);
    horario_manual.definirHoras(12U);
    horario_manual.definirMinutos(0U);
    horario_manual.definirSegundos(0U);
    relogio.definirHorario(horario_manual);
    ```

  - `definirHorario(dia, mes, ano, hora, minuto, segundo)` – Permite configurar diretamente usando valores crus (ano em formato YYYY), calculando dia da semana automaticamente.
    ```cpp
    relogio.definirHorario(1U, 1U, 2025U, 12U, 0U, 0U); // fornece campos individuais
    ```

  - `definirHorarioUnix(time_t timestamp_segundos)` – Converte um timestamp UNIX (UTC) para `HorarioRTC`, aplicando o ajuste automaticamente.
    ```cpp
    const time_t TIMESTAMP_SNTP = static_cast<time_t>(1735689600LL);
    relogio.definirHorarioUnix(TIMESTAMP_SNTP); // timestamp retornado por servidor SNTP
    ```

  - `converterRTCParaUnix(...)` – Disponível nas variantes com campos crus ou `HorarioRTC`; retorna o timestamp UNIX convertido (tipo `time_t`) ou `TIMESTAMP_INVALIDO` quando a data não é aceita.
    ```cpp
    time_t ts_a_partir_de_campos = RelogioDS3231::converterRTCParaUnix(1U, 1U, 2025U, 12U, 0U, 0U);
    time_t ts_a_partir_do_objeto = RelogioDS3231::converterRTCParaUnix(horario_manual);
    ```

  - `converterUnixParaRTC(time_t timestamp)` – Traduz um timestamp para `HorarioRTC` e seta `estaValido()` para indicar sucesso, útil para normalizar leituras externas.
    ```cpp
    const time_t TIMESTAMP_CONVERSAO = static_cast<time_t>(1735689600LL);
    HorarioRTC horario_conversao = RelogioDS3231::converterUnixParaRTC(TIMESTAMP_CONVERSAO);
    ```

  - `lerHorario()` – Retorna um `HorarioRTC` com os valores atuais e flag `estaValido()` indicando sucesso.
    ```cpp
    HorarioRTC agora = relogio.lerHorario();
    ```

  - `lerTemperatura(float &temperatura_celsius)` – Lê a temperatura interna do DS3231.
    ```cpp
    float temperatura_c = 0.0F;
    relogio.lerTemperatura(temperatura_c);
    ```

  - Para montar manualmente um horário específico (por exemplo, para debugar fuso ou dia da semana), utilize `HorarioRTC` ou a sobrecarga numérica de `definirHorario`. Para carregar a hora de servidores SNTP ou APIs, prefira `definirHorarioUnix` e as funções `converter*Unix`, pois evitam cálculos repetidos na aplicação e garantem validação completa.

- Configure a interface I2C (init, pinos e pull-ups) antes de chamar `iniciar`, pois a biblioteca não altera o hardware.
- Utilize sempre `setarInterfaceI2c` antes de `iniciar`, garantindo que o ponteiro seja válido.
- Prefira atualizar o relógio apenas quando houver necessidade real para prolongar a vida útil da EEPROM interna do módulo.
- Após alterações de horário, aguarde alguns milissegundos antes de ler novamente para garantir estabilidade no barramento.


## Autor
https://github.com/georgines
