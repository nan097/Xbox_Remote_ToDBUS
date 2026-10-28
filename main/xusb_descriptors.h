#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t packet_size;
    uint8_t interval_ms;
    bool has_out_endpoint;
} xusb_endpoint_info_t;

/* 验证接口 0、备用设置 0、FF/5D/01 类型及中断输入端点 81（最大包长 64）。
   读取接口或端点字段之前，先验证描述符长度，防止越界访问。 */
bool xusb_find_endpoints(const uint8_t *config, size_t size, xusb_endpoint_info_t *out);
