#include "Drv_Dio.h"
#include "Port/Std/IfxPort.h"

/* Direction GPIO mapping:
 * FL: IN1=P33.2, IN2=P33.3  (X102 pin 16/15)
 * FR: IN3=P33.1, IN4=P33.12 (X102 pin 17/18)
 * RL: IN1=P00.0, IN2=P00.1  (X103)
 * RR: IN3=P00.2, IN4=P00.3  (X103)
 */

void DrvDio_Init(void)
{
    /* LED1 (D107): P13.0 push-pull output, blue, low-active */
    IfxPort_setPinModeOutput(&MODULE_P13, 0, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinHigh(&MODULE_P13, 0);

    /* Motor FL: P33.2, P33.3 (X102) */
    IfxPort_setPinModeOutput(&MODULE_P33, 2, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinModeOutput(&MODULE_P33, 3, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinLow(&MODULE_P33, 2);
    IfxPort_setPinLow(&MODULE_P33, 3);

    /* Motor FR: P33.1, P33.12 (X102) */
    IfxPort_setPinModeOutput(&MODULE_P33, 1, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinModeOutput(&MODULE_P33, 12, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinLow(&MODULE_P33, 1);
    IfxPort_setPinLow(&MODULE_P33, 12);

    /* Motor RL: P00.0, P00.1 */
    IfxPort_setPinModeOutput(&MODULE_P00, 0, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinModeOutput(&MODULE_P00, 1, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinLow(&MODULE_P00, 0);
    IfxPort_setPinLow(&MODULE_P00, 1);

    /* Motor RR: P00.2, P00.3 */
    IfxPort_setPinModeOutput(&MODULE_P00, 2, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinModeOutput(&MODULE_P00, 3, IfxPort_OutputMode_pushPull, IfxPort_OutputIdx_general);
    IfxPort_setPinLow(&MODULE_P00, 2);
    IfxPort_setPinLow(&MODULE_P00, 3);
}

void DrvDio_SetMotorFL(MotorDirection dir)
{
    switch (dir)
    {
    case MOTOR_FORWARD:
        IfxPort_setPinHigh(&MODULE_P33, 2);
        IfxPort_setPinLow(&MODULE_P33, 3);
        break;
    case MOTOR_REVERSE:
        IfxPort_setPinLow(&MODULE_P33, 2);
        IfxPort_setPinHigh(&MODULE_P33, 3);
        break;
    default:
        IfxPort_setPinLow(&MODULE_P33, 2);
        IfxPort_setPinLow(&MODULE_P33, 3);
        break;
    }
}

void DrvDio_SetMotorFR(MotorDirection dir)
{
    switch (dir)
    {
    case MOTOR_FORWARD:
        IfxPort_setPinLow(&MODULE_P33, 1);
        IfxPort_setPinHigh(&MODULE_P33, 12);
        break;
    case MOTOR_REVERSE:
        IfxPort_setPinHigh(&MODULE_P33, 1);
        IfxPort_setPinLow(&MODULE_P33, 12);
        break;
    default:
        IfxPort_setPinLow(&MODULE_P33, 1);
        IfxPort_setPinLow(&MODULE_P33, 12);
        break;
    }
}

void DrvDio_SetMotorRL(MotorDirection dir)
{
    switch (dir)
    {
    case MOTOR_FORWARD:
        IfxPort_setPinHigh(&MODULE_P00, 0);
        IfxPort_setPinLow(&MODULE_P00, 1);
        break;
    case MOTOR_REVERSE:
        IfxPort_setPinLow(&MODULE_P00, 0);
        IfxPort_setPinHigh(&MODULE_P00, 1);
        break;
    default:
        IfxPort_setPinLow(&MODULE_P00, 0);
        IfxPort_setPinLow(&MODULE_P00, 1);
        break;
    }
}

void DrvDio_SetMotorRR(MotorDirection dir)
{
    switch (dir)
    {
    case MOTOR_FORWARD:
        IfxPort_setPinHigh(&MODULE_P00, 2);
        IfxPort_setPinLow(&MODULE_P00, 3);
        break;
    case MOTOR_REVERSE:
        IfxPort_setPinLow(&MODULE_P00, 2);
        IfxPort_setPinHigh(&MODULE_P00, 3);
        break;
    default:
        IfxPort_setPinLow(&MODULE_P00, 2);
        IfxPort_setPinLow(&MODULE_P00, 3);
        break;
    }
}
