/*
 * MPU6050.h
 *
 *  Created on: 13 Aug 2026
 *      Author: tate
 */

#ifndef SRC_MPU6050_H_
#define SRC_MPU6050_H_
#include "main.h"

#include <stdint.h>

uint8_t MPU6050_init(void);

uint8_t MPU6050_data(float *accel_x, float *accel_y, float *accel_z, float *gyro_x, float *gyro_y, float *gyro_z);

void heading_calibrate(void);
void heading_update(void);
extern float heading_deg;



#endif /* SRC_MPU6050_H_ */
