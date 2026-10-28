#pragma once
#include "control/rc_types.h"

/* 纯 C 状态机：由调用方保证互斥访问，并传入单调递增的微秒时间。 */
void rc_failsafe_init(rc_failsafe_t *rc, const rc_failsafe_config_t *config);
void rc_failsafe_link(rc_failsafe_t *rc, bool connected);
void rc_failsafe_update(rc_failsafe_t *rc, const xbox_state_t *input, int64_t now_us);
void rc_failsafe_poll(rc_failsafe_t *rc, int64_t now_us);
void rc_failsafe_disarm(rc_failsafe_t *rc, rc_status_t reason);
const char *rc_status_name(rc_status_t status);
