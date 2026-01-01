#pragma once
#include "driver/gpio.h"
#include "esp_err.h"

esp_err_t drv2605_init(gpio_num_t sda, gpio_num_t scl);
void drv2605_buzz(uint8_t effect_id);
