#include "hc05.h"

#include <stddef.h>

#include "ti_msp_dl_config.h"

static volatile uint8_t hc05RxBuffer[HC05_RX_BUFFER_SIZE];
static volatile uint16_t hc05RxWriteIndex;
static volatile uint16_t hc05RxReadIndex;
static volatile uint32_t hc05RxOverflowCount;

static uint16_t HC05_NextRxIndex(uint16_t index)
{
    index++;
    if (index >= HC05_RX_BUFFER_SIZE) {
        index = 0U;
    }
    return index;
}

void HC05_Init(void)
{
    hc05RxWriteIndex = 0U;
    hc05RxReadIndex = 0U;
    hc05RxOverflowCount = 0U;

    NVIC_ClearPendingIRQ(UART_1_INST_INT_IRQN);
    NVIC_EnableIRQ(UART_1_INST_INT_IRQN);
}

void HC05_SendByte(uint8_t data)
{
    DL_UART_transmitDataBlocking(UART_1_INST, data);
}

void HC05_SendData(const uint8_t *data, uint16_t length)
{
    uint16_t index;

    if (data == NULL) {
        return;
    }

    for (index = 0U; index < length; index++) {
        HC05_SendByte(data[index]);
    }
}

void HC05_SendString(const char *string)
{
    if (string == NULL) {
        return;
    }

    while (*string != '\0') {
        HC05_SendByte((uint8_t) *string);
        string++;
    }
}

int16_t HC05_ReadByte(void)
{
    uint8_t data;
    uint16_t readIndex = hc05RxReadIndex;

    if (readIndex == hc05RxWriteIndex) {
        return -1;
    }

    data = hc05RxBuffer[readIndex];
    hc05RxReadIndex = HC05_NextRxIndex(readIndex);
    return (int16_t) data;
}

uint16_t HC05_Read(uint8_t *buffer, uint16_t capacity)
{
    int16_t data;
    uint16_t length = 0U;

    if (buffer == NULL) {
        return 0U;
    }

    while (length < capacity) {
        data = HC05_ReadByte();
        if (data < 0) {
            break;
        }
        buffer[length] = (uint8_t) data;
        length++;
    }

    return length;
}

void HC05_ClearRxBuffer(void)
{
    hc05RxReadIndex = hc05RxWriteIndex;
}

uint32_t HC05_GetRxOverflowCount(void)
{
    return hc05RxOverflowCount;
}

bool HC05_IsConnected(void)
{
    return ((DL_GPIO_readPins(HC05_PORT, HC05_STATE_PIN) & HC05_STATE_PIN) != 0U);
}

void UART_1_INST_IRQHandler(void)
{
    uint16_t nextWriteIndex;
    uint8_t data;

    switch (DL_UART_getPendingInterrupt(UART_1_INST)) {
        case DL_UART_IIDX_RX:
            data = DL_UART_receiveData(UART_1_INST);
            nextWriteIndex = HC05_NextRxIndex(hc05RxWriteIndex);

            if (nextWriteIndex == hc05RxReadIndex) {
                hc05RxOverflowCount++;
            } else {
                hc05RxBuffer[hc05RxWriteIndex] = data;
                hc05RxWriteIndex = nextWriteIndex;
            }
            break;

        default:
            break;
    }
}
