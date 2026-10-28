# 板级引脚、电源与指示灯。
idf_component_register(
    SRCS "src/board.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_gpio
)
