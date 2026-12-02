/**
  ******************************************************************************
  * File Name          : ADC.c
  * Description        : This file provides code for the configuration
  *                      of the ADC instances.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2021 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "adc.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

ADC_HandleTypeDef hadc1;

/* ADC1 inicializálás */
void MX_ADC1_Init(void)
{
  /* Változó létrehozása a későbbi csatorna konfigurációnak */
  ADC_ChannelConfTypeDef sConfig = {0};

  /* ADC perifériának a konfigurációja */
  hadc1.Instance = ADC1;
  /* Órajel előosztása */
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  /* Felbontás megadása*/
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  /* Szkenneléses mód letiltása */
  hadc1.Init.ScanConvMode = DISABLE;
  /* Folyamatos mód letiltása */
  hadc1.Init.ContinuousConvMode = DISABLE;
  /* Szakaszos mód letiltása */
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  /* Szoftveres konverzió indításának beállítása */
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  /* Adat bit-ek igazításának kiválasztása */
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  /* Konverzió során használt csatornák száma */
  hadc1.Init.NbrOfConversion = 1;
  /* DMA letiltása */
  hadc1.Init.DMAContinuousRequests = DISABLE;
  /* Konverzió végét jelző esemény kiválasztása */
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  /* ADC-t inicializáló függvény meghívása */
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
	/* Hibakezelés */
    Error_Handler();
  }
  /* Csatorna konfigurációja */
  /* Csatorna megadása */
  sConfig.Channel = ADC_CHANNEL_8;
  /* Rang megadása */
  sConfig.Rank = 1;
  /* Mintavételezés időtartama a konverzió során */
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  /* Csatornát inicializáló függvény meghívása */
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
	/* Hibakezelés */
    Error_Handler();
  }

}

void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(adcHandle->Instance==ADC1)
  {
  /* USER CODE BEGIN ADC1_MspInit 0 */

  /* USER CODE END ADC1_MspInit 0 */
	/* ADC1 órajelének engedélyezése */
    __HAL_RCC_ADC1_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /* GPIO konfigurációja */
    GPIO_InitStruct.Pin = HMI_POT_Pin;
    /* ADC mód beállítása */
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    /* Nincs belső szintrehúzás */
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    /* GPIO-t inicializáló függvény */
    HAL_GPIO_Init(HMI_POT_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN ADC1_MspInit 1 */

  /* USER CODE END ADC1_MspInit 1 */
  }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{

  if(adcHandle->Instance==ADC1)
  {
  /* USER CODE BEGIN ADC1_MspDeInit 0 */

  /* USER CODE END ADC1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_ADC1_CLK_DISABLE();

    /**ADC1 GPIO Configuration
    PB0     ------> ADC1_IN8
    */
    HAL_GPIO_DeInit(HMI_POT_GPIO_Port, HMI_POT_Pin);

  /* USER CODE BEGIN ADC1_MspDeInit 1 */

  /* USER CODE END ADC1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
