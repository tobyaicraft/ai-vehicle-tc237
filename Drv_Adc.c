#include "Drv_Adc.h"
#include "Vadc/Adc/IfxVadc_Adc.h"

/* VADC handles */
static IfxVadc_Adc vadc;

/* Group 0: AN1 (Channel 1) — Left IR sensor */
static IfxVadc_Adc_Group   adcGroup0;
static IfxVadc_Adc_Channel adcCh_IrLeft;

/* Group 1: AN12 (Channel 4) — Right IR sensor */
static IfxVadc_Adc_Group   adcGroup1;
static IfxVadc_Adc_Channel adcCh_IrRight;

void DrvAdc_Init(void)
{
    /* ---- Module init ---- */
    IfxVadc_Adc_Config adcConfig;
    IfxVadc_Adc_initModuleConfig(&adcConfig, &MODULE_VADC);
    IfxVadc_Adc_initModule(&vadc, &adcConfig);

    /* ---- Group 0: Left IR (AN1 = Group0, Ch1) ---- */
    {
        IfxVadc_Adc_GroupConfig groupConfig;
        IfxVadc_Adc_initGroupConfig(&groupConfig, &vadc);

        groupConfig.groupId = IfxVadc_GroupId_0;
        groupConfig.master  = IfxVadc_GroupId_0;

        groupConfig.arbiter.requestSlotScanEnabled = TRUE;
        groupConfig.scanRequest.autoscanEnabled     = TRUE;
        groupConfig.scanRequest.triggerConfig.gatingMode = IfxVadc_GatingMode_always;

        IfxVadc_Adc_initGroup(&adcGroup0, &groupConfig);

        /* Channel 1 */
        IfxVadc_Adc_ChannelConfig chConfig;
        IfxVadc_Adc_initChannelConfig(&chConfig, &adcGroup0);

        chConfig.channelId      = IfxVadc_ChannelId_1;
        chConfig.resultRegister = IfxVadc_ChannelResult_1;

        IfxVadc_Adc_initChannel(&adcCh_IrLeft, &chConfig);

        uint32 channels = (1 << 1);
        uint32 mask     = (1 << 1);
        IfxVadc_Adc_setScan(&adcGroup0, channels, mask);
        IfxVadc_Adc_startScan(&adcGroup0);
    }

    /* ---- Group 1: Right IR (AN12 = Group1, Ch4) ---- */
    {
        IfxVadc_Adc_GroupConfig groupConfig;
        IfxVadc_Adc_initGroupConfig(&groupConfig, &vadc);

        groupConfig.groupId = IfxVadc_GroupId_1;
        groupConfig.master  = IfxVadc_GroupId_1;

        groupConfig.arbiter.requestSlotScanEnabled = TRUE;
        groupConfig.scanRequest.autoscanEnabled     = TRUE;
        groupConfig.scanRequest.triggerConfig.gatingMode = IfxVadc_GatingMode_always;

        IfxVadc_Adc_initGroup(&adcGroup1, &groupConfig);

        /* Channel 0 (AN12 = Group1, Ch0, P41.0) */
        IfxVadc_Adc_ChannelConfig chConfig;
        IfxVadc_Adc_initChannelConfig(&chConfig, &adcGroup1);

        chConfig.channelId      = IfxVadc_ChannelId_0;
        chConfig.resultRegister = IfxVadc_ChannelResult_0;

        IfxVadc_Adc_initChannel(&adcCh_IrRight, &chConfig);

        uint32 channels = (1 << 0);
        uint32 mask     = (1 << 0);
        IfxVadc_Adc_setScan(&adcGroup1, channels, mask);
        IfxVadc_Adc_startScan(&adcGroup1);
    }
}

uint16 DrvAdc_GetIrLeft(void)
{
    Ifx_VADC_RES result;
    result = IfxVadc_Adc_getResult(&adcCh_IrLeft);

    if (result.B.VF)
    {
        return (uint16)result.B.RESULT;
    }
    return 0;
}

uint16 DrvAdc_GetIrRight(void)
{
    Ifx_VADC_RES result;
    result = IfxVadc_Adc_getResult(&adcCh_IrRight);

    if (result.B.VF)
    {
        return (uint16)result.B.RESULT;
    }
    return 0;
}
