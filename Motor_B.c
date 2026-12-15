#include "Motor_B.h"
#include "ti_msp_dl_config.h"

static uint32_t Motor_B_GetPwmPeriod(void)
{
    return DL_TimerG_getLoadValue(PWM_B_INST) + 1U;
}

void Motor_B_Init(void)
{
    Motor_B_Stop();
    DL_TimerG_startCounter(PWM_B_INST);
}

void Motor_B_SetSpeed(int16_t speed)
{
    uint32_t period = Motor_B_GetPwmPeriod();
    uint32_t duty;

    if (speed > 100) speed = 100;
    if (speed < -100) speed = -100;

    if (speed > 0) {
        DL_GPIO_setPins(IN_PORT, IN_BIN1_PIN);
        DL_GPIO_clearPins(IN_PORT, IN_BIN2_PIN);
        duty = ((uint32_t)speed * period) / 100U;
    } else if (speed < 0) {
        DL_GPIO_clearPins(IN_PORT, IN_BIN1_PIN);
        DL_GPIO_setPins(IN_PORT, IN_BIN2_PIN);
        duty = ((uint32_t)(-speed) * period) / 100U;
    } else {
        Motor_B_Stop();
        return;
    }

    DL_TimerG_setCaptureCompareValue(
        PWM_B_INST, period - duty, GPIO_PWM_B_C0_IDX);
}

void Motor_B_Stop(void)
{
    DL_GPIO_clearPins(IN_PORT, IN_BIN1_PIN | IN_BIN2_PIN);
    DL_TimerG_setCaptureCompareValue(
        PWM_B_INST, Motor_B_GetPwmPeriod(), GPIO_PWM_B_C0_IDX);
}

void Motor_B_Brake(void)
{
    DL_GPIO_setPins(IN_PORT, IN_BIN1_PIN | IN_BIN2_PIN);
    DL_TimerG_setCaptureCompareValue(
        PWM_B_INST, 0U, GPIO_PWM_B_C0_IDX);
}
