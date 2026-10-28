# DBUS 串口传输；协议类型公开，板级和 UART 驱动依赖保持私有。
idf_component_register(
    SRCS "src/dbus_uart.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "private_include"
    REQUIRES protocol
    PRIV_REQUIRES board esp_driver_uart
)
