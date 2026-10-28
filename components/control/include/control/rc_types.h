#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "protocol/xbox_types.h"

typedef enum {
    RC_DISCONNECTED, RC_WAIT_INPUT, RC_ACTIVE, RC_REPORT_TIMEOUT,
    RC_ACTIVITY_TIMEOUT, RC_OUTPUT_ERROR, RC_STARTUP,
} rc_status_t;
typedef struct {
    int64_t report_timeout_us, activity_timeout_us;
} rc_failsafe_config_t;
typedef struct {
    rc_failsafe_config_t config;
    xbox_state_t input;
    int64_t last_report_us, last_change_us;
    bool receiver_connected, have_report, armed;
    bool startup_pending; /* 上电尚未收到手柄数据时，允许发送中立帧。 */
    bool activity_latched; /* 可选重复输入保护触发后，等待真实输入变化。 */
    rc_status_t status;
    uint32_t valid_reports;
    uint32_t arm_generation; /* 每次解锁或从解锁转为锁定时递增，区分控制会话。 */
} rc_failsafe_t;
