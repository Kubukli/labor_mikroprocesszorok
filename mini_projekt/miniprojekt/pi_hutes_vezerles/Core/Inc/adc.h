/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    adc.h
  * @brief   This file contains all the function prototypes for
  *          the adc.c file
  ******************************************************************************
  */
/* USER CODE END Header */
#ifndef __ADC_H__
#define __ADC_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

extern ADC_HandleTypeDef hadc1;

void MX_ADC1_Init(void);

/* USER CODE BEGIN Prototypes */
/**
  * @brief  Kiválasztott ADC1 csatorna átlagolt kiolvasása (0..4095).
  * @param  channel: ADC_CHANNEL_x makró (pl. ADC_CHANNEL_10 a PC0-hoz)
  * @param  samples: Átlagolandó minták száma (>= 1)
  * @retval 12 bites átlagolt ADC érték
  */
uint16_t ADC_ReadChannelAvg(uint32_t channel, uint8_t samples);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H__ */
