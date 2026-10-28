#pragma once
#include <stdbool.h>

/* 主机测试用例描述，执行器只维护实例数组。 */
typedef struct {
    const char *name;
    bool (*run)(void);
} test_case_t;
