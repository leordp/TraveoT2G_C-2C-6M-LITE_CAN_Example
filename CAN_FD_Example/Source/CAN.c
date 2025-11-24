#include <stdint.h>
#include <stdbool.h>
#include "cy_pdl.h"
#include "cycfg.h"
#include "cybsp.h"
#include <string.h>

#include "CAN.h"
#include "LED.h"


/* CAN context (exported in header) */
cy_stc_canfd_context_t canfd_context;

/* LED behavior state */
extern led_command_t led_mode;


/* CAN interrupt */
static cy_stc_sysint_t canfd_irq_cfg =
{
    .intrSrc      = (NvicMux2_IRQn << CY_SYSINT_INTRSRC_MUXIRQ_SHIFT) | CANFD_IRQ_0,
    .intrPriority = 1,
};

/* CAN channel number macro (match your project) */
#define CAN_HW_CHANNEL 1

/* Forward declarations */
static void can_send_led_state(uint8_t ledState);


/* CAN IRQ wrapper */
void isr_canfd(void)
{
    Cy_CANFD_IrqHandler(CANFD_HW, CAN_HW_CHANNEL, &canfd_context);
}

/* Initialize CAN peripheral and callbacks */
void CAN_Init(void)
{
    cy_en_canfd_status_t status;

    /* Install interrupt handler and enable NVIC */
    (void) Cy_SysInt_Init(&canfd_irq_cfg, &isr_canfd);
    NVIC_EnableIRQ(NvicMux2_IRQn);

    /* Initialize CANFD (used for classic CAN as well on T2G) */
    status = Cy_CANFD_Init(CANFD_HW, CAN_HW_CHANNEL, &CANFD_config, &canfd_context);
    if (status != CY_CANFD_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Ensure the rxCallback in generated config points to our function.
       Some projects set this in generated files; set it explicitly here. */
    CANFD_config.rxCallback = canfd_rx_callback;
}

/* Transmit a small 1-byte message with the LED state as an ACK.
   Uses a local tx buffer structures to avoid touching generated globals. */
static void can_send_led_state(uint8_t ledState)
{
    cy_stc_canfd_tx_buffer_t txBuf;
    cy_stc_canfd_t0_t t0;
    cy_stc_canfd_t1_t t1;
    static uint32_t txData[2]; /* at least one 32-bit word; use two to be safe */

    memset(&txBuf, 0, sizeof(txBuf));
    memset(&t0,  0, sizeof(t0));
    memset(&t1,  0, sizeof(t1));
    txData[0] = 0;
    txData[1] = 0;

    /* Fill data (first byte = state) */
    ((uint8_t*)txData)[0] = ledState;

    /* T0 fields (identifier + format) */
    t0.id  = CAN_RESPONSE_ID;
    t0.rtr = CY_CANFD_RTR_DATA_FRAME;
    t0.xtd = CY_CANFD_XTD_STANDARD_ID; /* standard ID */
    t0.esi = CY_CANFD_ESI_ERROR_ACTIVE;

    /* T1 fields: classic CAN frame => FDF = 0, BRS = 0 */
    t1.dlc = 1U;                   /* 1 byte payload */
    t1.brs = false;
    t1.fdf = 0;
    t1.efc = false;
    t1.mm = 0U;

    txBuf.t0_f = &t0;
    txBuf.t1_f = &t1;
    txBuf.data_area_f = txData;

    /* Transmit using buffer index 0 (or whatever is available) */
    cy_en_canfd_status_t st = Cy_CANFD_UpdateAndTransmitMsgBuffer(
                                CANFD_HW,
                                CAN_HW_CHANNEL,
                                &txBuf,
                                0U, /* tx buffer index */
                                &canfd_context);
    (void) st; /* optionally check for success */
}

/* Public wrapper to send current LED state now */
void CAN_SendLedStateNow(void)
{
    uint8_t state;
    switch (led_mode)
    {
    	case LED_CMD_OFF:
    		state = LED_STATE_OFF;
    		break;
    	case LED_CMD_ON:
    		state = LED_STATE_ON;
    		break;
    	case LED_CMD_BLINK:
    		state = LED_STATE_BLINK;
    		break;
    	default:
    		state = LED_CMD_OFF;
    		break;
    }

    can_send_led_state(state);
}

/* RX callback: called from PDL IRQ handler */
void canfd_rx_callback(bool rxFIFOMsg,
                       uint8_t msgBufOrRxFIFONum,
                       cy_stc_canfd_rx_buffer_t* basemsg)
{
    (void) msgBufOrRxFIFONum;

    /* Only process FIFO messages (we configure FIFO in generated config) */
    if (!rxFIFOMsg)
        return;

    /* Only process data frames */
    if (basemsg->r0_f->rtr != CY_CANFD_RTR_DATA_FRAME)
        return;

    /* Check for request ID (only respond when we are addressed) */
    uint32_t rx_id = basemsg->r0_f->id;

    /* If this is a LED command frame (ID = CAN_REQUEST_ID) process it */
    if (rx_id == CAN_REQUEST_ID)
    {
        uint8_t dlc = basemsg->r1_f->dlc;
        if (dlc >= 1)
        {
            uint8_t cmd = ((uint8_t*)basemsg->data_area_f)[0];

            LED_HandleCMD(cmd);
        }

        /* After processing request always send the ACK with current state */
        CAN_SendLedStateNow();
    }
    else if (rx_id == (CAN_REQUEST_ID | 0x80000000U)) /* example for extended */
    {
        /* optional: handle extended-form requests */
    }
}
