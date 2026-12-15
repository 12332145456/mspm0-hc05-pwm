#include "Delay.h"
#include "ti_msp_dl_config.h"

void delay_ms(int ms)
{
    while (ms > 0) {
        delay_cycles(CPUCLK_FREQ / 1000U);
        ms--;
    }
}
