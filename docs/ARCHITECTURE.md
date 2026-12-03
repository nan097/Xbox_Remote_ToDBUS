# 文件架构与模块边界

## 目录布局

```text
main/
├── main.c                          # 只保留 app_main 启动入口
├── CMakeLists.txt
├── Kconfig.projbuild               # 工程级配置菜单
└── app/
    ├── include/app/bridge_app.h     # 应用启动接口
    └── src/bridge_app.c             # 初始化、事件协调、周期发送

components/
├── board/
│   ├── CMakeLists.txt
│   ├── include/board/
│   │   ├── board.h                 # 电源和指示灯接口
│   │   └── board_config.h          # 板级 GPIO 定义
│   └── src/board.c
├── protocol/
│   ├── CMakeLists.txt
│   ├── include/protocol/
│   │   ├── xbox_types.h            # 手柄结构体和按键枚举
│   │   ├── xbox_parser.h           # XUSB 报告解析接口
│   │   ├── dbus_types.h            # DBUS 结构体、通道和拨杆枚举
│   │   └── dbus_protocol.h         # DBUS 帧编码接口
│   └── src/
│       ├── xbox_parser.c
│       └── dbus_protocol.c
├── control/
│   ├── CMakeLists.txt
│   ├── include/control/
│   │   ├── gamepad_mapper.h        # 映射配置结构体及映射接口
│   │   ├── rc_types.h              # 状态枚举、配置和状态机结构体
│   │   └── rc_failsafe.h           # 解锁、锁定、超时检查接口
│   └── src/
│       ├── gamepad_mapper.c
│       └── rc_failsafe.c
├── xusb/
│   ├── CMakeLists.txt
│   ├── idf_component.yml           # USB Host 托管依赖
│   ├── include/xusb/
│   │   ├── xusb_host.h             # 回调类型、启动接口
│   │   └── xusb_descriptors.h      # 端点信息结构体及描述符验证接口
│   ├── private_include/
│   │   ├── xusb_config.h           # 接收器标识和端点参数
│   │   └── xusb_host_internal.h    # 私有驱动上下文结构体
│   └── src/
│       ├── xusb_host.c
│       └── xusb_descriptors.c
└── dbus_transport/
    ├── CMakeLists.txt
    ├── include/dbus_transport/dbus_uart.h
    ├── private_include/dbus_uart_config.h
    └── src/dbus_uart.c

tests/
├── include/
│   ├── test_case.h                 # 测试用例结构体
│   └── board_test_types.h          # GPIO 模拟状态结构体
├── mocks/                         # 仅供主机测试的 GPIO/错误码模拟接口
├── core_tests.c                    # 不依赖开发板的协议和控制测试
└── board_tests.c                   # V2.0 引脚、电平和 LED 周期测试
tools/
├── idf.ps1                        # 加载开发环境、执行构建或烧录
└── test-core.ps1                   # 编译和运行主机测试
docs/
├── ARCHITECTURE.md
└── FIRMWARE.md
```

## 依赖方向

```text
main/app ──→ board ──→ GPIO 驱动
         ├─→ xusb ──→ USB Host、esp_timer
         ├─→ control ──→ protocol
         ├─→ dbus_transport ──→ protocol、board、UART 驱动
         ├─→ protocol
         └─→ esp_timer
```

`protocol` 和 `control` 是纯 C 模块，不引用 FreeRTOS、GPIO、UART 或 USB Host 头文件。`xusb_descriptors.c` 也保持纯 C，可独立参加主机测试。应用层连接各组件，组件之间不反向调用应用层，也没有循环依赖。

## 头文件和实现文件约定

- `.h` 定义结构体、枚举、函数声明和配置宏；不在头文件中定义可变全局对象。
- 共享协议类型独立存放在 `xbox_types.h`、`dbus_types.h`；状态机类型放在 `rc_types.h`，避免为了使用类型而引入不必要的函数接口。
- 只在模块内部使用的上下文也放在头文件，但置于 `private_include/`，通过 CMake 的 `PRIV_INCLUDE_DIRS` 限制可见范围。其他组件不得引用 USB 驱动内部上下文。
- `.c` 保存函数实现、私有静态函数、状态实例及常量实例。定义 `static rc_failsafe_t s_rc` 属于状态实例，不是重新定义结构体。
- 跨组件包含路径带模块前缀，例如 `#include "protocol/dbus_types.h"`，避免同名头文件冲突。
- CMake 显式列出源文件和公开/私有依赖；增加文件时修改对应组件自己的构建清单，不把源文件重新堆进 `main`。
- 测试入口只编译协议、控制与描述符解析文件，硬件驱动仍由 ESP-IDF 构建验证。

## 修改功能的位置

| 修改内容 | 位置 |
| --- | --- |
| 板卡 GPIO | `components/board/include/board/board_config.h` |
| USB VID/PID 和端点 | `components/xusb/private_include/xusb_config.h`，同时核对描述符验证规则 |
| XUSB/DBUS 字段 | `components/protocol/include/protocol/*_types.h` 及对应解析/编码实现 |
| 摇杆/拨杆映射 | `components/control/src/gamepad_mapper.c` 和配置菜单 |
| 解锁、失联行为 | `components/control/src/rc_failsafe.c` |
| UART 外设和波特率 | `components/dbus_transport/private_include/dbus_uart_config.h` |
| 上电顺序、任务调度 | `main/app/src/bridge_app.c` |
| 用户可调参数 | `main/Kconfig.projbuild` |
