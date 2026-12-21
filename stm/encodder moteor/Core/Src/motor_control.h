#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

bool testing(bool trigger, int leftPWM, int rightPWM, uint32_t time);
void leftMotor(int leftPWM);
void rightMotor(int rightPWM);



#endif /* MOTOR_CONTROL_H */
