idf_component_register(
    SRCS "main.c" "board.c" "bridge_app.c" "xusb_host.c" "xbox_parser.c"
         "gamepad_mapper.c" "dbus_protocol.c" "dbus_uart.c" "rc_failsafe.c" "xusb_descriptors.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_gpio esp_driver_uart esp_timer usb
)
