#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "pbit.h"
#include "mcu.h"
#include "can.h"

#include "cotask.h"
#include "params_config.h"

#include "sysconfig.h"
#include "control.h"
#include "leds.h"
#include "pins.h"

struct led_code led_status = { 0, 3, 100, 1000, gpio: PORT(LED_GREEN), bit: BIT(LED_GREEN), inv: true};
struct led_code led_error = { 0, 1, 100, 1000, gpio: PORT(LED_RED), bit: BIT(LED_RED), inv: true};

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

// receiving: define this anywhere in your code (it overrides the empty default)
void can_rx_callback(const can_msg_t *msg) {
  if (!msg->extended && msg->id == 0x200) {
    // msg->data[0..msg->dlc-1]
  }
}

int main(void) {
#if defined(MCU_F7)
  Copy_FastTextToRAM(); // carrega .fast_text para a ITCM (F722)
#endif

  sysconfig();

  cotask_init();


  // in main(), after sysconfig():
  if (!can_init()) { /* transceiver/wiring problem */ }

  // sending
  can_msg_t tx = { .id = 0x123, .dlc = 2, .data = { 0xAB, 0xCD } };
  can_send(&tx);          // false = all 3 mailboxes busy

  pca_control_init();

  LOW(LED_GREEN);
  LOW(LED_RED);

  // configuring LEDs to blink
  cotask_add(led_code_gen, MS2TICS(1000), &led_status, true);
  cotask_add(led_code_gen, MS2TICS(1000), &led_error, false);

  cotask_loop();
  return 0;
}
