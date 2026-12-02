/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   This file provides code for the configuration
  *          of all used GPIO pins.
  ******************************************************************************
  */
/* USER CODE END Header */

#include "gpio.h"

void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /* Kezdeti kimeneti jelszintek: minden LED és motor bemenet 0 */
  HAL_GPIO_WritePin(GPIOA, MOTOR_FIN_Pin|MOTOR_RIN_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOE, LED_REF_Pin|LED_MOTOR_Pin
                          |GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13
                          |GPIO_PIN_14|GPIO_PIN_15, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOD, HMI_LED_4_Pin|HMI_LED_3_Pin|HMI_LED_2_Pin|HMI_LED_1_Pin, GPIO_PIN_RESET);

  /* Motor FIN/RIN kimenetek */
  GPIO_InitStruct.Pin = MOTOR_FIN_Pin|MOTOR_RIN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* Enkóder bemenetek (külső megszakítással, opcionális) */
  GPIO_InitStruct.Pin = ENC_PHASE_A_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(ENC_PHASE_A_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = ENC_PHASE_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(ENC_PHASE_B_GPIO_Port, &GPIO_InitStruct);

  /* Külső LED-ek: PE8 (LED_REF - zöld, referencia elérve) és PE9 (LED_MOTOR - motor megy) */
  GPIO_InitStruct.Pin = LED_REF_Pin|LED_MOTOR_Pin
                          |GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13
                          |GPIO_PIN_14|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /* Alaplapi nyomógombok (PB12..PB15) */
  GPIO_InitStruct.Pin = HMI_BTN_5_Pin|HMI_BTN_4_Pin|HMI_BTN_3_Pin|HMI_BTN_2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* Alaplapi nyomógomb 1 és DIP kapcsolók (PD8..PD12) */
  GPIO_InitStruct.Pin = HMI_BTN_1_Pin|HMI_SW_4_Pin|HMI_SW_3_Pin|HMI_SW_2_Pin|HMI_SW_1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* Alaplapi visszajelző LED-ek (PD4..PD7) */
  GPIO_InitStruct.Pin = HMI_LED_4_Pin|HMI_LED_3_Pin|HMI_LED_2_Pin|HMI_LED_1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* EXTI megszakítások az enkóderhez */
  HAL_NVIC_SetPriority(EXTI2_IRQn, 4, 0);
  HAL_NVIC_EnableIRQ(EXTI2_IRQn);

  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 4, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}
