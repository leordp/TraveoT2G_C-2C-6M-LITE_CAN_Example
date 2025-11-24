#ifndef CAN_H
#define CAN_H

/* LED state values sent in ACK */
#define LED_STATE_OFF     0x00
#define LED_STATE_ON      0x01
#define LED_STATE_BLINK   0x02

/* CAN request/response IDs (adjust if you want) */
#define CAN_REQUEST_ID    0x100U
#define CAN_RESPONSE_ID   0x101U

/* Public API */
void CAN_Init(void);
void CAN_SendLedStateNow(void);

/* Export context if needed */
extern cy_stc_canfd_context_t canfd_context;

#endif /* CAN_H */
