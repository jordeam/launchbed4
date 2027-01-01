#include <stdbool.h>
#include <stdint.h>

#include "cotask.h"

#include "leds.h"

uint32_t led_code_gen(void *env) {
  struct led_code *const lc = env;
  if (lc->max == 5) {
    // ON
    lc->gpio->BSRR = lc->bit << (lc->inv ? 16 : 0);
    return MS2TICS(lc->period_ms);
  }
  else if (lc->max > 5) {
    if (lc->led_on) {
      // ON
      lc->gpio->BSRR = lc->bit << (lc->inv ? 16 : 0);
    }
    else {
        // OFF
        lc->gpio->BSRR = lc->bit << (lc->inv ? 0 : 16);
    }
    lc->led_on = !lc->led_on;
    return MS2TICS(2 * lc->time_on_ms);
  }
  if (lc->count >= 2 * lc->max) {
    lc->count = 0;
    // OFF 
    lc->gpio->BSRR = lc->bit << (lc->inv ? 0 : 16);
    return MS2TICS(lc->period_ms - 2 * lc->max * lc->time_on_ms);
  }
  else {
    if (lc->count % 2 == 0) {
      // ON
      lc->gpio->BSRR = lc->bit << (lc->inv ? 16 : 0);
    }
    else {
      // OFF
      lc->gpio->BSRR = lc->bit << (lc->inv ? 0 : 16);
    }
    lc->count++;
    return MS2TICS(lc->time_on_ms);
  }
}
