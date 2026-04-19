#include "Drv_Ultrasonic.h"
#include "Port/Std/IfxPort.h"
#include "Gtm/Std/IfxGtm_Tim.h"
#include "_PinMap/IfxGtm_PinMap.h"
#include "Stm/Std/IfxStm.h"

/* Trig: P02.6 (GPIO output) */
#define TRIG_PORT   &MODULE_P02
#define TRIG_PIN    6

/* Echo: P02.7 (TIM0_7 input capture) */
static Ifx_GTM_TIM_CH *echoTimChannel;
static float32 echoClockFreq;

/* Last measured distance */
static volatile float32 distanceCm = 0.0f;

void DrvUltrasonic_Init(void)
{
    Ifx_GTM *gtm = &MODULE_GTM;

    /* Trig pin: P02.6 as push-pull output, initial LOW */
    IfxPort_setPinModeOutput(TRIG_PORT, TRIG_PIN, IfxPort_OutputMode_pushPull,
                             IfxPort_OutputIdx_general);
    IfxPort_setPinLow(TRIG_PORT, TRIG_PIN);

    /* Echo pin: TIM0_7 on P02.7 — PWM measurement mode */
    echoTimChannel = IfxGtm_Tim_getChannel(&gtm->TIM[0], IfxGtm_Tim_Ch_7);

    IfxGtm_Tim_Ch_resetChannel(&gtm->TIM[0], IfxGtm_Tim_Ch_7);

    echoTimChannel->CTRL.U = 0;
    echoTimChannel->CTRL.B.TIM_MODE = IfxGtm_Tim_Mode_pwmMeasurement;
    echoTimChannel->CTRL.B.DSL      = 1;   /* Duty = HIGH level */
    echoTimChannel->CTRL.B.CNTS_SEL = IfxGtm_Tim_CntsSel_cntReg;
    echoTimChannel->CTRL.B.GPR0_SEL = IfxGtm_Tim_GprSel_cnts;
    echoTimChannel->CTRL.B.GPR1_SEL = IfxGtm_Tim_GprSel_cnts;

    IfxGtm_Tim_Ch_setClockSource(echoTimChannel, IfxGtm_Cmu_Clk_0);

    /* Input source: TIM0_7 <- TIN7 <- P02.7 */
    gtm->TIM[0].IN_SRC.B.VAL_7  = 1;
    gtm->TIM[0].IN_SRC.B.MODE_7 = 1;
    echoTimChannel->CTRL.B.CICTRL = IfxGtm_Tim_Input_currentChannel;

    IfxGtm_PinMap_setTimTin(&IfxGtm_TIM0_7_TIN7_P02_7_IN,
                             IfxPort_InputMode_noPullDevice);

    echoClockFreq = IfxGtm_Tim_Ch_getCaptureClockFrequency(gtm, echoTimChannel);

    echoTimChannel->CTRL.B.TIM_EN = 1;
}

void DrvUltrasonic_Trigger(void)
{
    /* Send 10us HIGH pulse on Trig pin */
    IfxPort_setPinHigh(TRIG_PORT, TRIG_PIN);

    /* ~10us delay at 200MHz: 200MHz * 10us = 2000 cycles */
    {
        volatile uint32 i;
        for (i = 0; i < 2000; i++)
        {
            /* wait */
        }
    }

    IfxPort_setPinLow(TRIG_PORT, TRIG_PIN);

    /* Read previous echo capture result */
    if (IfxGtm_Tim_Ch_isNewValueEvent(echoTimChannel))
    {
        uint32 dutyTicks = echoTimChannel->GPR0.B.GPR0;

        if (dutyTicks > 0 && echoClockFreq > 0)
        {
            /* Convert ticks to microseconds */
            float32 pulseUs = (float32)dutyTicks / echoClockFreq * 1000000.0f;

            /* Distance(cm) = pulse(us) / 58 */
            float32 dist = pulseUs / 58.0f;

            /* Clamp to valid range: 2-400cm */
            if (dist < 2.0f) dist = 2.0f;
            if (dist > 400.0f) dist = 400.0f;

            distanceCm = dist;
        }

        IfxGtm_Tim_Ch_clearNewValueEvent(echoTimChannel);
    }
}

float32 DrvUltrasonic_GetDistanceCm(void)
{
    return distanceCm;
}
