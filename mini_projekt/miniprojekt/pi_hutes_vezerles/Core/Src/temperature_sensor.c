/*
 * temperature_sensor.c
 */

#include "temperature_sensor.h"
#include "i2c.h"

uint8_t LM75A_IsPresent(void)
{
  return (HAL_I2C_IsDeviceReady(&hi2c1, LM75A_BASEADDRESS, 3, LM75A_TIMEOUT) == HAL_OK) ? 1U : 0U;
}

HAL_StatusTypeDef LM75A_Write(uint8_t reg, uint8_t value)
{
  uint8_t data[2];
  data[0] = reg;
  data[1] = value;
  return HAL_I2C_Master_Transmit(&hi2c1, LM75A_BASEADDRESS, data, 2, LM75A_TIMEOUT);
}

HAL_StatusTypeDef LM75A_WriteWord(uint8_t reg, uint16_t value)
{
  uint8_t data[3];
  data[0] = reg;
  data[1] = (uint8_t)(value >> 8);
  data[2] = (uint8_t)value;
  return HAL_I2C_Master_Transmit(&hi2c1, LM75A_BASEADDRESS, data, 3, LM75A_TIMEOUT);
}

HAL_StatusTypeDef LM75A_Read(uint8_t reg, uint8_t* value)
{
  HAL_StatusTypeDef status_tx = HAL_I2C_Master_Transmit(&hi2c1, LM75A_BASEADDRESS, &reg, 1, LM75A_TIMEOUT);
  if (status_tx != HAL_OK)
  {
    return status_tx;
  }
  return HAL_I2C_Master_Receive(&hi2c1, LM75A_BASEADDRESS, value, 1, LM75A_TIMEOUT);
}

HAL_StatusTypeDef LM75A_ReadWord(uint8_t reg, uint16_t* val)
{
  uint8_t receive_buffer[2];
  HAL_StatusTypeDef stat_tx = HAL_I2C_Master_Transmit(&hi2c1, LM75A_BASEADDRESS, &reg, 1, LM75A_TIMEOUT);
  if (stat_tx != HAL_OK)
  {
    return stat_tx;
  }

  HAL_StatusTypeDef stat_rx = HAL_I2C_Master_Receive(&hi2c1, LM75A_BASEADDRESS, receive_buffer, 2, LM75A_TIMEOUT);
  if (stat_rx != HAL_OK)
  {
    return stat_rx;
  }

  *val = ((uint16_t)receive_buffer[0] << 8) | receive_buffer[1];
  return HAL_OK;
}

HAL_StatusTypeDef LM75A_GetTemperature(float* temp)
{
  uint16_t temp_register = 0;
  int16_t temp_signed = 0;
  HAL_StatusTypeDef status;

  status = LM75A_ReadWord(LM75A_REG_TEMP, &temp_register);
  if (status != HAL_OK)
  {
    return status;
  }

  /* 11 bites kettes komplemens hőmérséklet érték (0.125 °C / LSB) */
  temp_signed = (int16_t)temp_register >> 5;
  *temp = (float)temp_signed * 0.125f;

  return HAL_OK;
}

HAL_StatusTypeDef LM75A_SetOSTemperature(uint16_t temperature)
{
  temperature <<= LM75A_TOS_REG_SHIFT;
  return LM75A_WriteWord(LM75A_REG_TOS, temperature);
}

HAL_StatusTypeDef LM75A_SetOSHysteresis(uint16_t hysteresis)
{
  hysteresis <<= LM75A_THYST_REG_SHIFT;
  return LM75A_WriteWord(LM75A_REG_THYST, hysteresis);
}
