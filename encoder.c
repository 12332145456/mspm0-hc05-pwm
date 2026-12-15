#include "encoder.h"
#include "ti_msp_dl_config.h"

#define ENCODER_COUNTS_PER_REVOLUTION 480U
#define ENCODER_STATUS_UPDATE_MS 20U
#define ENCODER_SPEED_TIMEOUT_MS 300U
#define ENCODER_MAX_EDGE_INTERVAL_MS 1000U
#define ENCODER_SPEED_FILTER_DIVISOR 4

static volatile int32_t gEncoder1Count;
static volatile int32_t gEncoder2Count;
static volatile uint32_t gEncoderMilliseconds;
static volatile int32_t gEncoder1SpeedRPM;
static volatile int32_t gEncoder2SpeedRPM;
static volatile int32_t gEncoder1SpeedRPM16;
static volatile int32_t gEncoder2SpeedRPM16;
static volatile uint32_t gEncoder1LastEdgeTime;
static volatile uint32_t gEncoder2LastEdgeTime;
static volatile bool gEncoder1HasEdge;
static volatile bool gEncoder2HasEdge;
static volatile bool gEncoderSpeedUpdateReady;
static uint32_t gLastStatusUpdateTime;

static int32_t RPM16_ToRPM(int32_t speedRPM16)
{
    return (speedRPM16 >= 0) ?
        (speedRPM16 + 8) / 16 : (speedRPM16 - 8) / 16;
}

static void Encoder_UpdateSpeedFromEdge(
    volatile int32_t *speedRPM16, volatile uint32_t *lastEdgeTime,
    volatile bool *hasEdge, uint32_t now, int32_t direction)
{
    uint32_t edgeInterval;

    if (!(*hasEdge)) {
        *hasEdge = true;
        *lastEdgeTime = now;
        return;
    }

    /* Unsigned subtraction is intentional: it remains correct when the
     * 32-bit millisecond timestamp wraps from 0xffffffff to zero. */
    edgeInterval = now - *lastEdgeTime;
    *lastEdgeTime = now;

    if ((edgeInterval == 0U) ||
        (edgeInterval > ENCODER_MAX_EDGE_INTERVAL_MS)) {
        return;
    }

    {
        /* 960000 and the denominator both fit in 32 bits. Avoiding 64-bit
         * division keeps the GPIO edge ISR short at higher speed. */
        uint32_t denominator = ENCODER_COUNTS_PER_REVOLUTION * edgeInterval;
        int32_t instantSpeedRPM16 = (int32_t)(960000U / denominator);
        instantSpeedRPM16 *= direction;
        *speedRPM16 += (instantSpeedRPM16 - *speedRPM16) /
            ENCODER_SPEED_FILTER_DIVISOR;
    }
}

void Encoder_Init(void)
{
    Encoder_ResetAll();
    gEncoderMilliseconds = 0U;
    gEncoder1SpeedRPM = 0;
    gEncoder2SpeedRPM = 0;
    gEncoder1SpeedRPM16 = 0;
    gEncoder2SpeedRPM16 = 0;
    gEncoder1LastEdgeTime = 0U;
    gEncoder2LastEdgeTime = 0U;
    gEncoder1HasEdge = false;
    gEncoder2HasEdge = false;
    gEncoderSpeedUpdateReady = false;
    gLastStatusUpdateTime = 0U;
    DL_GPIO_clearInterruptStatus(
        ENCODER_PORT, ENCODER_A1_PIN | ENCODER_A2_PIN);
    NVIC_ClearPendingIRQ(ENCODER_INT_IRQN);
    NVIC_EnableIRQ(ENCODER_INT_IRQN);
    SysTick_Config(CPUCLK_FREQ / 1000U);
}

bool Encoder_UpdateSpeed(void)
{
    uint32_t now = gEncoderMilliseconds;

    /* This function no longer derives speed from position deltas. It only
     * handles the no-edge timeout and publishes a periodic display update. */
    if (gEncoder1HasEdge &&
        ((uint32_t)(now - gEncoder1LastEdgeTime) > ENCODER_SPEED_TIMEOUT_MS)) {
        gEncoder1SpeedRPM16 = 0;
        gEncoder1SpeedRPM = 0;
    }
    if (gEncoder2HasEdge &&
        ((uint32_t)(now - gEncoder2LastEdgeTime) > ENCODER_SPEED_TIMEOUT_MS)) {
        gEncoder2SpeedRPM16 = 0;
        gEncoder2SpeedRPM = 0;
    }

    if ((uint32_t)(now - gLastStatusUpdateTime) < ENCODER_STATUS_UPDATE_MS) {
        return false;
    }

    gLastStatusUpdateTime = now;
    gEncoderSpeedUpdateReady = true;
    return true;
}

bool Encoder_TakeSpeedUpdate(void)
{
    bool ready = gEncoderSpeedUpdateReady;
    gEncoderSpeedUpdateReady = false;
    return ready;
}

int32_t Encoder_GetCount1(void)
{
    return gEncoder1Count;
}

int32_t Encoder_GetCount2(void)
{
    return gEncoder2Count;
}

int32_t Encoder_GetSpeed1RPM(void)
{
    return gEncoder1SpeedRPM;
}

int32_t Encoder_GetSpeed2RPM(void)
{
    return gEncoder2SpeedRPM;
}

int32_t Encoder_GetSpeed1RPM16(void)
{
    return gEncoder1SpeedRPM16;
}

int32_t Encoder_GetSpeed2RPM16(void)
{
    return gEncoder2SpeedRPM16;
}

uint32_t Encoder_GetMilliseconds(void)
{
    return gEncoderMilliseconds;
}

void Encoder_ResetCount1(void)
{
    gEncoder1Count = 0;
}

void Encoder_ResetCount2(void)
{
    gEncoder2Count = 0;
}

void Encoder_ResetAll(void)
{
    gEncoder1Count = 0;
    gEncoder2Count = 0;
}

void GROUP1_IRQHandler(void)
{
    uint32_t interrupt = DL_GPIO_getPendingInterrupt(ENCODER_PORT);
    uint32_t now = gEncoderMilliseconds;

    switch (interrupt) {
        case ENCODER_A1_IIDX:
            if ((DL_GPIO_readPins(ENCODER_PORT, ENCODER_A1_PIN) != 0U) ==
                (DL_GPIO_readPins(ENCODER_PORT, ENCODER_B1_PIN) != 0U)) {
                gEncoder1Count++;
                Encoder_UpdateSpeedFromEdge(
                    &gEncoder1SpeedRPM16, &gEncoder1LastEdgeTime,
                    &gEncoder1HasEdge, now, 1);
            } else {
                gEncoder1Count--;
                Encoder_UpdateSpeedFromEdge(
                    &gEncoder1SpeedRPM16, &gEncoder1LastEdgeTime,
                    &gEncoder1HasEdge, now, -1);
            }
            gEncoder1SpeedRPM = RPM16_ToRPM(gEncoder1SpeedRPM16);
            DL_GPIO_clearInterruptStatus(ENCODER_PORT, ENCODER_A1_PIN);
            break;

        case ENCODER_A2_IIDX:
            if ((DL_GPIO_readPins(ENCODER_PORT, ENCODER_A2_PIN) != 0U) ==
                (DL_GPIO_readPins(ENCODER_PORT, ENCODER_B2_PIN) != 0U)) {
                gEncoder2Count--;
                Encoder_UpdateSpeedFromEdge(
                    &gEncoder2SpeedRPM16, &gEncoder2LastEdgeTime,
                    &gEncoder2HasEdge, now, -1);
            } else {
                gEncoder2Count++;
                Encoder_UpdateSpeedFromEdge(
                    &gEncoder2SpeedRPM16, &gEncoder2LastEdgeTime,
                    &gEncoder2HasEdge, now, 1);
            }
            gEncoder2SpeedRPM = RPM16_ToRPM(gEncoder2SpeedRPM16);
            DL_GPIO_clearInterruptStatus(ENCODER_PORT, ENCODER_A2_PIN);
            break;

        default:
            DL_GPIO_clearInterruptStatus(
                ENCODER_PORT, ENCODER_A1_PIN | ENCODER_A2_PIN);
            break;
    }
}

void SysTick_Handler(void)
{
    gEncoderMilliseconds++;
    Encoder_UpdateSpeed();
}
