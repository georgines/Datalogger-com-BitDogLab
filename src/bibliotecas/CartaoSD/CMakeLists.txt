add_library(CartaoSD STATIC
    src/CartaoSD.cpp
    src/ControladorSpiCartao.cpp
    src/ControladorDmaCartao.cpp
    src/RegistroDepuracao.cpp
    src/DriverCartaoSd.cpp
    src/FatFsPort.cpp
    src/FatFsTempo.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/ff15/source/ff.c
    ${CMAKE_CURRENT_LIST_DIR}/src/ff15/source/ffsystem.c
    ${CMAKE_CURRENT_LIST_DIR}/src/ff15/source/ffunicode.c
)

target_include_directories(CartaoSD PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src
    ${CMAKE_CURRENT_LIST_DIR}/src/ff15/source
)

if(TARGET FreeRTOS)
target_link_libraries(CartaoSD PUBLIC
    pico_stdlib
    hardware_spi
    hardware_dma
    FreeRTOS
)

else()
target_link_libraries(CartaoSD PUBLIC
    pico_stdlib
    hardware_spi
    hardware_dma
)     
endif()