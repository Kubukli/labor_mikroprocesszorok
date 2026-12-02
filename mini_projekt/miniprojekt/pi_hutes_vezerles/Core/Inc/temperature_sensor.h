/*
 * temperature_sensor.h
 * LM75A I2C hőmérséklet szenzor meghajtó (13_fejezet_temperature_sensor alapján).
 */

#ifndef INC_TEMPERATURE_SENSOR_H_
#define INC_TEMPERATURE_SENSOR_H_

#include "main.h"

#define LM75A_BASEADDRESS      0x90
#define LM75A_TIMEOUT          100

#define LM75A_REG_CONF         0x01
#define LM75A_REG_TEMP         0x00
#define LM75A_REG_TOS          0x03
#define LM75A_REG_THYST        0x02

#define LM75A_OS_F_QUE_1       0x00
#define LM75A_OS_F_QUE_2       0x01
#define LM75A_OS_F_QUE_4       0x02
#define LM75A_OS_F_QUE_6       0x03
#define LM75A_OS_F_QUE_MASK    0x18
#define LM75A_OS_F_QUE_POS     3

#define LM75A_OS_POL_LOW       0x00
#define LM75A_OS_POL_HIGH      0x01
#define LM75A_OS_POL_MASK      0x04
#define LM75A_OS_POL_POS       2

#define LM75A_OS_COMP          0x00
#define LM75A_OS_INT           0x01
#define LM75A_OS_COMP_INT_MASK 0x02
#define LM75A_OS_COMP_INT_POS  1

#define LM75A_NORMAL           0x00
#define LM75A_SHUTDOWN         0x01
#define LM75A_SHUTDOWN_MASK    0x01

#define LM75A_TOS_REG_SHIFT    8
#define LM75A_THYST_REG_SHIFT  8

uint8_t LM75A_IsPresent(void);
HAL_StatusTypeDef LM75A_Write(uint8_t reg, uint8_t value);
HAL_StatusTypeDef LM75A_WriteWord(uint8_t reg, uint16_t value);
HAL_StatusTypeDef LM75A_Read(uint8_t reg, uint8_t* value);
HAL_StatusTypeDef LM75A_ReadWord(uint8_t reg, uint16_t* value);
HAL_StatusTypeDef LM75A_GetTemperature(float* temp);
HAL_StatusTypeDef LM75A_SetOSTemperature(uint16_t temperature);
HAL_StatusTypeDef LM75A_SetOSHysteresis(uint16_t hysteresis);

#endif /* INC_TEMPERATURE_SENSOR_H_ */
