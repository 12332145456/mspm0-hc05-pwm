#include "hc05_demo.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#include "hc05.h"

#define HC05_DEMO_LINE_SIZE        (64U)
#define HC05_DEMO_SEND_INTERVAL_MS (1000U)

static char hc05DemoLine[HC05_DEMO_LINE_SIZE];
static char hc05DemoDisplayLine[HC05_DEMO_LINE_SIZE];
static uint16_t hc05DemoLineLength;
static bool hc05DemoDisplayLineReady;

#if HC05_DEMO_ROLE == HC05_DEMO_ROLE_MASTER
static uint32_t hc05DemoLastSendTime;
static uint32_t hc05DemoTransmitValue;
static char hc05DemoTransmitLine[16U];
#endif

static void HC05_DemoSaveDisplayLine(const char *line)
{
    uint16_t index = 0U;

    while ((index < (HC05_DEMO_LINE_SIZE - 1U)) &&
           (line[index] != '\0')) {
        hc05DemoDisplayLine[index] = line[index];
        index++;
    }
    hc05DemoDisplayLine[index] = '\0';
    hc05DemoDisplayLineReady = true;
}

void HC05_DemoInit(void)
{
    HC05_Init();
    hc05DemoLineLength = 0U;
    hc05DemoLine[0] = '\0';
    hc05DemoDisplayLine[0] = '\0';
    hc05DemoDisplayLineReady = false;

#if HC05_DEMO_ROLE == HC05_DEMO_ROLE_MASTER
    hc05DemoLastSendTime = 0U;
    hc05DemoTransmitValue = 1U;
#endif
}

void HC05_DemoProcess(uint32_t nowMilliseconds)
{
    int16_t received;

#if HC05_DEMO_ROLE == HC05_DEMO_ROLE_MASTER
    if ((uint32_t)(nowMilliseconds - hc05DemoLastSendTime) >=
        HC05_DEMO_SEND_INTERVAL_MS) {
        hc05DemoLastSendTime = nowMilliseconds;

        if (HC05_IsConnected()) {
            (void) snprintf(hc05DemoTransmitLine,
                sizeof(hc05DemoTransmitLine), "%lu",
                (unsigned long) hc05DemoTransmitValue);
            HC05_SendString(hc05DemoTransmitLine);
            HC05_SendString("\r\n");
            HC05_DemoSaveDisplayLine(hc05DemoTransmitLine);
            hc05DemoTransmitValue++;
        }
    }
#endif

    while ((received = HC05_ReadByte()) >= 0) {
        char character = (char) received;

        if ((character == '\r') || (character == '\n')) {
            if (hc05DemoLineLength != 0U) {
                hc05DemoLine[hc05DemoLineLength] = '\0';
#if HC05_DEMO_ROLE == HC05_DEMO_ROLE_SLAVE
                HC05_DemoSaveDisplayLine(hc05DemoLine);
#endif
                hc05DemoLineLength = 0U;
                hc05DemoLine[0] = '\0';
            }
        } else if ((character == '\b') || (character == 0x7F)) {
            if (hc05DemoLineLength != 0U) {
                hc05DemoLineLength--;
                hc05DemoLine[hc05DemoLineLength] = '\0';
            }
        } else if (hc05DemoLineLength < (HC05_DEMO_LINE_SIZE - 1U)) {
            hc05DemoLine[hc05DemoLineLength] = character;
            hc05DemoLineLength++;
        } else {
            hc05DemoLineLength = 0U;
            hc05DemoLine[0] = '\0';
        }
    }
}

bool HC05_DemoTakeDisplayLine(char *buffer, uint16_t capacity)
{
    uint16_t index = 0U;

    if ((buffer == NULL) || (capacity == 0U) ||
        !hc05DemoDisplayLineReady) {
        return false;
    }

    while ((index < (capacity - 1U)) &&
           (hc05DemoDisplayLine[index] != '\0')) {
        buffer[index] = hc05DemoDisplayLine[index];
        index++;
    }
    buffer[index] = '\0';
    hc05DemoDisplayLineReady = false;

    return true;
}
