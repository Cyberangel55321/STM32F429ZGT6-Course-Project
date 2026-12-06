#include "mpu6050.h"

#include "i2c.h"

static HAL_StatusTypeDef MPU6050_WriteRegister(uint8_t reg, uint8_t value)
{
  return HAL_I2C_Mem_Write(
      &hi2c1,
      MPU6050_I2C_ADDRESS,
      reg,
      I2C_MEMADD_SIZE_8BIT,
      &value,
      1U,
      100U);
}

HAL_StatusTypeDef MPU6050_Init(void)
{
  uint8_t identity = 0U;

  if ((MPU6050_ReadWhoAmI(&identity) != HAL_OK) ||
      (identity != MPU6050_WHO_AM_I_VALUE))
  {
    return HAL_ERROR;
  }

  if (MPU6050_WriteRegister(MPU6050_REG_PWR_MGMT_1, 0x80U) != HAL_OK)
  {
    return HAL_ERROR;
  }

  HAL_Delay(100U);

  if ((MPU6050_WriteRegister(MPU6050_REG_PWR_MGMT_1, 0x01U) != HAL_OK) ||
      (MPU6050_WriteRegister(MPU6050_REG_SMPLRT_DIV, 9U) != HAL_OK) ||
      (MPU6050_WriteRegister(MPU6050_REG_CONFIG, 0x03U) != HAL_OK) ||
      (MPU6050_WriteRegister(MPU6050_REG_GYRO_CONFIG, 0x00U) != HAL_OK) ||
      (MPU6050_WriteRegister(MPU6050_REG_ACCEL_CONFIG, 0x00U) != HAL_OK))
  {
    return HAL_ERROR;
  }

  HAL_Delay(20U);
  return HAL_OK;
}

HAL_StatusTypeDef MPU6050_ReadWhoAmI(uint8_t *identity)
{
  if (identity == 0)
  {
    return HAL_ERROR;
  }

  return HAL_I2C_Mem_Read(
      &hi2c1,
      MPU6050_I2C_ADDRESS,
      MPU6050_REG_WHO_AM_I,
      I2C_MEMADD_SIZE_8BIT,
      identity,
      1U,
      100U);
}

HAL_StatusTypeDef MPU6050_ReadRaw(MPU6050_RawData *data)
{
  uint8_t bytes[14];

  if (data == 0)
  {
    return HAL_ERROR;
  }

  if (HAL_I2C_Mem_Read(
          &hi2c1,
          MPU6050_I2C_ADDRESS,
          MPU6050_REG_ACCEL_XOUT_H,
          I2C_MEMADD_SIZE_8BIT,
          bytes,
          (uint16_t)sizeof(bytes),
          100U) != HAL_OK)
  {
    return HAL_ERROR;
  }

  data->accelX = (int16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
  data->accelY = (int16_t)(((uint16_t)bytes[2] << 8) | bytes[3]);
  data->accelZ = (int16_t)(((uint16_t)bytes[4] << 8) | bytes[5]);
  data->temperature = (int16_t)(((uint16_t)bytes[6] << 8) | bytes[7]);
  data->gyroX = (int16_t)(((uint16_t)bytes[8] << 8) | bytes[9]);
  data->gyroY = (int16_t)(((uint16_t)bytes[10] << 8) | bytes[11]);
  data->gyroZ = (int16_t)(((uint16_t)bytes[12] << 8) | bytes[13]);

  return HAL_OK;
}
