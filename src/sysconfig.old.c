#include "pins.h"
#include "stm32f4xx.h"

#include "params_config.h"
#include "control.h"

#include "sysconfig.h"
#include "pbit.h"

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
  GPIOA->BSRR |= (BIT(SIGINT) | BIT(SIGADC)) << 16;
  GPIOC->BSRR = BIT(LED1) << 16;

  /* 3. Configurar Outputs (Push-Pull, No Pull, Low Speed) */
  Configure_GPIO_Output_Simple(GPIOC, BIT(LED1));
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

void TIM1_PWM_Init(void)
{
    /* === Clocks === */
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    /* === GPIO PB13 / PB14 → AF1 (TIM1_CH1N / CH2N) === */
    GPIOB->MODER &= ~((3 << (13*2)) | (3 << (14*2)));
    GPIOB->MODER |=  ((2 << (13*2)) | (2 << (14*2)));

    GPIOB->AFR[1] &= ~((0xF << ((13-8)*4)) | (0xF << ((14-8)*4)));
    GPIOB->AFR[1] |=  ((1 << ((13-8)*4)) | (1 << ((14-8)*4)));

    GPIOB->OSPEEDR |= ((3 << (13*2)) | (3 << (14*2)));
    GPIOB->PUPDR   &= ~((3 << (13*2)) | (3 << (14*2)));

    /* === TIM1 basic config === */
    TIM1->PSC = 0;                 // prescaler mínimo
    TIM1->ARR = TIM1_ARR_VAL;      // 100 kHz, TIM1 uses APB2 clock
    TIM1->RCR = 0;                 // sem repetição
    TIM1->CR1 = TIM_CR1_ARPE;      // preload ARR

    /* === PWM Mode 110, preload habilitado === */
    TIM1->CCMR1 =
        (6 << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE |
        (6 << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;

    /* === Habilita saídas principais E complementares === */
    TIM1->CCER =
        TIM_CCER_CC1E  | TIM_CCER_CC1NE |
        TIM_CCER_CC2E  | TIM_CCER_CC2NE |
      TIM_CCER_CC1NP;

    /* === Break & Dead-Time === */
    TIM1->BDTR = TIM_BDTR_MOE;   // 🔴 ESSENCIAL: libera saídas do TIM1

    /* === Atualiza registradores === */
    TIM1->EGR = TIM_EGR_UG;

    /* === Start timer === */
    /* TIM1->CR1 |= TIM_CR1_CEN; */

    /// CR2 : Set Master Mode to Trigger on Update Event(MMS = 010)
    TIM1->CR2 &= ~TIM_CR2_MMS;
    TIM1->CR2 |= (2UL << TIM_CR2_MMS_Pos); // 0b010 = Update event as TRGO

    TIM1->CCR2 = TIM1_CCR1_DUTY(DUTY_MAX);
}

void SystemClock_Config(void)
{
  /* 1. Habilita HSI */
  RCC->CR |= RCC_CR_HSION;
  while (!(RCC->CR & RCC_CR_HSIRDY));

  /* 2. Habilita clock do PWR */
  RCC->APB1ENR |= RCC_APB1ENR_PWREN;

  /* 3. Voltage Scale 1 */
  PWR->CR |= PWR_CR_VOS;

  /* 4. Configura Flash latency (7 WS para 216 MHz) */
  FLASH->ACR = // FLASH_ACR_ARTEN |   // ART Accelerator STR32F722
    FLASH_ACR_PRFTEN | // Prefetch
    FLASH_ACR_LATENCY_7WS;

  /* 5. Desabilita PLL antes de configurar */
  RCC->CR &= ~RCC_CR_PLLON;
  while (RCC->CR & RCC_CR_PLLRDY);

  /* 6. Configura PLL */
  RCC->PLLCFGR =
    (16 << RCC_PLLCFGR_PLLM_Pos) |   // PLLM = 16
    (432 << RCC_PLLCFGR_PLLN_Pos) |  // PLLN = 432
    (0 << RCC_PLLCFGR_PLLP_Pos) |    // PLLP = 2 (00 = /2)
    RCC_PLLCFGR_PLLSRC_HSI;          // HSI como fonte

  /* 7. Habilita PLL */
  RCC->CR |= RCC_CR_PLLON;
  while (!(RCC->CR & RCC_CR_PLLRDY));

  // /* 8. Ativa OverDrive */
  // PWR->CR |= PWR_CR_ODEN;
  // while (!(PWR->CSR1 & PWR_CSR1_ODRDY));

  // PWR->CR1 |= PWR_CR1_ODSWEN;
  // while (!(PWR->CSR1 & PWR_CSR1_ODSWRDY));

  /* 9. Configura prescalers */
  RCC->CFGR =
    RCC_CFGR_HPRE_DIV1   |   // AHB = 216 MHz
    RCC_CFGR_PPRE1_DIV4  |   // APB1 = 54 MHz
    RCC_CFGR_PPRE2_DIV2;     // APB2 = 108 MHz

  /* 10. Seleciona PLL como SYSCLK */
  RCC->CFGR &= ~RCC_CFGR_SW;
  RCC->CFGR |= RCC_CFGR_SW_PLL;

  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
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
  ADC->CCR |= ADC_CCR_ADCPRE_0; // PCLK2 / 4 = 27 MHz

  // 2. Configura EXTSEL primeiro
  ADC1->CR2 &= ~ADC_CR2_EXTSEL_Msk;

  ADC1->CR2 |= ADC_CR2_EXTSEL_3; // TIM3_TRGO

  // 3. Habilita EXTEN
  ADC1->CR2 |= ADC_CR2_EXTEN_0;

  // Modo scan
  ADC1->CR1 = ADC_CR1_SCAN;

  ADC1->SQR1 = ((ADC_SAMPLES - 1) << ADC_SQR1_L_Pos);

  /*
    Sequence:
    | 0     | 1     | 2     | 3     | 4     | 5     | 6     | 7      |
    | v_ref | v_cap | v_ref | v_cap | v_ref | v_cap | v_ref  | v_cap |
    ntc is selected by ntc_index:
    0 = > NTC1: Core CH7
    1 = > NTC2: MOSFETs CH8
    2 = > NTC3: Diodes CH9
    3 = > NTC4: PFC CH10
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

  TIM3->PSC = 0;
  TIM3->ARR = TIM1_ARR_VAL; // 50kHz, TIM3 uses APB1 clock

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
  // ADC1 -> Stream 0, Channel 0
  DMA2_Stream0->CR &= ~DMA_SxCR_EN;
  DMA2_Stream0->PAR = (uint32_t)&ADC1->DR;
  DMA2_Stream0->M0AR = (uint32_t)adc1_buffer;
  DMA2_Stream0->NDTR = ADC_SAMPLES;
  DMA2_Stream0->CR = (0 << 25) | DMA_SxCR_MINC | (1 << 13) | (1 << 11) | DMA_SxCR_CIRC;
  DMA2_Stream0->CR |= DMA_SxCR_EN;

  DMA2_Stream0->CR |= DMA_SxCR_CIRC;
  
  NVIC_EnableIRQ(DMA2_Stream0_IRQn); // Interrupção ao final do ADC2
}

void sysconfig(void) {
  (void)(1.0f * 1.0f); // wake FPU (evita lazy-stacking na 1ª IRQ)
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
  ADC1->CR2 |= (1 << ADC_CR2_EXTEN_Pos);

  SysTick_Init_1ms();
}
