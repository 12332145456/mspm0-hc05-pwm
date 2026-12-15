#include "pid.h"

#include "Motor_A.h"
#include "Motor_B.h"
#include "encoder.h"
#include "ti_msp_dl_config.h"

#define PID_SAMPLE_TIME_SECONDS 0.04f
#define PID_OUTPUT_LIMIT 100.0f
#define PID_INTEGRAL_LIMIT 200.0f
#define PID_TARGET_LIMIT_RPM 100
#define PID_SPEED_FILTER_ALPHA 0.20f
#define PID_OUTPUT_SLEW_PER_UPDATE 8.0f

typedef struct {
    float kp;
    float ki;
    float kd;
    float integral;
    float previousError;
    float filteredSpeedRPM;
    float lastOutput;
} PIDController;

static PIDController gMotor1PID = {0.65f, 0.35f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
static PIDController gMotor2PID = {0.65f, 0.35f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
static volatile int32_t gTargetSpeedRPM;
static volatile int16_t gOutput1;
static volatile int16_t gOutput2;
static volatile bool gSpeedUpdateReady;

static float ClampFloat(float value, float minimum, float maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static int16_t PID_Calculate(
    PIDController *controller, int32_t targetRPM, int32_t measuredRPM16)
{
    float direction = (targetRPM >= 0) ? 1.0f : -1.0f;
    float targetMagnitude = (targetRPM >= 0) ?
        (float)targetRPM : (float)(-targetRPM);
    float measuredRPM = ((float)measuredRPM16 / 16.0f) * direction;
    float error;
    float integralCandidate;
    float unsaturatedOutput;
    float output;

    controller->filteredSpeedRPM += PID_SPEED_FILTER_ALPHA *
        (measuredRPM - controller->filteredSpeedRPM);
    error = targetMagnitude - controller->filteredSpeedRPM;
    integralCandidate = ClampFloat(
        controller->integral + error * PID_SAMPLE_TIME_SECONDS,
        -PID_INTEGRAL_LIMIT, PID_INTEGRAL_LIMIT);
    unsaturatedOutput = controller->kp * error +
        controller->ki * integralCandidate;

    /* A speed loop must coast when it overshoots. Reversing the motor every
     * 40 ms turns normal encoder quantization into visible twitching. */
    if (!((unsaturatedOutput < 0.0f && error < 0.0f) ||
        (unsaturatedOutput > PID_OUTPUT_LIMIT && error > 0.0f))) {
        controller->integral = integralCandidate;
    }

    output = controller->kp * error + controller->ki * controller->integral;
    output = ClampFloat(output, 0.0f, PID_OUTPUT_LIMIT);
    output *= direction;
    controller->previousError = error;

    if (output > controller->lastOutput + PID_OUTPUT_SLEW_PER_UPDATE) {
        output = controller->lastOutput + PID_OUTPUT_SLEW_PER_UPDATE;
    } else if (output < controller->lastOutput - PID_OUTPUT_SLEW_PER_UPDATE) {
        output = controller->lastOutput - PID_OUTPUT_SLEW_PER_UPDATE;
    }
    controller->lastOutput = output;
    return (int16_t)((output >= 0.0f) ? (output + 0.5f) : (output - 0.5f));
}

static void PID_ResetControllers(void)
{
    gMotor1PID.integral = 0.0f;
    gMotor1PID.previousError = 0.0f;
    gMotor1PID.filteredSpeedRPM = 0.0f;
    gMotor1PID.lastOutput = 0.0f;
    gMotor2PID.integral = 0.0f;
    gMotor2PID.previousError = 0.0f;
    gMotor2PID.filteredSpeedRPM = 0.0f;
    gMotor2PID.lastOutput = 0.0f;
    gOutput1 = 0;
    gOutput2 = 0;
}

void PID_Init(void)
{
    gTargetSpeedRPM = 0;
    gSpeedUpdateReady = false;
    PID_ResetControllers();
    DL_TimerG_clearInterruptStatus(
        PID_TIMER_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);
    NVIC_ClearPendingIRQ(PID_TIMER_INST_INT_IRQN);
    NVIC_EnableIRQ(PID_TIMER_INST_INT_IRQN);
    DL_TimerG_startCounter(PID_TIMER_INST);
}

void PID_SetTargetSpeedRPM(int32_t targetRPM)
{
    int32_t previousTarget = gTargetSpeedRPM;

    if (targetRPM > PID_TARGET_LIMIT_RPM) targetRPM = PID_TARGET_LIMIT_RPM;
    if (targetRPM < -PID_TARGET_LIMIT_RPM) targetRPM = -PID_TARGET_LIMIT_RPM;
    gTargetSpeedRPM = targetRPM;

    if ((targetRPM == 0) ||
        ((previousTarget < 0) && (targetRPM >= 0)) ||
        ((previousTarget > 0) && (targetRPM <= 0))) {
        PID_ResetControllers();
    }
}

int32_t PID_GetTargetSpeedRPM(void)
{
    return gTargetSpeedRPM;
}

int16_t PID_GetOutput1(void)
{
    return gOutput1;
}

int16_t PID_GetOutput2(void)
{
    return gOutput2;
}

bool PID_TakeSpeedUpdate(void)
{
    bool ready = gSpeedUpdateReady;
    gSpeedUpdateReady = false;
    return ready;
}

void PID_TIMER_INST_IRQHandler(void)
{
    if (DL_TimerG_getPendingInterrupt(PID_TIMER_INST) == DL_TIMER_IIDX_ZERO) {
        /* Acknowledge first so a long control calculation cannot leave the
         * previous event asserted and immediately retrigger the handler. */
        DL_TimerG_clearInterruptStatus(
            PID_TIMER_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);

        int32_t targetRPM = gTargetSpeedRPM;

        if (targetRPM == 0) {
            PID_ResetControllers();
            Motor_A_Stop();
            Motor_B_Stop();
        } else {
            gOutput1 = PID_Calculate(
                &gMotor1PID, targetRPM, Encoder_GetSpeed1RPM16());
            gOutput2 = PID_Calculate(
                &gMotor2PID, targetRPM, Encoder_GetSpeed2RPM16());
            Motor_A_SetSpeed(gOutput1);
            Motor_B_SetSpeed(gOutput2);
        }
        gSpeedUpdateReady = true;
    }
}
