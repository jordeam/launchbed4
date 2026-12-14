#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "pbit.h"
#include "mcu.h"

#include "cotask.h"
#include "params_config.h"

#include "sysconfig.h"
#include "control.h"
#include "leds.h"
#include "pins.h"

struct led_code led_status = { 0, 2, 100, 1000};

#if defined(MCU_F7)
/* Símbolos gerados pelo linker (STM32F722RETx_FLASH.ld) */
extern uint32_t _lfast_text; /* Endereço de carga (LMA) na Flash */
extern uint32_t _sfast_text;  /* Endereço virtual (VMA) na ITCM RAM */
extern uint32_t _efast_text;  /* Fim do endereço na ITCM RAM */

/* Copia as funções FAST_EX (.fast_text) da Flash para a ITCM RAM.
   Precisa rodar antes de qualquer chamada a elas (antes de sysconfig()). */
static void Copy_FastTextToRAM(void) {
  uint32_t *pSrc = &_lfast_text;
  uint32_t *pDest = &_sfast_text;

  while (pDest < &_efast_text) {
    *pDest++ = *pSrc++;
  }
  __DSB();
  __ISB();
}
#endif

uint32_t led_status_blink(void *env) {
  return led_code_gen(1, env);
}

int main(void) {
#if defined(MCU_F7)
  Copy_FastTextToRAM(); // carrega .fast_text para a ITCM (F722)
#endif

  sysconfig();

  cotask_init();

  pca_control_init();

  // configuring LEDs to blink
  cotask_add(led_status_blink, 0, &led_status, true);

  cotask_loop();
  return 0;
}
