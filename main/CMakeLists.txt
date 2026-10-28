idf_component_register(
    SRCS "main.c" "app/src/bridge_app.c"
    INCLUDE_DIRS "app/include"
    PRIV_REQUIRES board protocol control xusb dbus_transport esp_timer
)
