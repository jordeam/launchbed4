#pragma once
/*
 * CAN1 (bxCAN) para STM32F722, 250 kbit/s, transceiver TJA1050
 *   PB8 = CAN1_RX (AF9), PB9 = CAN1_TX (AF9)
 */
#include <stdint.h>
#include <stdbool.h>

typedef struct {
  uint32_t id;        // 11 bits (standard) ou 29 bits (extended)
  bool     extended;  // true = ID de 29 bits
  bool     rtr;       // remote frame
  uint8_t  dlc;       // 0..8
  uint8_t  data[8];
} can_msg_t;

// Retorna false se o CAN não entrou/saiu do modo init (barramento/transceiver)
bool can_init(void);

// Coloca a mensagem num mailbox livre. Retorna false se os 3 estiverem ocupados.
bool can_send(const can_msg_t *msg);

// Callback chamado no IRQ a cada mensagem recebida (weak: redefina no seu código)
void can_rx_callback(const can_msg_t *msg);

// Contadores de erro (TEC/REC) e estado bus-off
uint8_t can_tx_errors(void);
uint8_t can_rx_errors(void);
bool    can_bus_off(void);
