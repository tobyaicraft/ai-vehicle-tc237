#ifndef DRV_UART_H
#define DRV_UART_H

#include "Ifx_Types.h"

#define ISR_PRIORITY_ASCLIN0_RX  20
#define ISR_PRIORITY_ASCLIN0_TX  21
#define ISR_PRIORITY_ASCLIN0_ER  22

#define UART_RX_BUF_SIZE  64
#define UART_TX_BUF_SIZE  64

/* ASCLIN1 ISR priorities (PL2303 USB-TTL on P15.4/P15.5) */
#define ISR_PRIORITY_ASCLIN1_RX  30
#define ISR_PRIORITY_ASCLIN1_TX  31
#define ISR_PRIORITY_ASCLIN1_ER  32

/* ASCLIN0 — existing UART (P15.2/P15.3) */
void DrvUart_Init(void);
boolean DrvUart_Read(uint8 *byte);
void DrvUart_Write(uint8 byte);
void DrvUart_WriteString(const char *str);

/* ASCLIN1 — PL2303 USB-TTL (P15.4 TX, P15.5 RX) */
void DrvUart1_Init(void);
void DrvUart1_Write(uint8 byte);
void DrvUart1_WriteString(const char *str);

#endif /* DRV_UART_H */
