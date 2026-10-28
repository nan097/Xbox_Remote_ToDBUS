#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "protocol/xbox_types.h"

typedef enum {
    RC_DISCONNECTED, RC_WAIT_ARM, RC_ACTIVE, RC_REPORT_TIMEOUT,
    RC_ACTIVITY_TIMEOUT, RC_MANUAL_STOP, RC_OUTPUT_ERROR,
} rc_status_t;
typedef struct {
    int64_t report_timeout_us, activity_timeout_us;
    uint16_t neutral_deadzone;
} rc_failsafe_config_t;
typedef struct {
    rc_failsafe_config_t config;
    xbox_state_t input;
    int64_t last_report_us, last_change_us;
    bool receiver_connected, have_report, armed;
    rc_status_t status;
    uint32_t valid_reports;
    uint32_t arm_generation; /* 每次解锁或从解锁转为锁定时递增，区分控制会话。 */
} rc_failsafe_t;
