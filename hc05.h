#ifndef HC05_H
#define HC05_H

#include <stdbool.h>
#include <stdint.h>

/*
 * HC-05 transparent-mode UART driver.
 *
 * SysConfig owns the UART and GPIO configuration:
 *   UART1 TX: PA8  -> HC-05 RXD
 *   UART1 RX: PA9  <- HC-05 TXD
 *   GPIO input: PA13 <- HC-05 STATE
 *   Baud rate: 9600, 8 data bits, no parity, 1 stop bit
 */

#define HC05_RX_BUFFER_SIZE (128U)

void HC05_Init(void);

void HC05_SendByte(uint8_t data);
void HC05_SendData(const uint8_t *data, uint16_t length);
void HC05_SendString(const char *string);

/* Returns -1 when no received byte is available. */
int16_t HC05_ReadByte(void);
uint16_t HC05_Read(uint8_t *buffer, uint16_t capacity);
void HC05_ClearRxBuffer(void);
uint32_t HC05_GetRxOverflowCount(void);

/* HC-05 STATE is low when disconnected and high when connected. */
bool HC05_IsConnected(void);

#endif
