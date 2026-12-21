/*
 * encoders.h
 *
 *  Created on: 6 Aug 2026
 *      Author: tate
 */

#ifndef SRC_ENCODERS_H_
#define SRC_ENCODERS_H_
#include "main.h"

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern UART_HandleTypeDef huart2;
void read_encoders();
void process_encoders();
// geter
float get_L_distance(void);
float get_R_distance(void);

float get_x(void);
float get_y(void);
float get_theta(void);

extern float L_speed_ticks_per_sec;
extern float R_speed_ticks_per_sec;
#endif /* SRC_ENCODERS_H_ */
