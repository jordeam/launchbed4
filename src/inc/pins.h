#pragma once

#include "mcu.h"
#define V_REF_ADC GPIOA, 1
#define V_CAP_ADC GPIOA, 2
#define LED1 GPIOC, 13

// Sinais de debug para osciloscópio (precisam estar no GPIOA, ver GPIO_Init_CMSIS)
#if defined(STM32F722xx)
// F722: PA9/PA10 são TIM1_CH2/CH3
#define SIGINT GPIOA, 4
#define SIGADC GPIOA, 5
#else
#define SIGINT GPIOA, 9
#define SIGADC GPIOA, 10
#endif

/*
 * PWM TIM1 (F722), todos AF1:
 *   TIM1_CH1  PA8    TIM1_CH1N PB13
 *   TIM1_CH2  PA9    TIM1_CH2N PB14
 *   TIM1_CH3  PA10   TIM1_CH3N PB1
 * F411 (Blackpill): só TIM1_CH1N PB13 e TIM1_CH2N PB14
 */
