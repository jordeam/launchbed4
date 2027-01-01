#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "pbit.h"
#include "pins.h"

#define LEDSTATUS_ON LOW(LED_GREEN)
#define LEDSTATUS_OFF HIGH(LED_GREEN)

/* struct to pass values to led blink  */
struct led_code {
  int16_t count, max;
  uint16_t time_on_ms, period_ms;
  GPIO_TypeDef *gpio;
  uint32_t bit;
  bool led_on;
  bool inv;
};

extern struct led_code led_status;

uint32_t led_code_gen(void *env);
