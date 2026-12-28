#pragma once
#include "esp_err.h"
#include "esp_timer.h"

typedef enum
{
    PWR_ACTIVE = 0,
    PWR_IDLE,
    PWR_SLEEP
} power_state_t;

esp_err_t power_manager_init();