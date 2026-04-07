#include "Drv_Pwm.h"
#include "Gtm/Tom/Timer/IfxGtm_Tom_Timer.h"
#include "Gtm/Std/IfxGtm_Tim.h"
#include "_PinMap/IfxGtm_PinMap.h"

/* PWM output via TOM Timer API
 * FL: TOM0_0  -> TOUT26 -> P33.4  (X102 pin 14)
 * FR: TOM0_1  -> TOUT27 -> P33.5  (X102 pin 13)
 * RL: TOM0_6  -> TOUT4  -> P02.4  (X103 pin 17)
 * RR: TOM0_13 -> TOUT5  -> P02.5  (X103 pin 15)
 */
static IfxGtm_Tom_Timer tomTimerFL;
static IfxGtm_Tom_Timer tomTimerFR;
static IfxGtm_Tom_Timer tomTimerRL;
static IfxGtm_Tom_Timer tomTimerRR;

/* TIM channel pointer for polling */
static Ifx_GTM_TIM_CH *timChannel;
static float32 captureClockFreq;

/* Debug variables - visible in debugger */
volatile float32 g_periodMs    = 0.0f;
volatile float32 g_dutyPercent = 0.0f;

static void initTomPwm(IfxGtm_Tom_Timer *timer, Ifx_GTM *gtm,
                        IfxGtm_Tom tom, IfxGtm_Tom_Ch ch,
                        IfxGtm_Tom_ToutMap *pin)
{
    IfxGtm_Tom_Timer_Config timerConfig;
    IfxGtm_Tom_Timer_initConfig(&timerConfig, gtm);

    timerConfig.base.frequency       = 100;
    timerConfig.base.isrPriority     = 0;
    timerConfig.base.isrProvider     = IfxSrc_Tos_cpu0;
    timerConfig.base.minResolution   = (1.0 / timerConfig.base.frequency) / 1000;
    timerConfig.tom                  = tom;
    timerConfig.timerChannel         = ch;
    timerConfig.clock                = IfxGtm_Tom_Ch_ClkSrc_cmuFxclk2;

    timerConfig.triggerOut                      = pin;
    timerConfig.base.trigger.outputEnabled      = TRUE;
    timerConfig.base.trigger.enabled            = TRUE;
    timerConfig.base.trigger.triggerPoint        = 500000 / 256;
    timerConfig.base.trigger.risingEdgeAtPeriod = TRUE;

    IfxGtm_Tom_Timer_init(timer, &timerConfig);
    IfxGtm_Tom_Timer_run(timer);
}

static void setDuty(IfxGtm_Tom_Timer *timer, float32 dutyPercent)
{
    if (dutyPercent < 0.0f) dutyPercent = 0.0f;
    if (dutyPercent > 100.0f) dutyPercent = 100.0f;

    Ifx_TimerValue period = IfxGtm_Tom_Timer_getPeriod(timer);
    Ifx_TimerValue triggerPoint = (Ifx_TimerValue)(period * dutyPercent / 100.0f);

    IfxGtm_Tom_Timer_disableUpdate(timer);
    IfxGtm_Tom_Timer_setTrigger(timer, triggerPoint);
    IfxGtm_Tom_Timer_applyUpdate(timer);
}

void DrvPwm_Init(void)
{
    Ifx_GTM *gtm = &MODULE_GTM;

    /* Enable GTM module */
    IfxGtm_enable(gtm);

    /* Configure GTM clocks */
    IfxGtm_Cmu_setGclkFrequency(gtm, 100000000.0f);
    IfxGtm_Cmu_setClkFrequency(gtm, IfxGtm_Cmu_Clk_0, 100000000.0f);

    /* FL: TOM0_0 -> P33.4 */
    initTomPwm(&tomTimerFL, gtm, IfxGtm_Tom_0, IfxGtm_Tom_Ch_0,
               &IfxGtm_TOM0_0_TOUT26_P33_4_OUT);

    /* FR: TOM0_1 -> P33.5 */
    initTomPwm(&tomTimerFR, gtm, IfxGtm_Tom_0, IfxGtm_Tom_Ch_1,
               &IfxGtm_TOM0_1_TOUT27_P33_5_OUT);

    /* RL: TOM0_6 -> P02.4 */
    initTomPwm(&tomTimerRL, gtm, IfxGtm_Tom_0, IfxGtm_Tom_Ch_6,
               &IfxGtm_TOM0_6_TOUT4_P02_4_OUT);

    /* RR: TOM0_13 -> P02.5 */
    initTomPwm(&tomTimerRR, gtm, IfxGtm_Tom_0, IfxGtm_Tom_Ch_13,
               &IfxGtm_TOM0_13_TOUT5_P02_5_OUT);

    /* ========== TIM Input Capture: TIM0_0 -> TIN0 -> P02.0 (polling) ========== */
    {
        timChannel = IfxGtm_Tim_getChannel(&gtm->TIM[0], IfxGtm_Tim_Ch_0);

        IfxGtm_Tim_Ch_resetChannel(&gtm->TIM[0], IfxGtm_Tim_Ch_0);

        timChannel->CTRL.U = 0;
        timChannel->CTRL.B.TIM_MODE = IfxGtm_Tim_Mode_pwmMeasurement;
        timChannel->CTRL.B.DSL      = 1;
        timChannel->CTRL.B.CNTS_SEL = IfxGtm_Tim_CntsSel_cntReg;
        timChannel->CTRL.B.GPR0_SEL = IfxGtm_Tim_GprSel_cnts;
        timChannel->CTRL.B.GPR1_SEL = IfxGtm_Tim_GprSel_cnts;

        IfxGtm_Tim_Ch_setClockSource(timChannel, IfxGtm_Cmu_Clk_0);

        gtm->TIM[0].IN_SRC.B.VAL_0 = 1;
        gtm->TIM[0].IN_SRC.B.MODE_0 = 1;
        timChannel->CTRL.B.CICTRL = IfxGtm_Tim_Input_currentChannel;

        IfxGtm_PinMap_setTimTin(&IfxGtm_TIM0_0_TIN0_P02_0_IN, IfxPort_InputMode_noPullDevice);

        captureClockFreq = IfxGtm_Tim_Ch_getCaptureClockFrequency(gtm, timChannel);

        timChannel->CTRL.B.TIM_EN = 1;
    }

    /* Enable CMU clocks after all configuration */
    IfxGtm_Cmu_enableClocks(gtm, IFXGTM_CMU_CLKEN_CLK0);
    IfxGtm_Cmu_enableClocks(gtm, IFXGTM_CMU_CLKEN_FXCLK);
}

void DrvPwm_SetDutyFL(float32 dutyPercent) { setDuty(&tomTimerFL, dutyPercent); }
void DrvPwm_SetDutyFR(float32 dutyPercent) { setDuty(&tomTimerFR, dutyPercent); }
void DrvPwm_SetDutyRL(float32 dutyPercent) { setDuty(&tomTimerRL, dutyPercent); }
void DrvPwm_SetDutyRR(float32 dutyPercent) { setDuty(&tomTimerRR, dutyPercent); }

void DrvPwm_UpdateCapture(void)
{
    if (IfxGtm_Tim_Ch_isNewValueEvent(timChannel))
    {
        uint32 dutyTicks   = timChannel->GPR0.B.GPR0;
        uint32 periodTicks = timChannel->GPR1.B.GPR1;

        if (periodTicks > 0)
        {
            g_periodMs    = (float32)periodTicks / captureClockFreq * 1000.0f;
            g_dutyPercent = (float32)dutyTicks / (float32)periodTicks * 100.0f;
        }

        IfxGtm_Tim_Ch_clearNewValueEvent(timChannel);
    }
}
