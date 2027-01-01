#include "pins.h"
// #include "mcu.h"

#include "params_config.h"
#include "control.h"

#include "sysconfig.h"
#include "pbit.h"
#include "stm32f722xx.h"

#include <stdint.h>
#include <stdbool.h>

// Função auxiliar para configurar múltiplos pinos como Output Push-Pull, Low Speed, No Pull
static void Configure_GPIO_Output_Simple(GPIO_TypeDef *GPIOx, uint32_t pinMask) {
  for (int i = 0; i < 16; i++) {
    if (pinMask & (1 << i)) {
      // Mode: Output (01)
      GPIOx->MODER &= ~(3U << (i * 2));
      GPIOx->MODER |=  (1U << (i * 2));

      // Speed: Low (00)
      GPIOx->OSPEEDR &= ~(3U << (i * 2));

      // Pull: No Pull (00)
      GPIOx->PUPDR &= ~(3U << (i * 2));

      // Output Type: Push-Pull (0)
      GPIOx->OTYPER &= ~(1U << i);
    }
  }
}

static void GPIO_Init_CMSIS(void) {
  /* 1. Habilitar Clocks */
  RCC->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN);

  /* 2. Resetar Saídas (WritePin RESET) */
  // Usamos o registrador BSRR. A metade superior (bits 16-31) reseta os pinos.
  GPIOA->BSRR = (BIT(SIGINT) | BIT(SIGADC)) << 16;
  GPIOB->BSRR = BIT(LED_RED) << 16;
  GPIOC->BSRR = BIT(LED_GREEN) << 16;

  /* 3. Configurar Outputs (Push-Pull, No Pull, Low Speed) */
  Configure_GPIO_Output_Simple(GPIOC, BIT(LED_GREEN));
  Configure_GPIO_Output_Simple(GPIOB, BIT(LED_RED));
  Configure_GPIO_Output_Simple(GPIOA, BIT(SIGINT) | BIT(SIGADC));
}

void Error_Handler(char *filename, int line) {
  // __disable_irq();
  while (true) { }
}

void SysTick_Init_1ms(void) {
  // Ensure the SystemCoreClock variable is updated to the current clock speed
  SystemCoreClockUpdate();

  // Configure SysTick to trigger an interrupt every SystemCoreClock/1000 cycles
  // (1ms) The function handles the LOAD = Ticks - 1 calculation internally
  if (SysTick_Config(SystemCoreClock / 1000U) > 0U) {
    // Handle error: Ticks value was too large for the 24-bit register
    while (true);
  }
}

/*
 * Converte o dead time em ns para o campo DTG do TIM1->BDTR (CKD = 00,
 * tDTS = 1 / TIM1_CLK_FREQ). Faixas do DTG[7:5]:
 *   0xx : DT = DTG[7:0]          * tDTS   (0 ..  127 tDTS)
 *   10x : DT = (64 + DTG[5:0]) * 2  * tDTS (128 ..  254 tDTS)
 *   110 : DT = (32 + DTG[4:0]) * 8  * tDTS (256 ..  504 tDTS)
 *   111 : DT = (32 + DTG[4:0]) * 16 * tDTS (512 .. 1008 tDTS)
 * Arredonda para cima (nunca menos dead time que o pedido).
 */
static uint32_t tim1_dead_time_dtg(uint32_t dead_time_ns) {
  uint32_t ticks = (uint32_t)(((uint64_t)dead_time_ns * TIM1_CLK_FREQ + 999999999ULL) / 1000000000ULL);

  if (ticks <= 127U) return ticks;
  if (ticks <= 254U) return 0x80U | ((ticks + 1U) / 2U - 64U);
  if (ticks <= 504U) return 0xC0U | ((ticks + 7U) / 8U - 32U);
  if (ticks <= 1008U) return 0xE0U | ((ticks + 15U) / 16U - 32U);
  return 0xFFU;   // máximo possível (~4.7 us a 216 MHz)
}

/*
 * TIM1 PWM trifásico complementar (F722), edge-aligned, PWM mode 1:
 *   fase 1: CH1 PA8  / CH1N PB13 -> CCR1 (duty)
 *   fase 2: CH2 PA9  / CH2N PB14 -> CCR2 (duty_ch2)
 *   fase 3: CH3 PA10 / CH3N PB1  -> CCR3 (duty_ch3)
 * Todas as saídas ativas em nível alto (CHx = high side, CHxN = low side),
 * dead time DEAD_TIME_NS. Com MOE = 0 (inclusive com o core parado no
 * debugger, DBG_TIM1_STOP) as 6 saídas vão para o nível idle = LOW.
 */
void TIM1_PWM_Init(void) {
  // TODO: PWM frequency is at 122kHz; switches are inverted
    /* === Clocks === */
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN;
    (void)RCC->APB2ENR;

    /* === TIM1 basic config (MOE = 0 até o fim) === */
    TIM1->CR1  = 0;
    TIM1->BDTR = 0;
    TIM1->PSC  = 0;                // prescaler mínimo
    TIM1->ARR  = TIM1_ARR_VAL;     // PWM_FREQ_HZ, calculado de TIM1_CLK_FREQ (params_config.h)
    TIM1->RCR  = 0;                // sem repetição
    TIM1->CR1  = TIM_CR1_ARPE;     // preload ARR, edge-aligned, up, CKD = 00

    /* === PWM mode 1 (110) com preload nos 3 canais === */
    TIM1->CCMR1 =
        (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE |
        (6U << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;
    TIM1->CCMR2 =
        (6U << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE;

    /* === Duty inicial 0: CHx LOW, CHxN HIGH (low sides ligados) === */
    TIM1->CCR1 = 0;
    TIM1->CCR2 = 0;
    TIM1->CCR3 = 0;

    /* === CR2: TRGO = update (dispara TIM3); OISx = OISxN = 0 (idle LOW) === */
    // TIM1->CR2 = (2UL << TIM_CR2_MMS_Pos);
    // Outputs go to high in idle mode
    TIM1->CR2 = (2UL << TIM_CR2_MMS_Pos)                       // TRGO = update (TIM3)
          | TIM_CR2_OIS1 | TIM_CR2_OIS1N
          | TIM_CR2_OIS2 | TIM_CR2_OIS2N
          | TIM_CR2_OIS3 | TIM_CR2_OIS3N;                  // idle HIGH = off with active-low drivers
    // /* === Saídas principais e complementares, polaridade ativa alta === */
    // TIM1->CCER =
    //     TIM_CCER_CC1E | TIM_CCER_CC1NE |
    //     TIM_CCER_CC2E | TIM_CCER_CC2NE |
    //     TIM_CCER_CC3E | TIM_CCER_CC3NE;

    // Outputs are active low
    TIM1->CCER =
      TIM_CCER_CC1E | TIM_CCER_CC1NE | TIM_CCER_CC1P | TIM_CCER_CC1NP |
      TIM_CCER_CC2E | TIM_CCER_CC2NE | TIM_CCER_CC2P | TIM_CCER_CC2NP |
      TIM_CCER_CC3E | TIM_CCER_CC3NE | TIM_CCER_CC3P | TIM_CCER_CC3NP;

    /* === Dead time + OSSR/OSSI: com MOE = 0 as saídas são forçadas ao
           nível idle (LOW) em vez de ficarem flutuando (Hi-Z) === */
    TIM1->BDTR = TIM_BDTR_OSSR | TIM_BDTR_OSSI |
                 (tim1_dead_time_dtg(DEAD_TIME_NS) << TIM_BDTR_DTG_Pos);

    /* === Carrega ARR/CCR/PSC dos shadow registers === */
    TIM1->EGR = TIM_EGR_UG;
    TIM1->SR  = 0;

    /* === GPIO: só agora passa os pinos para AF1 (TIM1), já em idle LOW ===
       PA8, PA9, PA10 (CH1..3) e PB13, PB14, PB1 (CH1N..3N) */
    const uint32_t pa = (1U << 8) | (1U << 9) | (1U << 10);
    const uint32_t pb = (1U << 13) | (1U << 14) | (1U << 1);
    for (int i = 0; i < 16; i++) {
      if (pa & (1U << i)) {
        GPIOA->OSPEEDR |=  (3U << (i * 2));                 // very high speed
        GPIOA->PUPDR   &= ~(3U << (i * 2));                 // sem pull
        GPIOA->OTYPER  &= ~(1U << i);                       // push-pull
        GPIOA->AFR[i >> 3] = (GPIOA->AFR[i >> 3] & ~(0xFU << ((i & 7) * 4)))
                           | (1U << ((i & 7) * 4));         // AF1
        GPIOA->MODER = (GPIOA->MODER & ~(3U << (i * 2))) | (2U << (i * 2));
      }
      if (pb & (1U << i)) {
        GPIOB->OSPEEDR |=  (3U << (i * 2));
        GPIOB->PUPDR   &= ~(3U << (i * 2));
        GPIOB->OTYPER  &= ~(1U << i);
        GPIOB->AFR[i >> 3] = (GPIOB->AFR[i >> 3] & ~(0xFU << ((i & 7) * 4)))
                           | (1U << ((i & 7) * 4));
        GPIOB->MODER = (GPIOB->MODER & ~(3U << (i * 2))) | (2U << (i * 2));
      }
    }

    /* === Libera as saídas (o contador só parte em sysconfig, CEN) === */
    TIM1->BDTR |= TIM_BDTR_MOE;
}

#define HSE_STARTUP_TIMEOUT_LOOPS 100000U


/*
 * STM32F722 clock tree, SYSCLK = 216 MHz (máximo, exige Over-Drive)
 *
 *   HSI 16 MHz          / M=16            = 1 MHz -> x N=432 = VCO 432 MHz
 *   HSE (HSE_VALUE MHz) / M=HSE_VALUE/1e6 = 1 MHz -> x N=432 = VCO 432 MHz
 *   VCO / P=2 = 216 MHz SYSCLK
 *   VCO / Q=9 =  48 MHz USB OTG FS / SDMMC (CK48MSEL = PLLQ, padrão)
 *
 *   AHB  = 216 MHz (HPRE  /1)
 *   APB1 =  54 MHz (PPRE1 /4, máx 54)  -> timers APB1 (TIM2..7,12..14) = 108 MHz
 *   APB2 = 108 MHz (PPRE2 /2, máx 108) -> timers APB2 (TIM1,8..11)     = 216 MHz
 *
 * Define USE_INTERNAL_CLOCK para usar só o HSI (placa sem cristal).
 * Sem ele, usa HSE (HSE_VALUE precisa ser múltiplo inteiro de 1 MHz, 2..63 MHz)
 * e cai para HSI se o cristal não partir. Com HSI, USB não é confiável.
 */
void SystemClock_Config(void)
{
  uint32_t pll_src = RCC_PLLCFGR_PLLSRC_HSI;
  uint32_t pll_m   = 16U;      // 16 MHz / 16 = 1 MHz

  /* 1. Garante HSI ligado e como SYSCLK (estado após reset) */
  RCC->CR |= RCC_CR_HSION;
  while (!(RCC->CR & RCC_CR_HSIRDY));

#ifndef USE_INTERNAL_CLOCK
  RCC->CR &= ~RCC_CR_HSEBYP;
  RCC->CR |= RCC_CR_HSEON;
  for (uint32_t t = 0; t < HSE_STARTUP_TIMEOUT_LOOPS; t++) {
    if (RCC->CR & RCC_CR_HSERDY) {
      pll_src = RCC_PLLCFGR_PLLSRC_HSE;
      pll_m   = HSE_VALUE / 1000000U;   // HSE / M = 1 MHz
      break;
    }
  }
  if (pll_src != RCC_PLLCFGR_PLLSRC_HSE) {
    RCC->CR &= ~RCC_CR_HSEON;   // cristal não partiu: segue com HSI
  }
#endif

  /* 2. Desabilita PLL antes de configurar (VOS só muda com PLL desligado) */
  RCC->CR &= ~RCC_CR_PLLON;
  while (RCC->CR & RCC_CR_PLLRDY);

  /* 3. Clock do PWR + Voltage Scale 1 (VOS = 11) */
  RCC->APB1ENR |= RCC_APB1ENR_PWREN;
  (void)RCC->APB1ENR;
  PWR->CR1 |= PWR_CR1_VOS;

  /* 4. Configura e liga o PLL */
  RCC->PLLCFGR =
    (pll_m << RCC_PLLCFGR_PLLM_Pos) |
    (432U  << RCC_PLLCFGR_PLLN_Pos) |
    (0U    << RCC_PLLCFGR_PLLP_Pos) |   // /2 -> SYSCLK 216 MHz
    (9U    << RCC_PLLCFGR_PLLQ_Pos) |   // /9 -> 48 MHz
    pll_src;
  RCC->CR |= RCC_CR_PLLON;

  /* 5. Over-Drive (obrigatório acima de 180 MHz), sequência do RM0431 */
  PWR->CR1 |= PWR_CR1_ODEN;
  while (!(PWR->CSR1 & PWR_CSR1_ODRDY));
  PWR->CR1 |= PWR_CR1_ODSWEN;
  while (!(PWR->CSR1 & PWR_CSR1_ODSWRDY));

  /* 6. Flash: 7 WS para 210 < HCLK <= 216 MHz @ 2.7–3.6 V
        + ART accelerator + prefetch */
  FLASH->ACR = FLASH_ACR_ARTEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_7WS;
  while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_7WS);

  /* 7. Prescalers (SW continua = HSI aqui) */
  RCC->CFGR = RCC_CFGR_HPRE_DIV1    // AHB  = 216 MHz
            | RCC_CFGR_PPRE1_DIV4   // APB1 =  54 MHz
            | RCC_CFGR_PPRE2_DIV2;  // APB2 = 108 MHz

  /* 8. Espera PLL e seleciona como SYSCLK */
  while (!(RCC->CR & RCC_CR_PLLRDY));
  RCC->CFGR &= ~RCC_CFGR_SW;
  RCC->CFGR |= RCC_CFGR_SW_PLL;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

  /* 9. Atualiza SystemCoreClock -> 216 MHz */
  SystemCoreClockUpdate();
}

void Periph_Config(void) {
  RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_DMA2EN;
  RCC->APB2ENR |= RCC_APB2ENR_ADC1EN; // | RCC_APB2ENR_ADC2EN;
  // RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
}

void setAnalogPin(GPIO_TypeDef *port, uint32_t bits) {
  for (int i = 0; i < 16; i++) {
    if (bits & (1 << i)) {
      port->MODER |= 3UL << i * 2; // Input (00)Analog: 11
      port->PUPDR &= ~(3UL << i * 2); // No pull-up nor pull-down
    }
  }
}

void ADCx_Init(void) {
  // Configure Pins
  // scan all bit, by groups of 2, and finds if it is the bit
  setAnalogPin(GPIOA, BIT(V_REF_ADC) | BIT(V_CAP_ADC));
  
  // 1. ADC desligado
  ADC1->CR2 = 0;

  ADC->CCR &= ~ADC_CCR_ADCPRE_Msk;
  ADC->CCR |= ADC_CCR_ADCPRE_0; // PCLK2 / 4: F411 = 24 MHz, F722 = 27 MHz (máx 36 MHz)

  // 2. Configura EXTSEL primeiro
  ADC1->CR2 &= ~ADC_CR2_EXTSEL_Msk;

  // Modo scan
  ADC1->CR1 = ADC_CR1_SCAN;

  ADC1->SQR1 = ((ADC_SAMPLES - 1) << ADC_SQR1_L_Pos);

  /*
    Sequence:
    | 0     | 1     | 2     | 3     | 4     | 5     | 6     | 7      |
    | v_ref | v_cap | v_ref | v_cap | v_ref | v_cap | v_ref  | v_cap |
  */
  ADC1->SQR3 = v_ref_ch | v_cap_ch << 5 | v_ref_ch << 2 * 5 | v_cap_ch << 3 * 5 | v_ref_ch << 4 * 5 | v_cap_ch << 5 * 5; // SQ1 .. SQ6
  ADC1->SQR2 = v_ref_ch | v_cap_ch << 1 * 5; // SQ7 .. SQ9

  // DMA
  ADC1->CR2 |= ADC_CR2_DMA | ADC_CR2_DDS; // Prepara interface DMA
  
  // SMPR code for 28 cycles = 010
#define ADC_SMPR_28CYC 0x2

  ADC1->SMPR2 = ADC_SMPR_28CYC << 3 * v_ref_ch | // CH1  PA1
                ADC_SMPR_28CYC << 3 * v_cap_ch;  // CH2  PA2
                
  ADC1->CR2 &= ~ADC_CR2_CONT;

  // configure pins for input

  // 4. SÓ AGORA liga o ADC
  ADC1->CR2 |= ADC_CR2_ADON;
}

void TIM3_Config(void) {
  RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

  // TIM3 deve rodar à metade da frequência do TIM1 com o mesmo ARR.
#if defined(MCU_F4)
  // F411: TIM3 (APB1) e TIM1 (APB2) rodam ambos a 96 MHz -> PSC = 1 (/2)
  TIM3->PSC = 1;
#else
  // F722: TIM3 = 108 MHz, TIM1 = 216 MHz -> já é metade, PSC = 0
  TIM3->PSC = 0;
#endif
  TIM3->ARR = TIM1_ARR_VAL; // PWM_FREQ_HZ / 2

  // 1️⃣ Configurar TRGO ANTES de ligar o timer
  TIM3->CR2 &= ~TIM_CR2_MMS_Msk;
  TIM3->CR2 |= TIM_CR2_MMS_1; // MMS = 010 → Update → TRGO

  // 2️⃣ Limpar flags
  TIM3->SR &= ~TIM_SR_UIF;

  // 3. SMCR: Set Slave Mode to Trigger Mode, Source to ITR0
  TIM3->SMCR &= ~TIM_SMCR_SMS;
  TIM3->SMCR |=
      (6UL
       << TIM_SMCR_SMS_Pos); // 0b110 = Trigger Mode (Starts timer on TRGO edge)

  TIM3->SMCR &= ~TIM_SMCR_TS; // 0b000 = Select ITR0 as internal trigger source

  // 3️⃣ IRQ
  TIM3->DIER |= TIM_DIER_UIE;
  NVIC_EnableIRQ(TIM3_IRQn);
}

void DMA_Init(void) {
  // ADC1 -> DMA2 Stream 0, Channel 0
  // F411 só tem ADC1: a interrupção que no F722 vinha do Stream2 (ADC2)
  // agora vem do Stream0 (ADC1) -> handler DMA2_Stream0_IRQHandler
  DMA2_Stream0->CR &= ~DMA_SxCR_EN;
  while (DMA2_Stream0->CR & DMA_SxCR_EN);

  DMA2->LIFCR = DMA_LIFCR_CTCIF0 | DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTEIF0 |
                DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CFEIF0;

  DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;
  DMA2_Stream0->M0AR = (uint32_t)adc1_buffer;
  DMA2_Stream0->NDTR = ADC_SAMPLES;
  DMA2_Stream0->CR = (0 << DMA_SxCR_CHSEL_Pos) |  // Channel 0 = ADC1
                     DMA_SxCR_MINC |
                     (1 << DMA_SxCR_MSIZE_Pos) |   // 16 bits
                     (1 << DMA_SxCR_PSIZE_Pos) |   // 16 bits
                     DMA_SxCR_CIRC |
                     DMA_SxCR_TCIE;                // <- novo
  DMA2_Stream0->CR |= DMA_SxCR_EN;

  NVIC_EnableIRQ(DMA2_Stream0_IRQn);
}

void sysconfig(void) {
  (void)(1.0f * 1.0f); // wake FPU (evita lazy-stacking na 1ª IRQ)
  // to stop PWM while debugging
  DBGMCU->APB2FZ |= DBGMCU_APB2_FZ_DBG_TIM1_STOP;
  DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_TIM3_STOP;

  // Caches L1 do Cortex-M7. Todas as variáveis (inclusive adc1_buffer, escrito
  // por DMA) ficam na DTCM (ver STM32F722RETx_FLASH.ld), que não passa pelo
  // D-cache, então não há problema de coerência com o DMA.
  SCB_EnableICache();
  SCB_EnableDCache();

  SystemClock_Config();
  GPIO_Init_CMSIS();
  TIM1_PWM_Init();
  // 1. Setup básico de Clock e Pinos (Configura PA1, PA2, PA3, PA6, PA7, PB1)
  Periph_Config();

  // 2. Configura o DMA (Cria os "canos" mas deixa as torneiras fechadas)
  // ConfigureNDTR para 11 e deixe-o em modo EN (habilitado)
  DMA_Init();

  // 3. Configura os ADCs (Prepara a sequência de 11 passos)
  // O ADC deve estar com ADON=1, mas EXTEN=0 (trigger desabilitado ainda)
  ADCx_Init();
  // Configure_ADC2_Watchdog(); // Initially configure to the higher value

  // Por último, liga o Timer. No primeiro estouro (20us),
  // ele dispara os dois ADCs simultaneamente.
  TIM3_Config();

  // Enable Slave first (It won't actually tick yet because SMS = Trigger Mode)
  TIM3->CR1 |= TIM_CR1_CEN;

  // Force an update to load the shadow registers before starting
  TIM1->EGR |= TIM_EGR_UG;
  TIM3->EGR |= TIM_EGR_UG;

  // Enable Master (Starts both TIM1 and launches TIM3 simultaneously)
  TIM1->CR1 |= TIM_CR1_CEN;

  // 4. Habilita as interrupções no NVIC
  NVIC_SetPriority(DMA2_Stream0_IRQn, 0);
  NVIC_EnableIRQ(DMA2_Stream0_IRQn);
  NVIC_EnableIRQ(TIM3_IRQn);

  // 5. ATIVAÇÃO SINCRONIZADA
  // Primeiro habilita os triggers nos ADCs

  SysTick_Init_1ms();
}
