#include "Motor_A.h"
#include "ti_msp_dl_config.h"

static uint32_t Motor_A_GetPwmPeriod(void)
{
    return DL_TimerG_getLoadValue(PWM_A_INST) + 1U;
}

void Motor_A_Init(void)
{
    Motor_A_Stop();
    DL_TimerG_startCounter(PWM_A_INST);
}

void Motor_A_SetSpeed(int16_t speed)
{
    uint32_t period = Motor_A_GetPwmPeriod();
    uint32_t duty;

    if (speed > 100) speed = 100;
    if (speed < -100) speed = -100;

    if (speed > 0) {
        DL_GPIO_setPins(IN_PORT, IN_AIN1_PIN);
        DL_GPIO_clearPins(IN_PORT, IN_AIN2_PIN);
        duty = ((uint32_t)speed * period) / 100U;
    } else if (speed < 0) {
        DL_GPIO_clearPins(IN_PORT, IN_AIN1_PIN);
        DL_GPIO_setPins(IN_PORT, IN_AIN2_PIN);
        duty = ((uint32_t)(-speed) * period) / 100U;
    } else {
        Motor_A_Stop();
        return;
    }

    DL_TimerG_setCaptureCompareValue(
        PWM_A_INST, period - duty, GPIO_PWM_A_C1_IDX);
}

void Motor_A_Stop(void)
{
    DL_GPIO_clearPins(IN_PORT, IN_AIN1_PIN | IN_AIN2_PIN);
    DL_TimerG_setCaptureCompareValue(
        PWM_A_INST, Motor_A_GetPwmPeriod(), GPIO_PWM_A_C1_IDX);
}

void Motor_A_Brake(void)
{
    DL_GPIO_setPins(IN_PORT, IN_AIN1_PIN | IN_AIN2_PIN);
    DL_TimerG_setCaptureCompareValue(
        PWM_A_INST, 0U, GPIO_PWM_A_C1_IDX);
}
