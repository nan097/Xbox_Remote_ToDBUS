# 纯 C 协议解析和编码，不依赖硬件驱动。
idf_component_register(
    SRCS "src/xbox_parser.c" "src/dbus_protocol.c"
    INCLUDE_DIRS "include"
)
