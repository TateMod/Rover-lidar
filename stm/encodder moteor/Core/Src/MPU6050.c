/*
 * MPU6050.c
 *
 *  Created on: 12 Aug 2026
 *      Author: tate
 */


//HAL_I2C_Mem_Read(&hi2c1, device_address << 1, ACCEL_XOUT_H, 1, buf, 14, 100);


//uint8_t data = 0x00;
//HAL_I2C_Mem_Write(&hi2c1, device_address << 1, power_mangment_1, 1, &data, 1, 100);


#include "stm32f4xx_hal.h"
#include "MPU6050.h"
extern I2C_HandleTypeDef hi2c1;

#define device_address  0x68

#define power_mangment_1 0x6B

#define clock_select  0x6B

#define who_am_i  0x75

#define config  0x1A
#define gyro_config  0x1B
#define accel_config  0x1C

#define ACCEL_XOUT_H  0x3B
#define ACCEL_XOUT_L  0x3c
#define ACCEL_YOUT_H  0x3d
#define ACCEL_YOUT_L  0x3e
#define ACCEL_ZOUT_H  0x3f
#define ACCEL_ZOUT_L  0x40

#define GYRO_XOUT_H 0x43
#define GYRO_XOUT_L  0x44
#define GYRO_YOUT_H  0x45
#define GYRO_YOUT_L  0x46
#define GYRO_ZOUT_H  0x47
#define GYRO_ZOUT_L  0x48

float  accel_scale = 16384.0f;
float gyro_scale = 131.0f;

/*
//clock selct 2b

void MPU6050_init(void){
 uint8_t who_am_i_val = 0;

 HAL_I2C_Mem_Read(&hi2c1, device_address << 1, 0x75, 1, &who_am_i_val, 1, 100);

 uint8_t data = 0x00;
 HAL_I2C_Mem_Write(&hi2c1, device_address << 1, power_mangment_1, 1, &data, 1, 100);

//gyro config 1b
 //accelrometer 1c
  data = 0x03;
 HAL_I2C_Mem_Write(&hi2c1, device_address << 1, config, 1, &data, 1, 100);// DLPF_CFG = 3  44Hz accel, 42Hz gyro


 data = 0b00000000;
 HAL_I2C_Mem_Write(&hi2c1,  device_address << 1,gyro_config, 1, &data, 1, 100);// 250/s


 data = 0b00000000;
 HAL_I2C_Mem_Write(&hi2c1, device_address << 1, accel_config, 1, &data, 1, 100);// 2g

}

*/
uint8_t MPU6050_init(void) {
  uint8_t who_am_i_val = 0;
  HAL_StatusTypeDef r1 = HAL_I2C_Mem_Read(&hi2c1, device_address << 1, who_am_i, 1, &who_am_i_val, 1, 100);

  uint8_t data = 0x00;
  HAL_StatusTypeDef r2 = HAL_I2C_Mem_Write(&hi2c1, device_address << 1, power_mangment_1, 1, &data, 1, 100);

  data = 0x03;
  HAL_I2C_Mem_Write(&hi2c1, device_address << 1, config, 1, &data, 1, 100);

  data = 0x00;
  HAL_I2C_Mem_Write(&hi2c1, device_address << 1, gyro_config, 1, &data, 1, 100);

  data = 0x00;
  HAL_I2C_Mem_Write(&hi2c1, device_address << 1, accel_config, 1, &data, 1, 100);

  return (r1 == HAL_OK && r2 == HAL_OK) ? 1 : 0;
}

uint8_t MPU6050_data(float *accel_x, float *accel_y, float *accel_z, float *gyro_x, float *gyro_y, float *gyro_z) {
  uint8_t buf[14] = {0};
  HAL_StatusTypeDef st = HAL_I2C_Mem_Read(&hi2c1, device_address << 1, ACCEL_XOUT_H, 1, buf, 14, 100);

  int16_t ax = (int16_t)((buf[0] << 8) | buf[1]);
  int16_t ay = (int16_t)((buf[2] << 8) | buf[3]);
  int16_t az = (int16_t)((buf[4] << 8) | buf[5]);

  int16_t gx = (int16_t)((buf[8] << 8) | buf[9]);
  int16_t gy = (int16_t)((buf[10] << 8) | buf[11]);
  int16_t gz = (int16_t)((buf[12] << 8) | buf[13]);

  *accel_x = ax / accel_scale;
  *accel_y = ay / accel_scale;
  *accel_z = az / accel_scale;

  *gyro_x = gx / gyro_scale;
  *gyro_y = gy / gyro_scale;
  *gyro_z = gz / gyro_scale;

  return (st == HAL_OK) ? 1 : 0;
}


float heading_deg = 0.0f;        // integrated yaw angle
float heading_bias = 0.0f;       // gyro Z reading when still, deg/s
static uint32_t heading_last_ms = 0;

void heading_calibrate(void){    // robot must be still
  float ax, ay, az, gx, gy, gz, sum = 0.0f;
  int n = 0;
  for (int i = 0; i < 500; i++){
    if (MPU6050_data(&ax,&ay,&az,&gx,&gy,&gz)) { sum += gz; n++; }
    HAL_Delay(2);
  }
  if (n) heading_bias = sum / n;
  heading_deg = 0.0f;
  heading_last_ms = HAL_GetTick();
}

void heading_update(void){       // call once per 20 ms loop
  float ax, ay, az, gx, gy, gz;
  uint32_t now = HAL_GetTick();
  float dt = (now - heading_last_ms) * 0.001f;
  heading_last_ms = now;
  if (!MPU6050_data(&ax,&ay,&az,&gx,&gy,&gz)) return;
  heading_deg += (gz - heading_bias) * dt;
}


/*
void MPU6050_data(float *accel_x, float *accel_y, float *accel_z, float *gyro_x, float *gyro_y, float *gyro_z){
uint8_t buf[14];// reads 14 bytes (everything)
HAL_I2C_Mem_Read(&hi2c1, device_address << 1, ACCEL_XOUT_H, 1, buf, 14, 100);

//msb/lsb shifting
//accell
int16_t ax = (buf[0]  << 8) | buf[1];
int16_t ay = (buf[2]  << 8) | buf[3];
int16_t az = (buf[4]  << 8) | buf[5];


//temp
int16_t t = (buf[6]  << 8) | buf[7];

//gyrp
int16_t gx = (buf[8]  << 8) | buf[9];
int16_t gy = (buf[10]  << 8) | buf[11];
int16_t gz = (buf[12]  << 8) | buf[13];

 *accel_x = ax / accel_scale;
 *accel_y = ay / accel_scale;
 *accel_z = az / accel_scale; //  +-2g

 *gyro_x  = gx / gyro_scale;
 *gyro_y  = gy / gyro_scale;
 *gyro_z  = gz / gyro_scale; // +-250°/s
}
*/
