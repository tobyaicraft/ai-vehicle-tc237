#ifndef DRV_DIO_H
#define DRV_DIO_H

#include "Ifx_Types.h"

typedef enum
{
    MOTOR_STOP    = 0,
    MOTOR_FORWARD = 1,
    MOTOR_REVERSE = 2
} MotorDirection;

void DrvDio_Init(void);
void DrvDio_SetMotorFL(MotorDirection dir);
void DrvDio_SetMotorFR(MotorDirection dir);
void DrvDio_SetMotorRL(MotorDirection dir);
void DrvDio_SetMotorRR(MotorDirection dir);

#endif /* DRV_DIO_H */
