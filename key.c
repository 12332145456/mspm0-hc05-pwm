#include "key.h"
#include "Delay.h"
#include "ti_msp_dl_config.h"

#include <stdbool.h>
#include <stdint.h>

#define KEY_COUNT 3U
#define KEY_DEBOUNCE_MS 20

static bool Key_ReadPressed(uint8_t keyIndex)
{
    switch (keyIndex) {
        case 0:
            return (DL_GPIO_readPins(KEY_PORT, KEY_KEY1_PIN) == 0U);
        case 1:
            return (DL_GPIO_readPins(KEY_PORT, KEY_KEY2_PIN) == 0U);
        case 2:
            return (DL_GPIO_readPins(KEY_PORT, KEY_KEY4_PIN) == 0U);
        default:
            return false;
    }
}

void Key_Init(void)
{
    const uint32_t keyPins = KEY_KEY1_PIN | KEY_KEY2_PIN | KEY_KEY4_PIN;

    /* The current SysConfig names these pins KEY but leaves them as
     * digital outputs. Reconfigure the same current pins as active-low
     * inputs so the three configured keys can still be scanned. */
    DL_GPIO_setPins(KEY_PORT, keyPins);
    DL_GPIO_disableOutput(KEY_PORT, keyPins);
    DL_GPIO_initDigitalInputFeatures(
        KEY_KEY1_IOMUX, DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_PULL_UP, DL_GPIO_HYSTERESIS_DISABLE,
        DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_initDigitalInputFeatures(
        KEY_KEY2_IOMUX, DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_PULL_UP, DL_GPIO_HYSTERESIS_DISABLE,
        DL_GPIO_WAKEUP_DISABLE);
    DL_GPIO_initDigitalInputFeatures(
        KEY_KEY4_IOMUX, DL_GPIO_INVERSION_DISABLE,
        DL_GPIO_RESISTOR_PULL_UP, DL_GPIO_HYSTERESIS_DISABLE,
        DL_GPIO_WAKEUP_DISABLE);
}

KeyEvent Key_Scan(void)
{
    uint8_t index;

    for (index = 0U; index < KEY_COUNT; index++) {
        if (Key_ReadPressed(index)) {
            delay_ms(KEY_DEBOUNCE_MS);
            if (!Key_ReadPressed(index)) continue;

            while (Key_ReadPressed(index)) {
                delay_ms(1);
            }
            delay_ms(KEY_DEBOUNCE_MS);
            switch (index) {
                case 0U: return KEY_1_PRESSED;
                case 1U: return KEY_2_PRESSED;
                case 2U: return KEY_4_PRESSED;
                default: break;
            }
        }
    }

    return KEY_NONE;
}
