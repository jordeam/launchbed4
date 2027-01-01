#include "can.h"
#include "mcu.h"

#if defined(MCU_F7)

/*
 * Bit timing: CAN1 está no APB1 = 54 MHz
 *   54 MHz / prescaler 12 = 4.5 MHz -> tq = 222.2 ns
 *   1 bit = SYNC (1) + BS1 (15) + BS2 (2) = 18 tq -> 4.5 MHz / 18 = 250 kbit/s
 *   ponto de amostragem = (1 + 15) / 18 = 88.9 %   SJW = 1 tq
 */
#define CAN_PRESCALER 12U
#define CAN_BS1       15U
#define CAN_BS2       2U
#define CAN_SJW       1U

#define CAN_TIMEOUT   1000000U

bool can_init(void) {
  /* === Clocks === */
  RCC->APB1ENR |= RCC_APB1ENR_CAN1EN;
  RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
  (void)RCC->APB1ENR;

  /* === PB8 (RX) e PB9 (TX) -> AF9 === */
  for (int i = 8; i <= 9; i++) {
    GPIOB->OTYPER  &= ~(1U << i);                         // push-pull
    GPIOB->OSPEEDR |=  (3U << (i * 2));                   // very high speed
    GPIOB->PUPDR    = (GPIOB->PUPDR & ~(3U << (i * 2)))
                    | (1U << (i * 2));                    // pull-up (recessivo = 1)
    GPIOB->AFR[1]   = (GPIOB->AFR[1] & ~(0xFU << ((i - 8) * 4)))
                    | (9U << ((i - 8) * 4));              // AF9 = CAN1
    GPIOB->MODER    = (GPIOB->MODER & ~(3U << (i * 2))) | (2U << (i * 2));
  }

  /* === Sai do sleep e entra no modo de inicialização === */
  CAN1->MCR &= ~CAN_MCR_SLEEP;
  CAN1->MCR |= CAN_MCR_INRQ;
  uint32_t t = 0;
  while (!(CAN1->MSR & CAN_MSR_INAK) || (CAN1->MSR & CAN_MSR_SLAK)) {
    if (++t > CAN_TIMEOUT) return false;
  }

  /* === Opções:
         ABOM: sai sozinho de bus-off
         AWUM: acorda sozinho com atividade no barramento
         TXFP: mailboxes transmitem na ordem em que foram pedidos (FIFO)
         NART = 0: retransmite automaticamente se não houver ACK === */
  CAN1->MCR = (CAN1->MCR & ~(CAN_MCR_TTCM | CAN_MCR_NART | CAN_MCR_RFLM))
            | CAN_MCR_ABOM | CAN_MCR_AWUM | CAN_MCR_TXFP;

  /* === Bit timing (modo normal: LBKM = SILM = 0) === */
  CAN1->BTR = ((CAN_SJW - 1U)       << CAN_BTR_SJW_Pos) |
              ((CAN_BS2 - 1U)       << CAN_BTR_TS2_Pos) |
              ((CAN_BS1 - 1U)       << CAN_BTR_TS1_Pos) |
              ((CAN_PRESCALER - 1U) << CAN_BTR_BRP_Pos);

  /* === Filtro 0: máscara 32 bits, aceita tudo, vai para a FIFO0 === */
  CAN1->FMR   |=  CAN_FMR_FINIT;
  CAN1->FA1R  &= ~(1U << 0);        // desativa o filtro 0 para configurar
  CAN1->FM1R  &= ~(1U << 0);        // modo máscara
  CAN1->FS1R  |=  (1U << 0);        // escala 32 bits
  CAN1->FFA1R &= ~(1U << 0);        // FIFO0
  CAN1->sFilterRegister[0].FR1 = 0; // ID
  CAN1->sFilterRegister[0].FR2 = 0; // máscara 0 = aceita qualquer ID
  CAN1->FA1R  |=  (1U << 0);        // ativa
  CAN1->FMR   &= ~CAN_FMR_FINIT;

  /* === Interrupção de recepção (mensagem pendente na FIFO0) === */
  CAN1->IER |= CAN_IER_FMPIE0;
  NVIC_SetPriority(CAN1_RX0_IRQn, 5);   // abaixo do DMA/TIM3 do controle
  NVIC_EnableIRQ(CAN1_RX0_IRQn);

  /* === Sai do modo init: precisa ver 11 bits recessivos no barramento === */
  CAN1->MCR &= ~CAN_MCR_INRQ;
  t = 0;
  while (CAN1->MSR & CAN_MSR_INAK) {
    if (++t > CAN_TIMEOUT) return false;   // RX preso em 0: transceiver/fiação
  }
  return true;
}

bool can_send(const can_msg_t *msg) {
  uint32_t tsr = CAN1->TSR;
  if (!(tsr & (CAN_TSR_TME0 | CAN_TSR_TME1 | CAN_TSR_TME2))) {
    return false;                               // 3 mailboxes ocupados
  }
  uint32_t mb = (tsr & CAN_TSR_CODE) >> CAN_TSR_CODE_Pos;  // próximo livre

  uint32_t tir = msg->extended
               ? ((msg->id & 0x1FFFFFFFU) << CAN_TI0R_EXID_Pos) | CAN_TI0R_IDE
               : ((msg->id & 0x7FFU)      << CAN_TI0R_STID_Pos);
  if (msg->rtr) tir |= CAN_TI0R_RTR;

  uint8_t dlc = msg->dlc > 8U ? 8U : msg->dlc;
  const uint8_t *d = msg->data;

  CAN1->sTxMailBox[mb].TDTR = dlc;
  CAN1->sTxMailBox[mb].TDLR = (uint32_t)d[0] | ((uint32_t)d[1] << 8) |
                              ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
  CAN1->sTxMailBox[mb].TDHR = (uint32_t)d[4] | ((uint32_t)d[5] << 8) |
                              ((uint32_t)d[6] << 16) | ((uint32_t)d[7] << 24);
  CAN1->sTxMailBox[mb].TIR  = tir | CAN_TI0R_TXRQ;     // dispara a transmissão
  return true;
}

__attribute__((weak)) void can_rx_callback(const can_msg_t *msg) {
  (void)msg;
}

void CAN1_RX0_IRQHandler(void) {
  while (CAN1->RF0R & CAN_RF0R_FMP0) {
    can_msg_t m;
    uint32_t rir  = CAN1->sFIFOMailBox[0].RIR;
    uint32_t rdtr = CAN1->sFIFOMailBox[0].RDTR;
    uint32_t rdlr = CAN1->sFIFOMailBox[0].RDLR;
    uint32_t rdhr = CAN1->sFIFOMailBox[0].RDHR;
    CAN1->RF0R |= CAN_RF0R_RFOM0;                       // libera a posição da FIFO

    m.extended = (rir & CAN_RI0R_IDE) != 0;
    m.rtr      = (rir & CAN_RI0R_RTR) != 0;
    m.id       = m.extended ? (rir >> CAN_RI0R_EXID_Pos)
                            : (rir >> CAN_RI0R_STID_Pos) & 0x7FFU;
    m.dlc      = rdtr & CAN_RDT0R_DLC;
    for (int i = 0; i < 4; i++) {
      m.data[i]     = (uint8_t)(rdlr >> (8 * i));
      m.data[i + 4] = (uint8_t)(rdhr >> (8 * i));
    }
    can_rx_callback(&m);
  }
  if (CAN1->RF0R & CAN_RF0R_FOVR0) {                    // FIFO encheu: perdeu msg
    CAN1->RF0R |= CAN_RF0R_FOVR0;
  }
}

uint8_t can_tx_errors(void) { return (CAN1->ESR & CAN_ESR_TEC) >> CAN_ESR_TEC_Pos; }
uint8_t can_rx_errors(void) { return (CAN1->ESR & CAN_ESR_REC) >> CAN_ESR_REC_Pos; }
bool    can_bus_off(void)   { return (CAN1->ESR & CAN_ESR_BOFF) != 0; }

#endif /* MCU_F7 */
