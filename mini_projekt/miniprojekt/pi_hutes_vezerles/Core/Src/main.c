/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Hőmérséklet-függő PWM hűtésvezérlés PI szabályozóval
  *                   - Fő bemenet: Hőmérséklet szenzor (LM75A I2C1 / tartalék NTC PA1)
  *                   - Fő kimenet: DC motor + propeller (PWM: TIM2_CH1 / PA5)
  *                   - PI paraméter potméterek: PC0 (Kp), PC1 (Ki)
  *                   - Visszajelző LED-ek: PE8 (Zöld - referencia elérve), PE9 (Motor fut)
  *                   - Kijelző: I2C1 SSD1306 OLED (PB6 SCL, PB7 SDA)
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dac.h"
#include "i2c.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <math.h>
#include "OLED.h"
#include "motor.h"
#include "temperature_sensor.h"
#include "thermistor_misc.h"
#include "pi_controller.h"
/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define PI_SAMPLE_TIME_S          0.1f    /* TIM10 periódus: 100 ms (10 Hz) */
#define KP_MAX_VALUE              50.0f   /* PC0 potméter max Kp értéke */
#define KI_MAX_VALUE              10.0f   /* PC1 potméter max Ki értéke [1/s] */

#define DEFAULT_TEMP_REF_C        25.0f   /* Alapértelmezett referencia hőmérséklet */
#define MIN_TEMP_REF_C            10.0f
#define MAX_TEMP_REF_C            60.0f
#define TEMP_REF_STEP_C           0.5f    /* Gombnyomásonkénti lépésköz */
#define TEMP_REF_TOLERANCE_C      0.5f    /* Zöld LED bekapcsolási sáv: |T - Tref| <= 0.5 °C */
#define MOTOR_RUN_THRESHOLD_PCT   0.5f    /* Motor futás LED küszöb [%] */

#define ADC_AVG_SAMPLES           16U
#define BTN_DEBOUNCE_MS           180U
/* USER CODE END PD */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
static volatile uint8_t pi_tick_flag = 0;

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
  uint8_t prev_state;
  uint32_t last_press_ms;
} DebouncedButton_t;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void FormatFixed1(char *buf, size_t size, float val, uint8_t show_plus);
static void FormatFixed2(char *buf, size_t size, float val);
static uint8_t Button_IsRisingEdge(DebouncedButton_t *btn, uint32_t now_ms);
static void UpdateStatusLEDs(float temp_meas, float temp_ref, float pwm_pct);
static void UpdateOLEDDisplay(float temp_meas, float temp_ref, float pwm_pct,
                              const PI_Controller_t *pi, uint8_t use_lm75a,
                              uint8_t at_ref, uint8_t motor_on);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void FormatFixed1(char *buf, size_t size, float val, uint8_t show_plus)
{
  int32_t scaled = (int32_t)(val * 10.0f + (val >= 0.0f ? 0.5f : -0.5f));
  const char *sign = "";

  if (scaled < 0)
  {
    sign = "-";
    scaled = -scaled;
  }
  else if (show_plus)
  {
    sign = "+";
  }

  snprintf(buf, size, "%s%ld.%ld", sign, (long)(scaled / 10), (long)(scaled % 10));
}

static void FormatFixed2(char *buf, size_t size, float val)
{
  int32_t scaled = (int32_t)(val * 100.0f + (val >= 0.0f ? 0.5f : -0.5f));
  const char *sign = "";

  if (scaled < 0)
  {
    sign = "-";
    scaled = -scaled;
  }

  snprintf(buf, size, "%s%ld.%02ld", sign, (long)(scaled / 100), (long)(scaled % 100));
}

static uint8_t Button_IsRisingEdge(DebouncedButton_t *btn, uint32_t now_ms)
{
  uint8_t current = (HAL_GPIO_ReadPin(btn->port, btn->pin) == GPIO_PIN_SET) ? 1U : 0U;
  uint8_t triggered = 0U;

  if (current == 1U && btn->prev_state == 0U)
  {
    if ((now_ms - btn->last_press_ms) >= BTN_DEBOUNCE_MS)
    {
      btn->last_press_ms = now_ms;
      triggered = 1U;
    }
  }

  btn->prev_state = current;
  return triggered;
}

static void UpdateStatusLEDs(float temp_meas, float temp_ref, float pwm_pct)
{
  uint8_t at_ref = (fabsf(temp_meas - temp_ref) <= TEMP_REF_TOLERANCE_C) ? 1U : 0U;
  uint8_t motor_on = (pwm_pct > MOTOR_RUN_THRESHOLD_PCT) ? 1U : 0U;

  /* Külső visszajelző LED-ek (PE8: zöld - referencia elérve, PE9: motor működik) */
  HAL_GPIO_WritePin(LED_REF_GPIO_Port, LED_REF_Pin, at_ref ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED_MOTOR_GPIO_Port, LED_MOTOR_Pin, motor_on ? GPIO_PIN_SET : GPIO_PIN_RESET);

  /* Alaplapi HMI_LED_1 és HMI_LED_2 tükrözése a könnyebb hibakereséshez */
  HAL_GPIO_WritePin(HMI_LED_1_GPIO_Port, HMI_LED_1_Pin, at_ref ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(HMI_LED_2_GPIO_Port, HMI_LED_2_Pin, motor_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void UpdateOLEDDisplay(float temp_meas, float temp_ref, float pwm_pct,
                              const PI_Controller_t *pi, uint8_t use_lm75a,
                              uint8_t at_ref, uint8_t motor_on)
{
  char line[32];
  char val1[12];
  char val2[12];

  OLED_Fill(Black);

  /* 1. sor: Mért és referencia hőmérséklet */
  FormatFixed1(val1, sizeof(val1), temp_meas, 0);
  FormatFixed1(val2, sizeof(val2), temp_ref, 0);
  snprintf(line, sizeof(line), "T:%sC Ref:%sC", val1, val2);
  OLED_SetCursor(2, 0);
  OLED_WriteString(line, Font_7x10, White);

  /* 2. sor: Motor PWM és állapot */
  FormatFixed1(val1, sizeof(val1), pwm_pct, 0);
  const char *state_tag = motor_on ? (at_ref ? "[OK+]" : "[FUT]") : (at_ref ? "[REF]" : "[ALL]");
  snprintf(line, sizeof(line), "PWM:%s%% %s", val1, state_tag);
  OLED_SetCursor(2, 13);
  OLED_WriteString(line, Font_7x10, White);

  /* 3. sor: Potméterekkel állított Kp és Ki paraméterek */
  FormatFixed1(val1, sizeof(val1), pi->kp, 0);
  FormatFixed2(val2, sizeof(val2), pi->ki);
  snprintf(line, sizeof(line), "Kp:%s Ki:%s", val1, val2);
  OLED_SetCursor(2, 26);
  OLED_WriteString(line, Font_7x10, White);

  /* 4. sor: Szabályozási hiba és integráló tag */
  FormatFixed1(val1, sizeof(val1), pi->last_error, 1);
  FormatFixed1(val2, sizeof(val2), pi->integral, 0);
  snprintf(line, sizeof(line), "E:%sC I:%s%%", val1, val2);
  OLED_SetCursor(2, 39);
  OLED_WriteString(line, Font_7x10, White);

  /* 5. sor: Aktív szenzor és gomb súgó */
  snprintf(line, sizeof(line), "%s BTN1/5:Ref", use_lm75a ? "LM75A" : "NTC  ");
  OLED_SetCursor(2, 52);
  OLED_WriteString(line, Font_7x10, White);

  OLED_UpdateScreen();
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM10)
  {
    Motor_UpdateSpeedFromEncoder(htim);
    pi_tick_flag = 1U;
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_ADC1_Init();
  MX_DAC_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM10_Init();

  /* USER CODE BEGIN 2 */
  OLED_Init();
  Motor_init();

  uint8_t use_lm75a = LM75A_IsPresent();
  float temp_meas = DEFAULT_TEMP_REF_C;
  float temp_ref = DEFAULT_TEMP_REF_C;
  float pwm_duty_pct = 0.0f;

  PI_Controller_t pi;
  PI_Init(&pi, 10.0f, 1.0f, PI_SAMPLE_TIME_S, 0.0f, 100.0f);

  DebouncedButton_t btn_up    = { HMI_BTN_1_GPIO_Port, HMI_BTN_1_Pin, 0U, 0U };
  DebouncedButton_t btn_down  = { HMI_BTN_5_GPIO_Port, HMI_BTN_5_Pin, 0U, 0U };
  DebouncedButton_t btn_reset = { HMI_BTN_3_GPIO_Port, HMI_BTN_3_Pin, 0U, 0U };

  uint8_t oled_divider = 0U;

  /* Induló hőmérséklet mérés */
  if (use_lm75a)
  {
    (void)LM75A_GetTemperature(&temp_meas);
  }
  else
  {
    temp_meas = CalculateTemperature(ADC_ReadChannelAvg(ADC_CHANNEL_1, ADC_AVG_SAMPLES));
  }

  /* 100 ms-os PI mintavételezési időzítő indítása */
  __HAL_TIM_CLEAR_FLAG(&htim10, TIM_FLAG_UPDATE);
  HAL_TIM_Base_Start_IT(&htim10);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t now_ms = HAL_GetTick();

    /* Referencia hőmérséklet állítása az alaplapi gombokkal vagy SW1=ON esetén HMI_POT-tal */
    if (HAL_GPIO_ReadPin(HMI_SW_1_GPIO_Port, HMI_SW_1_Pin) == GPIO_PIN_SET)
    {
      uint16_t raw_ref = ADC_ReadChannelAvg(ADC_CHANNEL_8, 8U);
      temp_ref = 15.0f + ((float)raw_ref / 4095.0f) * 30.0f;
    }
    else
    {
      if (Button_IsRisingEdge(&btn_up, now_ms))
      {
        temp_ref += TEMP_REF_STEP_C;
        if (temp_ref > MAX_TEMP_REF_C) temp_ref = MAX_TEMP_REF_C;
      }
      if (Button_IsRisingEdge(&btn_down, now_ms))
      {
        temp_ref -= TEMP_REF_STEP_C;
        if (temp_ref < MIN_TEMP_REF_C) temp_ref = MIN_TEMP_REF_C;
      }
      if (Button_IsRisingEdge(&btn_reset, now_ms))
      {
        temp_ref = DEFAULT_TEMP_REF_C;
        PI_Reset(&pi);
      }
    }

    /* 100 ms-onként (10 Hz) végrehajtott szabályozási ciklus */
    if (pi_tick_flag)
    {
      pi_tick_flag = 0U;

      /* 1. PI paraméterek beolvasása a két külső potméterről (PC0 -> Kp, PC1 -> Ki) */
      uint16_t raw_kp = ADC_ReadChannelAvg(ADC_CHANNEL_10, ADC_AVG_SAMPLES);
      uint16_t raw_ki = ADC_ReadChannelAvg(ADC_CHANNEL_11, ADC_AVG_SAMPLES);

      float kp = ((float)raw_kp / 4095.0f) * KP_MAX_VALUE;
      float ki = ((float)raw_ki / 4095.0f) * KI_MAX_VALUE;
      PI_SetParameters(&pi, kp, ki);

      /* 2. Hőmérséklet kiolvasása */
      if (use_lm75a)
      {
        if (LM75A_GetTemperature(&temp_meas) != HAL_OK)
        {
          /* I2C hiba esetén biztonságos állapot */
          use_lm75a = LM75A_IsPresent();
        }
      }
      else
      {
        uint16_t raw_temp = ADC_ReadChannelAvg(ADC_CHANNEL_1, ADC_AVG_SAMPLES);
        temp_meas = CalculateTemperature(raw_temp);
      }

      /* 3. PI hűtési szabályozás és motor PWM vezérlés */
      pwm_duty_pct = PI_UpdateCooling(&pi, temp_ref, temp_meas);
      Motor_setPWMDutyPercent(pwm_duty_pct);

      /* 4. Visszajelző LED-ek frissítése (PE8: referencia, PE9: motor futás) */
      UpdateStatusLEDs(temp_meas, temp_ref, pwm_duty_pct);

      /* 5. OLED kijelző frissítése 200 ms-onként */
      oled_divider++;
      if (oled_divider >= 2U)
      {
        oled_divider = 0U;
        uint8_t at_ref = (fabsf(temp_meas - temp_ref) <= TEMP_REF_TOLERANCE_C) ? 1U : 0U;
        uint8_t motor_on = (pwm_duty_pct > MOTOR_RUN_THRESHOLD_PCT) ? 1U : 0U;
        UpdateOLEDDisplay(temp_meas, temp_ref, pwm_duty_pct, &pi, use_lm75a, at_ref, motor_on);
      }
    }
    /* USER CODE END WHILE */
  }
}

/**
  * @brief System Clock Configuration (168 MHz HSE PLL)
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                              | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  (void)file;
  (void)line;
}
#endif /* USE_FULL_ASSERT */
