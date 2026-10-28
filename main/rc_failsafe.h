#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "xbox_parser.h"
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
/* 纯 C 状态机：由调用方保证互斥访问，并传入单调递增的微秒时间。 */
void rc_failsafe_init(rc_failsafe_t *rc, const rc_failsafe_config_t *config);
void rc_failsafe_link(rc_failsafe_t *rc, bool connected);
void rc_failsafe_update(rc_failsafe_t *rc, const xbox_state_t *input, int64_t now_us);
void rc_failsafe_poll(rc_failsafe_t *rc, int64_t now_us);
void rc_failsafe_disarm(rc_failsafe_t *rc, rc_status_t reason);
const char *rc_status_name(rc_status_t status);
