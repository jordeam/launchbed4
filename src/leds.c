#include <stdbool.h>
#include <stdint.h>

#include "cotask.h"

#include "leds.h"

uint32_t led_code_gen(int led, void *env) {
  struct led_code *const lc = env;
  if (lc->max == 5) {
    if (led == 1)
      LEDSTATUS_ON;
    return MS2TICS(1000);
  }
  else if (lc->max > 5) {
    static bool led_on = true;
    if (led_on) {
      if (led == 1)
        LEDSTATUS_ON;
    }
    else {
      if (led == 1)
        LEDSTATUS_OFF;
    }
    led_on = !led_on;
    return MS2TICS(200);
  }
  if (lc->count >= 2 * lc->max) {
    lc->count = 0;
    if (led == 1)
      LEDSTATUS_OFF;
    return MS2TICS(lc->period_ms - 2 * lc->max * lc->time_on_ms);
  }
  else {
    if (lc->count % 2 == 0) {
      if (led == 1)
        LEDSTATUS_ON;
    }
    else {
      if (led == 1)
        LEDSTATUS_OFF;
    }
    lc->count++;
    return MS2TICS(lc->time_on_ms);
  }
}
