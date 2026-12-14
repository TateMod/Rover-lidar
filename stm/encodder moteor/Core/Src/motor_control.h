/*
 * motor_control.h
 *
 *  Created on: 29 Jul 2026
 *      Author: tate
 */

#ifndef SRC_MOTOR_CONTROL_H_
#define SRC_MOTOR_CONTROL_H_
#include "main.h"   // pulls in HAL driver + GPIOB/htim3 types via stm32f4xx_hal.h
extern TIM_HandleTypeDef htim3;

void leftMotor(int leftPWM);
void rightMotor(int rightPWM);






#endif /* SRC_MOTOR_CONTROL_H_ */
