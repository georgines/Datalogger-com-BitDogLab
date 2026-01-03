add_library(RelogioDS3231 STATIC
    src/RelogioDS3231.cpp
)

target_include_directories(RelogioDS3231 PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/src
)

target_link_libraries(RelogioDS3231 PUBLIC
    pico_stdlib
    hardware_i2c
    hardware_gpio
)
