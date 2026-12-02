/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* Analóg bemenetek: külső potméterek (PI paraméterek) + tartalék NTC + alaplapi potméter */
#define POT_KP_Pin GPIO_PIN_0
#define POT_KP_GPIO_Port GPIOC
#define POT_KI_Pin GPIO_PIN_1
#define POT_KI_GPIO_Port GPIOC
#define TEMP_SEN_Pin GPIO_PIN_1
#define TEMP_SEN_GPIO_Port GPIOA
#define HMI_POT_Pin GPIO_PIN_0
#define HMI_POT_GPIO_Port GPIOB

/* Motor vezérlés (BD6211F H-híd IC) és enkóder lábak */
#define MOTOR_VREF_Pin GPIO_PIN_4
#define MOTOR_VREF_GPIO_Port GPIOA
#define MOTOR_FIN_Pin GPIO_PIN_5
#define MOTOR_FIN_GPIO_Port GPIOA
#define MOTOR_RIN_Pin GPIO_PIN_6
#define MOTOR_RIN_GPIO_Port GPIOA
#define ENC_PHASE_A_Pin GPIO_PIN_7
#define ENC_PHASE_A_GPIO_Port GPIOA
#define ENC_PHASE_A_EXTI_IRQn EXTI9_5_IRQn
#define ENC_PHASE_B_Pin GPIO_PIN_2
#define ENC_PHASE_B_GPIO_Port GPIOB
#define ENC_PHASE_B_EXTI_IRQn EXTI2_IRQn

/* Külső visszajelző LED-ek (PE8: zöld - referencia elérve, PE9: motor futás/hűtés aktív) */
#define LED_REF_Pin GPIO_PIN_8
#define LED_REF_GPIO_Port GPIOE
#define LED_MOTOR_Pin GPIO_PIN_9
#define LED_MOTOR_GPIO_Port GPIOE

/* Alaplapi HMI gombok, kapcsolók és LED-ek */
#define HMI_BTN_5_Pin GPIO_PIN_12
#define HMI_BTN_5_GPIO_Port GPIOB
#define HMI_BTN_4_Pin GPIO_PIN_13
#define HMI_BTN_4_GPIO_Port GPIOB
#define HMI_BTN_3_Pin GPIO_PIN_14
#define HMI_BTN_3_GPIO_Port GPIOB
#define HMI_BTN_2_Pin GPIO_PIN_15
#define HMI_BTN_2_GPIO_Port GPIOB
#define HMI_BTN_1_Pin GPIO_PIN_8
#define HMI_BTN_1_GPIO_Port GPIOD
#define HMI_SW_4_Pin GPIO_PIN_9
#define HMI_SW_4_GPIO_Port GPIOD
#define HMI_SW_3_Pin GPIO_PIN_10
#define HMI_SW_3_GPIO_Port GPIOD
#define HMI_SW_2_Pin GPIO_PIN_11
#define HMI_SW_2_GPIO_Port GPIOD
#define HMI_SW_1_Pin GPIO_PIN_12
#define HMI_SW_1_GPIO_Port GPIOD
#define HMI_LED_4_Pin GPIO_PIN_4
#define HMI_LED_4_GPIO_Port GPIOD
#define HMI_LED_3_Pin GPIO_PIN_5
#define HMI_LED_3_GPIO_Port GPIOD
#define HMI_LED_2_Pin GPIO_PIN_6
#define HMI_LED_2_GPIO_Port GPIOD
#define HMI_LED_1_Pin GPIO_PIN_7
#define HMI_LED_1_GPIO_Port GPIOD

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
