#include "App_Scheduler.h"
#include "Drv_Stm.h"
#include "Drv_Can.h"
#include "Drv_Pwm.h"
#include "Drv_Dio.h"
#include "Drv_Uart.h"
#include "Drv_Adc.h"
#include "Drv_Ultrasonic.h"
#include "App_Vehicle.h"
#include "Port/Std/IfxPort.h"
#include "IfxCpu_Irq.h"

static volatile uint32 counter_1ms;
static volatile uint8 flag_1ms;
static volatile uint8 flag_10ms;
static volatile uint8 flag_100ms;

IFX_INTERRUPT(ISR_Stm0_Compare0, 0, ISR_PRIORITY_STM0)
{
    IfxStm_clearCompareFlag(&MODULE_STM0, stmConfig.comparator);
    IfxStm_increaseCompare(&MODULE_STM0, stmConfig.comparator, stmConfig.ticks);

    flag_1ms = 1;
    counter_1ms++;

    if (counter_1ms % 10 == 0)
    {
        flag_10ms = 1;
    }

    if (counter_1ms % 100 == 0)
    {
        flag_100ms = 1;
        counter_1ms = 0;
    }
}

void Scheduler_init(void)
{
    AppVehicle_Init();
}

static void Task_1ms(void)
{
    /* Reserved for future use */
}

static volatile uint16 canRxAdcValue = 0;
static volatile uint8  ledState = 0;

/* UART debug variables - visible in debugger Watch window */
volatile uint8  g_uartLastRx    = 0;    /* Last received byte (ASCII) */
volatile uint32 g_uartRxCount   = 0;    /* Total received count */
volatile uint8  g_uartRxFlag    = 0;    /* 1 = new data received */

static void Task_10ms(void)
{
    /* Poll CAN RX for ADC value from TC275 */
    uint16 adcVal;
    if (DrvCan_ReceiveAdcValue(&adcVal))
    {
        canRxAdcValue = adcVal;
    }

    /* LED control: ADC > 2048 -> ON, <= 2048 -> OFF */
    ledState = (canRxAdcValue > 2048) ? 1 : 0;

    /* LED1 (P13.0) is low-active: LOW = ON, HIGH = OFF */
    if (ledState != 0)
    {
        IfxPort_setPinLow(&MODULE_P13, 0);
    }
    else
    {
        IfxPort_setPinHigh(&MODULE_P13, 0);
    }

    /* UART RX: 1-byte command from RPi5 → update vehicle command */
    {
        uint8 rxByte;
        if (DrvUart_Read(&rxByte))
        {
            g_uartLastRx  = rxByte;
            g_uartRxCount++;
            g_uartRxFlag  = 1;

            switch (rxByte)
            {
            case 'F': g_vehicleCmd = VEHICLE_FORWARD;    break;
            case 'B': g_vehicleCmd = VEHICLE_REVERSE;    break;
            case 'L': g_vehicleCmd = VEHICLE_SPIN_LEFT;  break;
            case 'R': g_vehicleCmd = VEHICLE_SPIN_RIGHT; break;
            case 'S': g_vehicleCmd = VEHICLE_STOP;       break;
            default:  break;
            }
        }
    }

    /* Vehicle control: convert command -> 4 motor duty + direction */
    AppVehicle_Update();

    /* TIM capture update */
    DrvPwm_UpdateCapture();
}

/* Simple uint16 to decimal string */
static void Uint16ToStr(uint16 val, char *buf)
{
    char tmp[6];
    int i = 0;

    if (val == 0)
    {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }

    while (val > 0)
    {
        tmp[i++] = '0' + (val % 10);
        val /= 10;
    }

    /* Reverse */
    int j;
    for (j = 0; j < i; j++)
    {
        buf[j] = tmp[i - 1 - j];
    }
    buf[j] = '\0';
}

static void Task_100ms(void)
{
    /* Send LED status back to TC275 via CAN (ID 0x100) */
    DrvCan_SendLedStatus(ledState);

    /* Trigger ultrasonic & read previous result */
    DrvUltrasonic_Trigger();

    /* Read IR sensors + ultrasonic, send via UART0 (ASCLIN0 → RPi5) */
    /* Format: "L:xxxx,R:xxxx,U:xxx\r\n" */
    {
        uint16 irLeft  = DrvAdc_GetIrLeft();
        uint16 irRight = DrvAdc_GetIrRight();
        uint16 usDist  = (uint16)DrvUltrasonic_GetDistanceCm();
        char str[16];

        DrvUart_WriteString("L:");
        Uint16ToStr(irLeft, str);
        DrvUart_WriteString(str);
        DrvUart_WriteString(",R:");
        Uint16ToStr(irRight, str);
        DrvUart_WriteString(str);
        DrvUart_WriteString(",U:");
        Uint16ToStr(usDist, str);
        DrvUart_WriteString(str);
        DrvUart_WriteString("\r\n");
    }
}

void Scheduler_run(void)
{
    if (flag_1ms)
    {
        flag_1ms = 0;
        Task_1ms();
    }

    if (flag_10ms)
    {
        flag_10ms = 0;
        Task_10ms();
    }

    if (flag_100ms)
    {
        flag_100ms = 0;
        Task_100ms();
    }
}
