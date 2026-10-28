# 固件架构与实物联调

源码按板级、协议、控制、USB 和 DBUS 传输拆分为独立组件，目录、头文件可见性和依赖方向见 [文件架构](ARCHITECTURE.md)。

## 硬件配置

| 功能 | 参数 |
| --- | --- |
| MCU | ESP32-S3-MINI-1-N8，Flash 8 MB，PSRAM 关闭 |
| Host USB | 内部 PHY，D− GPIO19，D+ GPIO20；不按普通 GPIO 配置 |
| VBUS | GPIO4 高有效，启动时先置低，再打开并等待 100 ms |
| LED_SYS / LED_LINK | GPIO5 / GPIO6，低电平点亮 |
| DBUS | UART1 TX GPIO17；GPIO18 保留不配置 |
| 调试 | UART0 GPIO43/44，CH343P，115200；USB Host 不占用该下载接口 |
| UART 输出 | 100000 baud、8 data、even parity、1 stop、无流控、TX 反相 |

未读取电源 FAULT，也没有软件控制 TPS2116/AP63203；按输入硬件说明实现。固件不会发送手柄振动、LED 或未经抓包确认的初始化命令。

## 并发和 USB 生命周期

USB daemon（优先级 4）运行 `usb_host_lib_handle_events()`；USB client（优先级 5）独占全部设备/端点操作；DBUS task（优先级 6）由 `esp_timer` 每 14 ms 通知一次。定时器回调只发通知，USB 回调只更新状态；UART 输出不在回调或临界区内执行。

应用状态在短临界区内复制，避免两个 CPU 核心读写半帧输入。发送前再次检查解锁状态及解锁代际，避免断连/重新解锁后输出旧会话的快照。极端并发断连时，一帧已经开始发送的 UART 数据可能完成，线路上约 1.98 ms；没有软件 TX 队列积压旧帧。

USB 只接管 VID/PID `045E:028E`、Interface 0 / alt 0、Class/SubClass/Protocol `FF/5D/01`、Interrupt IN `81`、MPS 64。OUT `02` 仅识别、记录，不发送。传输请求分配 64 字节，允许设备返回短包；业务解析只接受实际长度恰好为 20 的 `00 14` 标准报告。不是读取满 64 字节后把每个尾部零都当报告。

端点轮询由 USB 描述符的 `bInterval` 决定。提交失败或传输错误会先锁定输出，再执行 halt → flush → 等待取消回调 → release interface → close device → free transfer。仍然插着的接收器在 1 s 后尝试重新打开；拔出后等待新设备事件。不会直接释放尚未完成的 transfer。非匹配设备/错误描述符被拒绝，等待拔插后重试。

## DBUS 字节约定

| 区域 | 实现 |
| --- | --- |
| bytes 0–5 | ch0/ch1/ch2/ch3，各 11 bit；byte5[7:6]=S1，byte5[5:4]=S2 |
| bytes 6–11 | 鼠标 X/Y/Z，小端有符号 16 bit；当前零 |
| bytes 12–13 | 鼠标左右按钮；当前零 |
| bytes 14–15 | 键盘位图；当前零 |
| bytes 16–17 | 小端 16 bit，默认 1024，可配置为 MC02 需要的值 |

四轴每轴独立死区 3000，死区外重新缩放，保证两个端点 `-32768→364`、`32767→1684`，中心 1024。默认不反转 Y，按 MC02 实测方向配置。LB/RB 映射是直接电平映射，不是按一下循环切换拨杆。

UART 一帧为 18×11 bit，100000 baud 下持续约 1.98 ms；默认帧起始周期约 14 ms。调度延迟时通知合并，不补发历史帧。该实现是 FreeRTOS 任务发送，不承诺硬实时零抖动。

## 解锁和失联

1. 上电未解锁，无 DBUS 输出。
2. 接收器枚举成功只表示 USB 可用；有效报告计数增加才表示收到了可解析控制数据。
3. 新会话需要先观察到 START 松开；随后四轴在死区内、LT/RT=0、LB/RB/BACK 松开时，新按下 START 才解锁。按着 START 插接收器不会自动解锁。
4. BACK 优先于 START。断连、传输错误、UART 错误、有效报告间隔达到 100 ms，均锁定。USB 仍连接、无效包、其他状态包都不能续期。
5. 解锁后若解析出的完整控制状态连续 2 s 完全不变，也会锁定。输入有变化会续期；保持恒定速度/中心而无任何变化也会超时。这是保守的重复旧值防护，并非对无线在线状态的可靠检测；接收器若在无线断开后生成变化数据，该机制不能识别。
6. 后续报告恢复不会自动解锁，仍需重新执行回中 + START。仅晚到的相同报告不能跨过超时继续维持解锁。
7. 锁定不发送中立帧，依赖 MC02 的帧接收超时。MC02 的超时时间与动作没有提供，需在实际接收程序确认；GPIO17 线路噪声也不应被 MC02 当成有效帧续期。

LED_SYS 约 1 Hz 闪烁表示输出任务运行；LED_LINK 未有新鲜报告时灭，有报告未解锁时约 2 Hz 闪烁，解锁时常亮。

## 实机验证顺序

1. 先检查板上 5V/3.3V、GPIO4 使能和 USB-A 电压，使用日志 USB-C 下载；先不驱动负载。
2. XInput 接收器插 USB-A，确认日志 VID/PID、IF0、IN81、64 字节 MPS 和轮询间隔。DInput `04B5:2415` 被忽略是预期行为。
3. 若 `valid` 始终为 0，进入 menuconfig 开启 `DUNEFOX_TRACE_USB`，查看真实 `actual_num_bytes`、开头字节和按键偏移。日志每秒最多 2 包；需精确时序时另用 USB 抓包。
4. 用 START/BACK 验证解锁和锁定，用 LB/RB 验证 S1/S2，用四轴验证范围和方向。标准中心帧、两拨杆下位、末尾 wheel=1024：`00 04 20 00 01 A8 00 00 00 00 00 00 00 00 00 00 00 04`。
5. 逻辑分析仪测 GPIO17：TX 反相后空闲低，100000、8E1、18 字节，约 14 ms 一帧；经过 MC02 的 NPN 反相后再核对接收极性。若接收端定义不同，以接收电路与实际解码为准。
6. 分别测试拔 USB 接收器、关闭手柄但保留接收器、手柄移出距离、接收器重复最后报告、持续恒定操作超过 2 s、反复拔插；记录 UART 何时停止和 MC02 何时停机。
7. 确认 MC02 通道/S1/S2、bytes16–17、停止输出后的超时停机逻辑。需改变映射时，修改 mapper/menuconfig，而不是修改 USB 驱动或 main。

本次已执行 ESP-IDF 6.0.2 完整编译和 PC 纯 C 测试；USB 枚举、真实报告格式、是否需要初始化请求、GPIO 电气、14 ms 线路周期及 MC02 失联动作均未实机验证。5.x 兼容路径未实际编译。

## 参考

- [Microsoft：XUSB 默认 20 字节输入报告](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-xusbi/e79d4543-9614-4db7-9321-f018575e30e3)
- [Espressif：USB Host Library](https://docs.espressif.com/projects/esp-idf/en/release-v5.3/esp32s3/api-reference/peripherals/usb_host.html)
- [Espressif 官方 USB 组件头文件](https://github.com/espressif/esp-usb/blob/master/host/usb/include/usb/usb_host.h)
- [项目所给 DBUS 结构参考](https://bbs.robomaster.com/article/2309)

本实现按提供的字节/硬件规范独立编写，没有复制 Linux GPL 驱动实现。
