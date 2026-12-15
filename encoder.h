#ifndef ENCODER_H
#define ENCODER_H

#include <stdbool.h>
#include <stdint.h>

void Encoder_Init(void);
bool Encoder_UpdateSpeed(void);
bool Encoder_TakeSpeedUpdate(void);
int32_t Encoder_GetCount1(void);
int32_t Encoder_GetCount2(void);
int32_t Encoder_GetSpeed1RPM(void);
int32_t Encoder_GetSpeed2RPM(void);
int32_t Encoder_GetSpeed1RPM16(void);
int32_t Encoder_GetSpeed2RPM16(void);
uint32_t Encoder_GetMilliseconds(void);
void Encoder_ResetCount1(void);
void Encoder_ResetCount2(void);
void Encoder_ResetAll(void);

#endif
