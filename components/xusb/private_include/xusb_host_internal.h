#pragma once
#include "xusb/xusb_host.h"
#include "usb/usb_host.h"

/* USB 客户端任务独占的内部状态，不向其他组件暴露。 */
typedef struct {
    usb_host_client_handle_t client;
    usb_device_handle_t device;
    usb_transfer_t *transfer;
    xusb_host_callbacks_t callbacks;
    bool candidates[128];
    bool claimed, in_flight, closing, flushed, linked, gone;
    uint8_t address;
    int64_t next_scan_us;
} xusb_driver_t;
