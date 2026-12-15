#ifndef HC05_DEMO_H
#define HC05_DEMO_H

#include <stdbool.h>
#include <stdint.h>

#include "hc05_demo_config.h"

void HC05_DemoInit(void);
void HC05_DemoProcess(uint32_t nowMilliseconds);
bool HC05_DemoTakeDisplayLine(char *buffer, uint16_t capacity);

#endif
