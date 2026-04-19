#ifndef DRV_ADC_H
#define DRV_ADC_H

#include "Ifx_Types.h"

void DrvAdc_Init(void);

/* IR distance sensors */
uint16 DrvAdc_GetIrLeft(void);   /* AN1  — Group 0, Channel 1 */
uint16 DrvAdc_GetIrRight(void);  /* AN12 — Group 1, Channel 4 */

#endif /* DRV_ADC_H */
