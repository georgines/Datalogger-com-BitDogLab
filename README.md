# DataLogger (RP2040)

Projeto em C++ para Raspberry Pi Pico (RP2040) que lê sensores e registra dados em cartão SD. Usa o Pico SDK e está organizado em bibliotecas por periférico.

## Requisitos

- Raspberry Pi Pico (RP2040)
- Pico SDK (2.2.0)

## Estrutura do repositório

- `main.cpp` — ponto de entrada
- `CMakeLists.txt` — configuração do build
- `src/bibliotecas/` — bibliotecas por periférico (Aht10, BH1750, CartaoSD, PortaSerial, RelogioDS3231)
- `build/` — arquivos gerados pelo CMake/Ninja

