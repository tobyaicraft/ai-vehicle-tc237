#include "Drv_Uart.h"
#include "Asclin/Asc/IfxAsclin_Asc.h"
#include "_PinMap/IfxAsclin_PinMap.h"
#include "IfxCpu_Irq.h"

/* ASCLIN0 ASC (UART) handle */
static IfxAsclin_Asc asc0;

/* Software FIFO buffers */
static uint8 rxBuffer[UART_RX_BUF_SIZE + sizeof(Ifx_Fifo) + 8];
static uint8 txBuffer[UART_TX_BUF_SIZE + sizeof(Ifx_Fifo) + 8];

/* ASCLIN1 ASC (UART) handle — PL2303 USB-TTL */
static IfxAsclin_Asc asc1;

/* ASCLIN1 Software FIFO buffers */
static uint8 rxBuffer1[UART_RX_BUF_SIZE + sizeof(Ifx_Fifo) + 8];
static uint8 txBuffer1[UART_TX_BUF_SIZE + sizeof(Ifx_Fifo) + 8];

/* --- ISRs --- */
IFX_INTERRUPT(ISR_Asclin0_Rx, 0, ISR_PRIORITY_ASCLIN0_RX)
{
    IfxAsclin_Asc_isrReceive(&asc0);
}

IFX_INTERRUPT(ISR_Asclin0_Tx, 0, ISR_PRIORITY_ASCLIN0_TX)
{
    IfxAsclin_Asc_isrTransmit(&asc0);
}

IFX_INTERRUPT(ISR_Asclin0_Er, 0, ISR_PRIORITY_ASCLIN0_ER)
{
    IfxAsclin_Asc_isrError(&asc0);
}

/* --- Init --- */
void DrvUart_Init(void)
{
    IfxAsclin_Asc_Config config;
    IfxAsclin_Asc_initModuleConfig(&config, &MODULE_ASCLIN0);

    /* Baudrate: 115200, 8N1 */
    config.baudrate.baudrate  = 115200;
    config.baudrate.oversampling = IfxAsclin_OversamplingFactor_16;

    /* Frame: 8 data bits, no parity, 1 stop bit */
    config.frame.dataLength   = IfxAsclin_DataLength_8;
    config.frame.stopBit      = IfxAsclin_StopBit_1;
    config.frame.parityBit    = FALSE;

    /* FIFO config */
    config.fifo.inWidth       = IfxAsclin_TxFifoInletWidth_1;
    config.fifo.outWidth      = IfxAsclin_RxFifoOutletWidth_1;

    /* Interrupt priorities */
    config.interrupt.rxPriority = ISR_PRIORITY_ASCLIN0_RX;
    config.interrupt.txPriority = ISR_PRIORITY_ASCLIN0_TX;
    config.interrupt.erPriority = ISR_PRIORITY_ASCLIN0_ER;
    config.interrupt.typeOfService = IfxSrc_Tos_cpu0;

    /* Pins: TX = P15.2 (X102 pin 31), RX = P15.3 (X102 pin 32) */
    const IfxAsclin_Asc_Pins pins = {
        .cts  = NULL_PTR,
        .rts  = NULL_PTR,
        .rx   = &IfxAsclin0_RXB_P15_3_IN,
        .rxMode = IfxPort_InputMode_pullUp,
        .tx   = &IfxAsclin0_TX_P15_2_OUT,
        .txMode = IfxPort_OutputMode_pushPull,
    };
    config.pins = &pins;

    /* Software FIFO buffers */
    config.rxBuffer     = rxBuffer;
    config.rxBufferSize = UART_RX_BUF_SIZE;
    config.txBuffer     = txBuffer;
    config.txBufferSize = UART_TX_BUF_SIZE;

    IfxAsclin_Asc_initModule(&asc0, &config);
}

/* --- Read 1 byte (non-blocking) --- */
boolean DrvUart_Read(uint8 *byte)
{
    if (IfxAsclin_Asc_getReadCount(&asc0) > 0)
    {
        Ifx_SizeT count = 1;
        IfxAsclin_Asc_read(&asc0, byte, &count, TIME_NULL);
        return (count == 1) ? TRUE : FALSE;
    }
    return FALSE;
}

/* --- Write 1 byte --- */
void DrvUart_Write(uint8 byte)
{
    Ifx_SizeT count = 1;
    IfxAsclin_Asc_write(&asc0, &byte, &count, TIME_INFINITE);
}

void DrvUart_WriteString(const char *str)
{
    while (*str != '\0')
    {
        DrvUart_Write((uint8)*str);
        str++;
    }
}

/* ===================== ASCLIN1 — PL2303 USB-TTL ===================== */

IFX_INTERRUPT(ISR_Asclin1_Rx, 0, ISR_PRIORITY_ASCLIN1_RX)
{
    IfxAsclin_Asc_isrReceive(&asc1);
}

IFX_INTERRUPT(ISR_Asclin1_Tx, 0, ISR_PRIORITY_ASCLIN1_TX)
{
    IfxAsclin_Asc_isrTransmit(&asc1);
}

IFX_INTERRUPT(ISR_Asclin1_Er, 0, ISR_PRIORITY_ASCLIN1_ER)
{
    IfxAsclin_Asc_isrError(&asc1);
}

void DrvUart1_Init(void)
{
    IfxAsclin_Asc_Config config;
    IfxAsclin_Asc_initModuleConfig(&config, &MODULE_ASCLIN1);

    /* Baudrate: 115200, 8N1 */
    config.baudrate.baudrate     = 115200;
    config.baudrate.oversampling = IfxAsclin_OversamplingFactor_16;

    config.frame.dataLength = IfxAsclin_DataLength_8;
    config.frame.stopBit    = IfxAsclin_StopBit_1;
    config.frame.parityBit  = FALSE;

    config.fifo.inWidth  = IfxAsclin_TxFifoInletWidth_1;
    config.fifo.outWidth = IfxAsclin_RxFifoOutletWidth_1;

    /* Interrupt priorities */
    config.interrupt.rxPriority    = ISR_PRIORITY_ASCLIN1_RX;
    config.interrupt.txPriority    = ISR_PRIORITY_ASCLIN1_TX;
    config.interrupt.erPriority    = ISR_PRIORITY_ASCLIN1_ER;
    config.interrupt.typeOfService = IfxSrc_Tos_cpu0;

    /* Pins: TX = P15.4, RX = P15.5 */
    const IfxAsclin_Asc_Pins pins = {
        .cts    = NULL_PTR,
        .rts    = NULL_PTR,
        .rx     = &IfxAsclin1_RXB_P15_5_IN,
        .rxMode = IfxPort_InputMode_pullUp,
        .tx     = &IfxAsclin1_TX_P15_4_OUT,
        .txMode = IfxPort_OutputMode_pushPull,
    };
    config.pins = &pins;

    /* Software FIFO buffers */
    config.rxBuffer     = rxBuffer1;
    config.rxBufferSize = UART_RX_BUF_SIZE;
    config.txBuffer     = txBuffer1;
    config.txBufferSize = UART_TX_BUF_SIZE;

    IfxAsclin_Asc_initModule(&asc1, &config);
}

void DrvUart1_Write(uint8 byte)
{
    Ifx_SizeT count = 1;
    IfxAsclin_Asc_write(&asc1, &byte, &count, TIME_INFINITE);
}

void DrvUart1_WriteString(const char *str)
{
    while (*str != '\0')
    {
        DrvUart1_Write((uint8)*str);
        str++;
    }
}
