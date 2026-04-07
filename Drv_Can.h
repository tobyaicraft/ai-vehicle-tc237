#ifndef DRV_CAN_H
#define DRV_CAN_H

#include "Ifx_Types.h"

void DrvCan_Init(void);
void DrvCan_SendLedStatus(uint8 ledStatus);
boolean DrvCan_ReceiveAdcValue(uint16 *adcValue);

#endif /* DRV_CAN_H */
