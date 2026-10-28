#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
typedef struct {
    /* 回调在 USB 客户端任务中执行，不得阻塞或调用 USB 接口。 */
    void (*on_report)(const uint8_t *data, size_t size, void *context);
    void (*on_link)(bool connected, void *context);
    void *context;
} xusb_host_callbacks_t;
/* 单接收器常驻服务，启动时复制回调配置，支持拔出后重新连接。 */
esp_err_t xusb_host_start(const xusb_host_callbacks_t *callbacks);
