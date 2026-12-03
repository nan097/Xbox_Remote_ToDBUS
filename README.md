# DuneFox：飞智沙漠狐 XInput → MC02 DBUS

ESP32-S3-MINI-1-N8，8 MB Flash，无 PSRAM。固件全部使用 C 语言；`main.c` 只保留应用启动入口。

当前硬件为 **遥控器板 V2.0**：USB 供电使能 GPIO21、连接灯 GPIO13（高有效）、DBUS TX GPIO17、CH340C 调试 UART0。默认发送周期为 10 ms，完整接线与状态灯定义见 [V2.0 板级说明](docs/BOARD_V2.md)。

数据链路：原装 2.4 GHz 接收器 → USB Host → XUSB 解析 → 输入新鲜度检查 → 摇杆/按键/扳机映射 → 18 字节自定义 DBUS → GPIO17。接收协议以 [DF-DBUS v2](docs/DBUS_PROTOCOL.md) 为准。

## 编译、烧录与使用

从 GitHub 首次克隆时，将 `.vscode/settings.example.json` 和 `.vscode/c_cpp_properties.example.json` 分别复制为去掉 `.example` 的文件名，再通过 ESP-IDF 扩展选择本机 SDK。包含本机路径的实际配置不提交到仓库。`tools/idf.ps1` 当前使用开发机 EIM 激活脚本；其他电脑可修改其 `$activation` 路径，或直接在 ESP-IDF 终端运行 `idf.py build`、`idf.py -p COM端口 flash monitor`。

1. VS Code 打开此文件夹，按 `Ctrl+Shift+B` 编译。
2. USB-C 接 CH340C 下载/日志接口；手柄接收器接板上的 USB-A，设置为 **XInput 模式**。
3. “终端 → 运行任务 → ESP32-S3: Flash and Monitor”，填写真实 COM 端口；日志为 UART0、115200。
4. 观察日志确认 `045e:028e ready` 和有效报告计数持续增加。
5. 上电自动发送中立帧，首次收到有效手柄报告后自动转为实时控制，不需要 START 或回中操作。
6. START/BACK 均作为普通按键发送；运行中断连或无有效报告达到 100 ms 会停发，重新收到合法报告自动恢复。UART 输出故障需重启排查。
7. `Ctrl+]` 退出串口监视器。

上电等待首份手柄数据期间发送中立帧；发生断连或运行中报告超时后**停止发送**，依赖 MC02 自身的接收超时保护。默认已关闭“输入不变 2 s 停发”，恒定控制量可以持续输出；仍需实测接收器无线失联后是否重复旧数据。详见 [固件架构和联调说明](docs/FIRMWARE.md)。

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\idf.ps1 build
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\idf.ps1 -p COM5 flash monitor
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\idf.ps1 menuconfig
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\test-core.ps1
```

COM5 只是示例。menuconfig 的 **DuneFox XUSB to DBUS bridge** 菜单可配置死区、方向、拨杆状态、发送周期、超时、末两字节和原始 USB 包日志。

## 默认映射

| 输入 | DBUS 输出 |
| --- | --- |
| RX / RY / LX / LY | ch0 / ch1 / ch2 / ch3；364～1684，中心 1024 |
| LB / RB | S1 / S2；按住上位 1，释放下位 2 |
| START / BACK | 按键位图 bit4 / bit5，不控制发送开关 |
| LT / RT | bytes6–7 / bytes8–9，小端 16 位存储 0～255 的扳机力度 |
| ABXY、方向键、摇杆按下、LB/RB 等 | bytes14–15 的 16 位手柄按键位图，沿用 XUSB 按钮位序 |
| bytes10–13 | 保留，全零 |
| Wheel / Reserved | 默认 1024；MC02 若按保留字节处理，可设为 0 |

## 源码分工

| 文件 | 职责 |
| --- | --- |
| `main/main.c` | 启动入口 |
| `main/app/` | 应用初始化、线程间状态同步、10 ms 发送任务 |
| `components/board/` | V2.0 引脚、USB VBUS 电源、高有效状态灯 |
| `components/xusb/` | USB 枚举、描述符验证、异步接收、热插拔与资源清理 |
| `components/protocol/` | XUSB/DBUS 数据类型、标准报告解析、18 字节 DBUS 打包 |
| `components/control/` | 摇杆/按键/扳机映射、死区、方向、自动输出与失联状态机 |
| `components/dbus_transport/` | UART1、100000、8E1、TX 反相发送 |
| `tests/core_tests.c` | 可在 PC 运行的纯 C 测试 |

每个组件独立维护 `CMakeLists.txt`，公开头文件放在 `include/组件名/`，内部头文件放在 `private_include/`，函数实现放在 `src/`。结构体和枚举定义在 `.h` 中；`.c` 只定义函数、常量和状态实例。完整目录与依赖约定见 [文件架构](docs/ARCHITECTURE.md)。

## 环境与验证范围

实际验证环境为现有 **ESP-IDF 6.0.2 + 官方 espressif/usb 1.6.0 + Python 3.13.9**，依赖版本记录于 `dependencies.lock`。需求中的 ESP-IDF 5.x 按 **5.3 及以上**保留接口兼容：5.x 使用内置 `usb`，6.x 自动下载独立组件；没有在 5.x 环境实际编译验证。若切换 SDK，请使用独立构建目录并重新解析依赖。

Python 安装于用户标准目录；ESP-IDF 虚拟环境位于 `D:\Espressif\tools\python\v6.0.2\venv`，均不在项目内。当前 `tools/idf.ps1` 和 VS Code 设置选择 `D:\esp\v6.0.2\esp-idf`。

本机 C 测试覆盖解析、全部 int16 摇杆值、1 万组 DBUS 独立解码、全部 65536 种按键组合与扳机力度、自动输出、失联恢复、可选重复报告保护、重连和描述符边界。测试脚本可接 `-Compiler` 指定主机 GCC/TCC；本机使用 `tests/.tools/tcc/tcc.exe` 便携编译器，不替换 ESP32 工具链。

固件输出为 `build/dunefox_remote.bin`，烧录时还需引导程序及分区表，建议使用上面的 `idf.ps1 ... flash` 或 VS Code 任务。编译/本机测试通过不代表已完成手柄、USB 电气和 MC02 实机联调。
