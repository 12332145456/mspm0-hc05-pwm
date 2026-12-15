#ifndef MOTOR_A_H
#define MOTOR_A_H

#include <stdint.h>

void Motor_A_Init(void);
void Motor_A_SetSpeed(int16_t speed);
void Motor_A_Stop(void);
void Motor_A_Brake(void);

#endif
