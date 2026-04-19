#ifndef DRV_ULTRASONIC_H
#define DRV_ULTRASONIC_H

#include "Ifx_Types.h"

void DrvUltrasonic_Init(void);
void DrvUltrasonic_Trigger(void);
float32 DrvUltrasonic_GetDistanceCm(void);

#endif /* DRV_ULTRASONIC_H */
