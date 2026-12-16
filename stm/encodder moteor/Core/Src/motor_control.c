/*
 * motor_control.c
 *
 *  Created on: 29 Jul 2026
 *      Author: tate
 *
 *      m1in1 = 15
 *      m1in2 = 14
 *      m2in1 = 13
 *      m2in2 = 12
 *
 *      #define MAX_COMPARE 999
 */
#include "motor_control.h"
#include <stdlib.h>

#define MAX_COMPARE 255//ARR counter value
// mogth need to tie movmemnt insted from pwm to encoder vlaues



void command(int8_t direction){






}




void leftMotor(int leftPWM){
	uint32_t duty;
	//check - or + to determin direaction
	if (leftPWM > 0) {
	    // Forward (or reversed depending on motor leads)
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);
	    duty = (uint32_t)(leftPWM * 2);
	  } else if (leftPWM < 0) {
	    // Opposite direction
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
	    duty = (uint32_t)((-leftPWM) * 2); // Safe even for INT_MIN if needed
	  } else {
	    // Stop (coast: both LOW, 0 duty)
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
	    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
	    duty = 0;
	  }

	  if (duty > MAX_COMPARE) {
	    duty = MAX_COMPARE;
	  }

	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, abs(leftPWM)*2);	// makes it poative int


}


void rightMotor(int rightPWM){
	//check - or + to determin direaction

	if (rightPWM > 0){
		// left motor revircsed----------------
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
	//-----------------------------------
	}else{

		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET);
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);

		}

	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, abs(rightPWM)*2);

}


// cald add stop maby for garentles motors lock up



















