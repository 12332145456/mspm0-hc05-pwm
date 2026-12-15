#ifndef MOTOR_B_H
#define MOTOR_B_H

#include <stdint.h>

void Motor_B_Init(void);
void Motor_B_SetSpeed(int16_t speed);
void Motor_B_Stop(void);
void Motor_B_Brake(void);

#endif
