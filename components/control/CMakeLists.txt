# 纯 C 控制逻辑：摇杆映射、解锁和失联状态机。
idf_component_register(
    SRCS "src/gamepad_mapper.c" "src/rc_failsafe.c"
    INCLUDE_DIRS "include"
    REQUIRES protocol
)
