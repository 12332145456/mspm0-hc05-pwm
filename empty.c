/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "ti_msp_dl_config.h"
#include "Motor_A.h"
#include "Motor_B.h"
#include "encoder.h"
#include "pid.h"
#include "oled.h"
#include "key.h"
#include "hc05_demo.h"

#define HC05_OLED_MESSAGE_LENGTH (18U)
#define HC05_RECEIVED_LINE_SIZE  (64U)

static char bluetoothDisplayText[HC05_OLED_MESSAGE_LENGTH + 1U];
static char bluetoothReceivedLine[HC05_RECEIVED_LINE_SIZE];

static void SetBluetoothDisplayText(const char *message)
{
    uint8_t index;

    for (index = 0U; index < HC05_OLED_MESSAGE_LENGTH; index++) {
        char character = message[index];

        if (character == '\0') {
            break;
        }

        /* The current OLED font contains printable ASCII only. */
        bluetoothDisplayText[index] =
            ((character >= ' ') && (character <= '~')) ? character : '?';
    }

    while (index < HC05_OLED_MESSAGE_LENGTH) {
        bluetoothDisplayText[index] = ' ';
        index++;
    }
    bluetoothDisplayText[HC05_OLED_MESSAGE_LENGTH] = '\0';
}

static void DisplayBluetoothMessage(void)
{
    uint8_t index;
    const uint8_t fontSize = 12U;
    const uint8_t charWidth = 6U;

#if HC05_DEMO_ROLE == HC05_DEMO_ROLE_MASTER
    OLED_ShowChar(0U, 48U, 'T', fontSize);
#else
    OLED_ShowChar(0U, 48U, 'R', fontSize);
#endif
    OLED_ShowChar(charWidth, 48U, 'X', fontSize);
    OLED_ShowChar(2U * charWidth, 48U, ':', fontSize);

    for (index = 0U; index < HC05_OLED_MESSAGE_LENGTH; index++) {
        OLED_ShowChar((uint8_t)((3U + index) * charWidth), 48U,
            (uint8_t) bluetoothDisplayText[index], fontSize);
    }
}

static void DisplaySignedValue(
    uint8_t x, uint8_t y, uint8_t label1, uint8_t label2,
    int32_t value, uint8_t digits)
{
    const uint8_t fontSize = 12U;
    const uint8_t charWidth = 6U;
    uint32_t magnitude = (value < 0) ?
        (uint32_t)(-(int64_t)value) : (uint32_t)value;

    OLED_ShowChar(x, y, label1, fontSize);
    x += charWidth;
    if (label2 != 0U) {
        OLED_ShowChar(x, y, label2, fontSize);
        x += charWidth;
    }
    OLED_ShowChar(x, y, ':', fontSize);
    x += charWidth;
    OLED_ShowChar(x, y, (value < 0) ? '-' : '+', fontSize);
    x += charWidth;
    OLED_ShowNum(x, y, magnitude, digits, fontSize);
}

static void DisplayEncoderSpeed(void)
{
    /* OLED_ShowChar supports 12/16/24-pixel fonts; use the 12-pixel font
     * so all actual/target/output values fit on the 128x64 display. */
    DisplaySignedValue(0U, 0U, 'A', 0U, Encoder_GetSpeed1RPM(), 6U);
    DisplaySignedValue(64U, 0U, 'B', 0U, Encoder_GetSpeed2RPM(), 6U);
    DisplaySignedValue(0U, 16U, 'T', 0U, PID_GetTargetSpeedRPM(), 4U);
    DisplaySignedValue(64U, 16U, 'O', '1', PID_GetOutput1(), 3U);
    DisplaySignedValue(0U, 32U, 'O', '2', PID_GetOutput2(), 3U);
    DisplayBluetoothMessage();
    OLED_Refresh();
}

int main(void)
{
    uint8_t displayUpdateDivider = 0U;

    SYSCFG_DL_init();

    Motor_A_Init();
    Motor_B_Init();
    Encoder_Init();
    PID_Init();
    Key_Init();
    OLED_Init();
    HC05_DemoInit();

#if HC05_DEMO_ROLE == HC05_DEMO_ROLE_MASTER
    SetBluetoothDisplayText("master");
#else
    SetBluetoothDisplayText("waiting");
#endif
    DisplayEncoderSpeed();

    while (1) {
        HC05_DemoProcess(Encoder_GetMilliseconds());

        if (HC05_DemoTakeDisplayLine(
                bluetoothReceivedLine, sizeof(bluetoothReceivedLine))) {
            SetBluetoothDisplayText(bluetoothReceivedLine);
            DisplayEncoderSpeed();
            displayUpdateDivider = 0U;
        }

        switch (Key_Scan()) {
            case KEY_1_PRESSED:
                PID_SetTargetSpeedRPM(PID_GetTargetSpeedRPM() + 10);
                break;

            case KEY_2_PRESSED:
                PID_SetTargetSpeedRPM(PID_GetTargetSpeedRPM() - 10);
                break;

            case KEY_4_PRESSED:
                PID_SetTargetSpeedRPM(0);
                break;

            case KEY_NONE:
            default:
                break;
        }

        if (Encoder_TakeSpeedUpdate()) {
            displayUpdateDivider++;
            if (displayUpdateDivider >= 5U) {
                displayUpdateDivider = 0U;
                DisplayEncoderSpeed();
            }
        }
    }

}
