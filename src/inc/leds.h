#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "pbit.h"
#include "pins.h"

#define LEDSTATUS_ON LOW(LED1)
#define LEDSTATUS_OFF HIGH(LED1)

/* struct to pass values to led blink  */
struct led_code {
  int16_t count, max;
  uint16_t time_on_ms, period_ms;
};

extern struct led_code led1;

uint32_t led_status_blink(void *env);
uint32_t led_code_gen(int led, void *env);
