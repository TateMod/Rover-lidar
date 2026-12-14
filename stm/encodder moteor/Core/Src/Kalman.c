/*
 * Kalman.c
 *
 *  Created on: 16 Aug 2026
 *      Author: tate
 */
//dx rovers movment

//estimate = prev_estimate + dx; //where dx is x over dt

//prediction_unc = prev_unc + Q;//(q=process noise)



//diffrence = measurement - estimate;

//Kalman_gain = prediction_unc /( prediction_unc +  R);//(r=measureed noise)

//best_estimate = estimate + Kalman_gain * diffrence;

//prev_unc = (1-Kalman_gain) * prediction_unc;
//prev_estimate = best_estimate;
