#ifndef LED_H
#define LED_H

/* LED commands received from CAN */
typedef enum
{
    LED_CMD_OFF   = 0,
    LED_CMD_ON    = 1,
    LED_CMD_BLINK = 2
} led_command_t;

/* Blink timing */
#define BLINK_PERIOD_MS   500U

/* Status flag for timer interrupt */
static volatile bool timer_interrupt_flag;


/* Public API */
void timer_init(void);
void LED_ProcessBlink(void);
void LED_HandleCMD(uint8_t cmd);



#endif
