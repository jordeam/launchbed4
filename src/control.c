#include "control.h"
#include "movavg.h"
#include "params_config.h"
// #include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef SIMULATION
#include "cmsis_gcc.h"
#include "leds.h"
#include "pbit.h"
#include "pins.h"
#include "mcu.h"
#include "sysconfig.h"
#else
#include <stdio.h>
#endif

#ifdef DATA_LOG
#define IBUFSIZ 43008
uint16_t i_meas_buf[IBUFSIZ];
uint16_t i_ref_buf[IBUFSIZ];
int i_buf = 0;
#endif

/* Buffer for ADC read into */
volatile uint16_t adc1_buffer[ADC_SAMPLES] = {0};

// Contador do pulso para medir o tempo desde o início do pulso.
int pulse_counter = 0;

// resultado da conversão do AD para a tensão de entrada, vinda do PFC
uint16_t v_cap_adc = 0;

// resultado da conversão AD para a tensão de referência
uint16_t v_ref_adc = 0;

/* tensão de referência (_f filtrada) */
float v_ref = 0.0f, v_ref_f = 0.0f;

float v_err;

/* tensão de entrada, vinda do PFC (_f filtrada) */
float v_cap = 0.0f, v_cap_f = 0.0f;

// PWM duty cycle
float duty = 0.0f; //, duty_f = 0.0f;

//
// constants
//
const float v_cap_k = VDDA / (3 * ADC_MAX_VALUE);

//
const float v_ref_k = VDDA / (ADC_MAX_VALUE * 2); // TODO: must verify

void pca_control_init() {
  /* movavg_init(&v_cap_mavg, v_cap_data, v_cap_DATA_SIZE); */
  /* movavg_init(&v_hv_mavg, v_hv_data, V_HV_DATA_SIZE); */
}

#ifndef SIMULATION
FAST_EX
#endif
void pca_control(void) {
  // v_ref from ADC
  v_ref = (float)v_ref_adc * v_ref_k;
  // v_ref_f filter
  v_ref_f = lpf(v_ref_f, v_ref, V_REF_LPF);

  v_cap = (float)v_cap_adc * v_cap_k;
  v_cap_f = lpf(v_cap_f, v_cap, V_CAP_LPF);
  
  v_err = V_CAP_REF - v_cap_f;

  // we must eval duty here

  pulse_counter++;

#ifndef SIMULATION
  TIM1->CCR1 = TIM1_CCR1_DUTY(0.25f);
  TIM1->CCR2 = TIM1_CCR1_DUTY(0.5f);
  TIM1->CCR3 = TIM1_CCR1_DUTY(0.75f);
#endif

#ifdef DATA_LOG
// store some values in data vectors
if (bridge_on) {
  static int i = 0;
  if (i_buf > IBUFSIZ && i < IBUFSIZ) {
    i_ref_buf[i] = i_ref * 1311;   // (65536 / 50);
    i_meas_buf[i] = i_meas * 1311; // 14 bits
    i++;
  }
  i_buf++;
}
#endif
}

#ifndef SIMULATION
/**
  * @brief This function handles TIM3 global interrupt.
  */
FAST_EX void TIM3_IRQHandler(void) {
  /* USER CODE BEGIN TIM3_IRQn 0 */
  HIGH(SIGINT);
  HIGH(SIGADC);
  //  TODO: check again if TIM3_TRGO is working
  ADC1->CR2 |= ADC_CR2_SWSTART; // Força uma conversão manual

  // do all control here
  pca_control();

  TIM3->DIER &= ~TIM_DIER_UIE; // TIM3_DISABLE_UPDATE_IRQ()
  if (TIM3->SR & TIM_SR_UIF)
    TIM3->SR &= ~TIM_SR_UIF;  // limpando flag do TIM3
  TIM3->DIER |= TIM_DIER_UIE; // TIM3_ENABLE_UPDATE_IRQ();
  LOW(SIGINT); // let it to DMA ISR if it is not version 3
}

/*
  NOTE: ADC cannot execute 10 measures in 60kHz, it must be 9.
  Old:
  | 0        | 1     | 2    | 3     | 4     | 5    | 6     | 7     | 8    | 9         | 10        |
  | ntc_core | v_cap | v_hv | v_ref | v_cap | ---- | v_ref | v_cap | v_hv |ntc_mosfet | ntc_diode |
  New:
  | 0        | 1     | 2    | 3     | 4     | 5     | 6      | 7    | 8          | 9         |
  | ntc_core | v_cap | v_hv | v_ref | v_cap | v_ref | v_cap  | v_hv | ntc_mosfet | ntc_diode |
  Incomplete, with only 8 measures
  Version 3 is only 9, with NTC rounding
  | 0     | 1     | 2     | 3     | 4     | 5     | 6     | 7      | 8       |
  | v_hv  | v_cap | v_ref | v_hv  | v_cap | v_ref | v_hv  | v_cap  | ntc_xxx |
  ntc is selected by ntc_index:
  0 => NTC1: Core    CH7
  1 => NTC2: MOSFETs CH8
  2 => NTC3: Diodes  CH9
  3 => NTC4: PFC     CH10
*/
void DMA2_Stream0_IRQHandler(void)          // era DMA2_Stream2_IRQHandler
{
  if (DMA2->LISR & DMA_LISR_TCIF0) {        // era TCIF2
    DMA2->LIFCR = DMA_LIFCR_CTCIF0;         // era CTCIF2
    LOW(SIGADC);
    // F7: adc1_buffer fica na DTCM (sem D-cache), não precisa invalidar cache
    // VERSION 3 with 9 conversions: 8 voltages and 1 temperature
    v_cap_adc = adc1_buffer[1] + adc1_buffer[4] + adc1_buffer[7]; // v_cap
    v_ref_adc = adc1_buffer[2] + adc1_buffer[5];                  // v_ref
    HIGH(SIGADC);
  }
  if (DMA2->LISR & DMA_LISR_TEIF0) {        // era TEIF2 (stream errado)
    DMA2->LIFCR = DMA_LIFCR_CTEIF0;
    // erro de transferência TODO: need to decide what to do, e. g., gen_fault?
    Error_Handler(__FILE_NAME__, __LINE__);
  }
  LOW(SIGADC);
}
#endif
