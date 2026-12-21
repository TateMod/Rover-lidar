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

#include "main.h"
#include "motor_control.h"
#include <stdbool.h>
#include <stdlib.h>
#include "PID.h"

extern TIM_HandleTypeDef htim3;

#define MAX_COMPARE 255U

//ARR counter value
// mogth need to tie movmemnt insted from pwm to encoder vlaues




static void set_status_led(bool on)
{
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, on ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

extern PID_t left_speed_pid;
extern PID_t right_speed_pid;

bool testing(bool trigger, int leftPWM, int rightPWM, uint32_t time)
{
  static bool active = false;
  static bool prev_trigger = false;
  static uint32_t start_ms = 0;
  uint32_t now_ms = HAL_GetTick();

  bool rising_edge = (trigger && !prev_trigger);
  prev_trigger = trigger;

  if (rising_edge && !active)
  {
    active = true;
    start_ms = now_ms;
  }

  if (active && ((now_ms - start_ms) < time))
  {
    set_status_led(true);
    leftMotor(leftPWM);
    rightMotor(rightPWM);
  }
  else
  {
    active = false;
    set_status_led(false);
    leftMotor(0);
    rightMotor(0);

    pid_reset(&left_speed_pid);
    pid_reset(&right_speed_pid);
  }
  return active;
}

void leftMotor(int leftPWM)
{
  uint32_t duty;

  if (leftPWM > 0)
  {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);
    duty = (uint32_t)(leftPWM * 2);
  }
  else if (leftPWM < 0)
  {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
    duty = (uint32_t)((-leftPWM) * 2);
  }
  else
  {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
    duty = 0U;
  }

  if (duty > MAX_COMPARE)
  {
    duty = MAX_COMPARE;
  }

  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, duty);
}

void rightMotor(int rightPWM)
{
  uint32_t duty;

  if (rightPWM > 0)
  {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
    duty = (uint32_t)(rightPWM * 2);
  }
  else if (rightPWM < 0)
  {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
    duty = (uint32_t)((-rightPWM) * 2);
  }
  else
  {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
    duty = 0U;
  }

  if (duty > MAX_COMPARE)
  {
    duty = MAX_COMPARE;
  }

  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, duty);
}
// cald add stop maby for garentles motors lock up



















