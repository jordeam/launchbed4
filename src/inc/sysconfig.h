#pragma once

// --- Execução rápida em ITCM/SRAM (.fast_text) ---
/* ---- Atributos FAST (defina ANTES de incluir outros headers) ---- */
#ifndef FAST_IN
#  ifdef __GNUC__
#    define FAST_IN  __attribute__((section(".fast_text"))) __attribute__((always_inline)) static inline
#  else
#    define FAST_IN  static inline
#  endif
#endif
#ifndef FAST_EX
#  ifdef __GNUC__
#    define FAST_EX  __attribute__((section(".fast_text"))) __attribute__((hot)) __attribute__((optimize("O3")))
#  else
#    define FAST_EX
#  endif
#endif

  // must improve for better debugging
void Error_Handler(char *file, int line);

  // Configure all used peripheral hardware
void sysconfig(void);
