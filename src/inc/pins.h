#pragma once

#include "mcu.h"
#define V_REF_ADC GPIOA, 1
#define V_CAP_ADC GPIOA, 2

#define LED1 GPIOC, 5
#define LED2 GPIOC, 4

#define SIGINT GPIOA, 4 // this is provisory: here is DAC1
#define SIGADC GPIOA, 5 // this is provisory: here is DAC2
