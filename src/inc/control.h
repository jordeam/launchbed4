#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "params_config.h"

/* ========================== Constantes ========================== */

// Constants for ADC acquisition
#define ADC_SAMPLES 9 // number of samples in ADC1

// Just for records, coefficients are evaluated before.
#define TRANSF_RELATION               1.27f  // TODO: confirm this value

#define LOW_PASS_FILTER_COEF_NTC      0.01f

#define V_REF_LPF 0.51f

#define V_CAP_LPF 0.11f

// the DC voltage to be set al Capacitor terminal
#define V_CAP_REF 0.5

// ADC channels
// Definição da Sequência (SQ1 a SQ11)
// PA1 IN1 v_ref
// PA2 IN2 v_cap
#define v_ref_ch      1
#define v_cap_ch      2

/* ---------- Limites e PWM ---------- */
#define TIM1_CCR1_DUTY(d)    ((uint32_t)((d) * (float)TIM1_ARR_VAL))
#define DUTY_MAX             0.999f

// buffer para a leitura dos ADs por DMA
extern volatile uint16_t adc1_buffer[ADC_SAMPLES];

/* ADC reference voltage, to calibrate ADC measurement */
extern float v_ref_f;

/* tensão de entrada, vinda do PFC (_f filtrada) */
extern float v_cap_f;


// Evaluated duty cycle to set in PWM
extern float duty;
extern float duty_ch2;   // F722: fase 2 (TIM1 CH2/CH2N)
extern float duty_ch3;   // F722: fase 3 (TIM1 CH3/CH3N)

static inline float sat(float x) {
  if (x > 1)
    return 1;
  else if (x < -1)
    return -1;
  else
    return x;
}

// low pass filter function.
static inline float lpf(float y, float x, float a) {
  return (1.0f - a) * y + a * x;
}

/**0
 * @brief Inicializa as estruturas de dados para o cálculo da malha de controle: pca_control()
 *
 * Inicializa as estruturas para os filtros de média móvel.
 */
void pca_control_init();

/**
 * @brief Realiza a filtragem das medidas e o laço de controle. Colocada como static inline para melhorar legibilidade do código
 */
void pca_control();
