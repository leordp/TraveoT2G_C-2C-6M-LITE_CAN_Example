#include <stdint.h>
#include <stdbool.h>
#include "cy_pdl.h"
#include "cycfg.h"
#include "cybsp.h"
#include "cy_retarget_io.h"

#include "LED.h"


const cy_stc_sysint_t IRQ_CFG =
{
    .intrSrc = ((NvicMux3_IRQn << CY_SYSINT_INTRSRC_MUXIRQ_SHIFT) | TCPWM_TIMER_IRQ),
    .intrPriority = 7UL
};

led_command_t led_mode = LED_CMD_OFF;

/* Forward declaration of timer callback*/
void isr_timer(void);


void timer_init(void)
{
	cy_rslt_t result;

	/* Initialize the timer object. Does not use input pin ('pin' is NC) and
	 * does not use a pre-configured clock source ('clk' is NULL). */
	result = Cy_TCPWM_Counter_Init(TCPWM_TIMER_HW, TCPWM_TIMER_NUM, &TCPWM_TIMER_config);

	if(result != CY_TCPWM_SUCCESS)
	{
		CY_ASSERT(0);
	}

	/* Interrupt settings */
	Cy_SysInt_Init(&IRQ_CFG, &isr_timer);
	NVIC_ClearPendingIRQ(NvicMux3_IRQn);
	NVIC_EnableIRQ((IRQn_Type) NvicMux3_IRQn);

	Cy_TCPWM_Counter_Enable(TCPWM_TIMER_HW, TCPWM_TIMER_NUM);

	/* Start the timer with the configured settings */
	Cy_TCPWM_TriggerStart_Single(TCPWM_TIMER_HW, TCPWM_TIMER_NUM);
}

/* BLINK processing: called from main loop */
void LED_ProcessBlink(void)
{
    if (led_mode != LED_CMD_BLINK)
        return;

    if (timer_interrupt_flag)
    {
        Cy_GPIO_Inv(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN);
        timer_interrupt_flag = false;
    }
}


void LED_HandleCMD(uint8_t cmd)
{
	switch (cmd)
	{
		case LED_CMD_OFF:
			Cy_GPIO_Write(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN, 0u);
			led_mode = LED_CMD_OFF;
			break;

		case LED_CMD_ON:
			Cy_GPIO_Write(CYBSP_USER_LED_PORT, CYBSP_USER_LED_PIN, 1u);
			led_mode = LED_CMD_ON;
			break;

		case LED_CMD_BLINK:
			led_mode = LED_CMD_BLINK;
			break;

		default:
			/* ignore unknown */
			break;
	}
}

void isr_timer(void)
{
    /* Get interrupt source */
    uint32_t intrMask = Cy_TCPWM_GetInterruptStatusMasked(TCPWM_TIMER_HW, TCPWM_TIMER_NUM);

    /* Clear interrupt source */
    Cy_TCPWM_ClearInterrupt(TCPWM_TIMER_HW, TCPWM_TIMER_NUM, intrMask);

    /* Set interrupt flag */
    timer_interrupt_flag = true;
}


