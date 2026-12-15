#pragma once

// Define período para o PWM, note que se trata de meio período
#define PWM_FREQ_HZ  120000UL  // 120kHz

// Clock de entrada do TIM1 (APB2 timer clock), depende do MCU:
//   F722: SYSCLK 216 MHz, APB2 = 108 MHz (/2) -> TIM1 = 216 MHz
//   F411: SYSCLK  96 MHz, APB2 =  96 MHz (/1) -> TIM1 =  96 MHz
#if defined(STM32F722xx)
#define TIM1_CLK_FREQ 216000000UL
#elif defined(STM32F411xE)
#define TIM1_CLK_FREQ 96000000UL
#endif
#define TIM1_ARR_VAL ((TIM1_CLK_FREQ / PWM_FREQ_HZ) - 1)

// Dead time entre CHx e CHxN (PWM complementar, F722 trifásico)
// Resolução a 216 MHz: 4.63 ns (até 588 ns); 400 ns -> DTG = 87 -> 403 ns
// (arredonda para cima: nunca menos que o pedido)
#define DEAD_TIME_NS 400UL

//
// ADC
//
#define ADC_BITS 12
#define ADC_MAX_VALUE ((1 << ADC_BITS) - 1)

// Analog supply voltage
#define VDDA 3.24f

//
// PFC
//
#define PFC_R1 (2*100e3f+100e3f)  // TODO: it is possibly wrong
#define PFC_R2 2320.0f           // TODO: it is possibly wrong
#define PFC_CONVERSIONS 3     // number of ADC reads
// #define V_PFC_K                       0.034375f         // (MAX_ADC_VOLTAGE * V_PFC_VOLTAGE_SENSOR_GAIN / (3 * ADC_RESOLUTION))
// #define V_PFC_VOLTAGE_SENSOR_GAIN     128.0f
// The PFC overvoltage: voltage above that turns off everything
#define V_PFC_OVERVOLTAGE 450

#define V_PFC_MAX 395.0f
#define V_PFC_MIN 350.0f
#define V_PFC_CUT 10.0f

//
// V_HV or VOUT
//
// #define V_HV_K   0.0679881f         // (R_hv + Rx) / Rx * 3.3V / 4095/ n_samples; Rx= 2k // 10k; R_hv = 210k + 210k; n_samples = 3
// #define V_HV_K      0.05835888f // (MAX_ADC_VOLTAGE * HV_VOLTAGE_SENSOR_GAIN / (ADC_RESOLUTION * 3))#else
// #define V_HV_K                        0.0402832         // (MAX_ADC_VOLTAGE * HV_VOLTAGE_SENSOR_GAIN / (ADC_RESOLUTION * 3))
#ifdef V900
#define PCA_MAX_VOLTAGE 900.0f
#define VOUT_R1 (1e6f + 10e3f)
#define VOUT_R2 2e3f
#else
#define PCA_MAX_VOLTAGE 450.0f
#define VOUT_R1 (430e3f + 10e3f)
#define VOUT_R2 2e3f
#endif

//
// Current sensor
// TMCS1133C4 sensitivity = 100mV for 450V
// TMCS1133C5 sensitivity = 150mV for 900V
//
#define TMCS1133C4_SEN 0.1f
#define TMCS1133C5_SEN 0.15f

//
// VREF
//
#define PCA_REF_MAX_VOLTAGE 1.8f

#ifndef SIMULATION
// Feedforward constant for output voltage
// #define V_HV_FF 0.64286f
#define V_HV_FF 0.64286f
#else
// Feedforward constant for output voltage
#define V_HV_FF 0.707146f // (0.64286f * 1.1f)
#endif

// Define the number of cycles after pressing INHIBIT button that current is low to test dv/dt, 400 = 0.8ms
#define LOW_CURRENT_CYCLES 100

// Current ranges
#define I_REF_MAX 15.0f     // was 15A TODO: limit it in 10A for testing
#define I_REF_MINIMAL 4.0f // was 3A minimal current
#define I_REF_DELTA 0.2f   // step used in i_ref ramp

// The value of current in the beginning of pulse
#define I_REF_START 3.0f

#define I_MEAS_FAULT 30.0f // maximum allowed current value in output

// The maximum dv/dt value for output voltage (per cycle)
#define DVDT_MAX 50.0f

// The filter constant for output voltage dvdt
#define DVDT_KF 0.05f

#define TEMP_HIGH 55
#define TEMP_LOW 40

// The over temperature of core that triggers a temperature fault
#define TEMP_CORE_OVERTEMP 120

// The over temperature of diode that triggers a temperature fault
#define TEMP_DIODE_OVERTEMP 90

// The maximum temperature for MOSFETs
#define TEMP_MOSFET_OVERTEMP 90

// Maximum temperature for PFC
#define TEMP_PFC_OVERTEMP 90

// Minimum voltage to start full current, capacitor pre-charge
#define PRE_CHARGE_VOLTAGE 20

#define FANS_FAULT_TIME 10000
#define FAULT_PWM_DISABLE_TIME 3000

#define FAN23_ON_BRIDGE_TIME 10000

// Maximum value of output voltage above reference value to triggers an
// over voltage fault
#define OVERVOLTAGE_DELTA 30.0f
