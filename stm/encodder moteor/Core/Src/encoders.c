/*
 * encoders.c
 *
 *  Created on: 6 Aug 2026
 *      Author: tate
 */

#include <stdio.h>
#include "encoders.h"
#include <math.h>
#define DIST_PER_COUNT_MM 0.3196f// add.0 for cm and .00 for m

int16_t L_delta =0;
static int16_t L_old_count = 0;
static int32_t L_total_count = 0;
static float L_distance = 0.0f;
//timing initlise
static uint32_t prev_time = 0;
uint32_t dt = 0;

int16_t R_delta = 0;
static int16_t R_old_count = 0;
static int32_t R_total_count = 0;
static float R_distance = 0.0f;

float x = 0.0f;

float y = 0.0f;

void read_encoders(){


	int16_t L_count = (int16_t)__HAL_TIM_GET_COUNTER(&htim1);
	int16_t R_count = (int16_t)__HAL_TIM_GET_COUNTER(&htim2);

	L_delta = (int16_t)(L_count - L_old_count);// was inverted
	L_old_count = L_count;
	L_total_count += L_delta;
	L_distance = L_total_count * DIST_PER_COUNT_MM;

	R_delta = (int16_t)(R_count - R_old_count);
	R_old_count = R_count;
	R_total_count += R_delta;
	R_distance = R_total_count * DIST_PER_COUNT_MM;
	//timing
	uint32_t now = HAL_GetTick();//get current time
	dt = now - prev_time;//time block
	prev_time = now;//perv starting time

    //char buf[16];
   // int len = sprintf(buf, "%ld\r\n", total_count);
    //HAL_UART_Transmit(&huart2, (uint8_t*)buf, len, HAL_MAX_DELAY);


}

float get_L_distance(void) { return L_distance; }
float get_R_distance(void) { return R_distance; }



float  O_change, theta_d, delta_x, delta_y, x_updated, y_updated;

float theta = 0.0f;
float D_avg = 0.0f;

float diffrence_L = 0.0f; // start at 0
float prev_L = 0.0f; // starting at 0
float diffrence_R = 0.0f; // start at 0
float prev_R = 0.0f; // starting at 0

float L_speed_ticks_per_sec = 0.0f;
float R_speed_ticks_per_sec = 0.0f;

void process_encoders(){

		diffrence_L = L_distance - prev_L; //diffrence = accumlated - what the last accumlated reading was
		diffrence_R = R_distance - prev_R;

		D_avg =( diffrence_L + diffrence_R) / 2; // change to current
		O_change =( diffrence_L - diffrence_R) / 165; //165 is teh lengeth between wheels

		theta_d = theta + O_change /  2;
		delta_x = D_avg * cosf(theta_d);
		delta_y = D_avg  * sinf(theta_d);


		theta += O_change;

		x_updated = x + delta_x;
		y_updated = y + delta_y;

		x = x_updated;
		y = y_updated;

		prev_L = L_distance;
		prev_R = R_distance;

		if (dt > 0) {
		    L_speed_ticks_per_sec = ((float)L_delta * 1000.0f) / (float)dt;
		    R_speed_ticks_per_sec = ((float)R_delta * 1000.0f) / (float)dt;
		}


// consaoly accumlateding needs to fix so changed to orignal ignirng ai
// find the diffrenec in l and r
		// consider sqr ing them so no negative???
}
float get_x (void) { return x; }
float get_y (void) { return y; }
float get_theta (void) { return theta; }

float Ftarget = 0.0f;
float Btarget= 0.0f;
float Rtarget= 0.0f;
float Ltarget= 0.0f;

//float total_distance = D_avg;
//starting_distance = distance;
//starting_angle = theta;






	// think of accumlating distance so adding back and forward to get final target
	//also have sep my setl opetation too


//set up state macu0jent0 track when moving and still to capture dsitance startng poins etc



// adding velocity check then can
//could deriavtive againes velocity to target?

/*
void track_forward(float forward){
	//check state stop
	if (state == stoped){
		F_target = total_distance + forward;
		if (forward > 0){
			state = forward;
			}
		}else{
			state == stop;
		}
	if (state == forward){

		if (total_distance < F_target){
			//run forward code
			go_forward();
		}
		else{
			//stop and move to next command
			state = stop;
		}

		}
}


void track_right(float right){

	if (right >0){
		R_target = starting_angle + right;
		if (theta < R_target){
			// run turning code
		}else{
			//stop
		}
	}
}*/
