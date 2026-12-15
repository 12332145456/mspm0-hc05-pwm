#ifndef PID_H
#define PID_H

#include <stdbool.h>
#include <stdint.h>

void PID_Init(void);
void PID_SetTargetSpeedRPM(int32_t targetRPM);
int32_t PID_GetTargetSpeedRPM(void);
int16_t PID_GetOutput1(void);
int16_t PID_GetOutput2(void);
bool PID_TakeSpeedUpdate(void);

#endif
