#ifndef DRV_UART_H
#define DRV_UART_H

#include "Ifx_Types.h"

#define ISR_PRIORITY_ASCLIN0_RX  20
#define ISR_PRIORITY_ASCLIN0_TX  21
#define ISR_PRIORITY_ASCLIN0_ER  22

#define UART_RX_BUF_SIZE  64
#define UART_TX_BUF_SIZE  64

void DrvUart_Init(void);
boolean DrvUart_Read(uint8 *byte);
void DrvUart_Write(uint8 byte);

#endif /* DRV_UART_H */
