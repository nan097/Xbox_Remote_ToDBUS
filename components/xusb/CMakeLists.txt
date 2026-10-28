# USB 协议参数和驱动上下文仅通过私有头文件共享。
idf_component_register(
    SRCS "src/xusb_host.c" "src/xusb_descriptors.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "private_include"
    PRIV_REQUIRES usb esp_timer
)
