#pragma once

/*
 * Seleção do MCU: inclui o header CMSIS correto conforme o define passado
 * pelo CMakeLists.txt (variável MCU = F411 ou F722).
 */
#if defined(STM32F722xx)
#  include "stm32f7xx.h"
#  define MCU_F7 1
#elif defined(STM32F411xE)
#  include "stm32f4xx.h"
#  define MCU_F4 1
#else
#  error "Defina STM32F411xE ou STM32F722xx (use -DMCU=F411 ou -DMCU=F722 no CMake)"
#endif
