/*
 * motor.c
 *
 *  A 17_fejezet_motorvezerles forráskódja alapján (BD6211F H-híd PWM vezérlés).
 */

#include "motor.h"
#include "tim.h"
#include "dac.h"

#define IS_MOTOR_PIN(PIN) (((PIN) == MOTOR_FIN_PIN) || \
                           ((PIN) == MOTOR_RIN_PIN))

#define IS_MOTOR_OPMODE(MODE) (((MODE) == Motor_OpModeA) || \
                               ((MODE) == Motor_OpModeB) || \
                               ((MODE) == Motor_OpModeC) || \
                               ((MODE) == Motor_OpModeD) || \
                               ((MODE) == Motor_OpModeE) || \
                               ((MODE) == Motor_OpModeF) || \
                               ((MODE) == Motor_OpModeG) || \
                               ((MODE) == Motor_OpModeH) || \
                               ((MODE) == Motor_OpModeI) || \
                               ((MODE) == Motor_OpModeJ))

#define IS_MOTOR_DIR(DIR) (((DIR) == Motor_DIR_FORWARD) || \
                           ((DIR) == Motor_DIR_REVERSE))

uint8_t Motor_opMode = Motor_OpModeA;
uint16_t Motor_PWMDuty = 0;
uint8_t encoder_state = 0;
volatile int32_t encoder_position_act = 0;
int32_t encoder_position_prev = 0;
volatile int32_t enc_error = 0;
float encoder_speed_rpm = 0.0f;
float output_speed_rpm = 0.0f;

void Motor_init(void)
{
  enc_error = 0;
  Motor_PWMDuty = 0;
  encoder_state = 0;
  encoder_position_act = 0;
  encoder_position_prev = 0;
  encoder_speed_rpm = 0.0f;
  output_speed_rpm = 0.0f;

  /* PWM előre mód (FIN=PWM, RIN=0) beállítása a hűtőventilátorhoz */
  Motor_setOpMode(Motor_OpModeE);
}

void Motor_setPinGPIO(uint16_t pin)
{
  assert_param(IS_MOTOR_PIN(pin));

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(MOTOR_PORT, &GPIO_InitStruct);
}

void Motor_setPinPWM(uint16_t pin)
{
  assert_param(IS_MOTOR_PIN(pin));

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  uint32_t alternate;

  if (pin == MOTOR_FIN_PIN)
  {
    alternate = GPIO_AF1_TIM2;
  }
  else
  {
    alternate = GPIO_AF2_TIM3;
  }

  GPIO_InitStruct.Pin = pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = alternate;
  HAL_GPIO_Init(MOTOR_PORT, &GPIO_InitStruct);
}

void Motor_setPWMDuty(uint16_t value)
{
  TIM_HandleTypeDef* htim;
  uint32_t channel;

  if (Motor_opMode == Motor_OpModeE || Motor_opMode == Motor_OpModeH)
  {
    htim = &htim2;
    channel = TIM_CHANNEL_1;
  }
  else if (Motor_opMode == Motor_OpModeF || Motor_opMode == Motor_OpModeG)
  {
    htim = &htim3;
    channel = TIM_CHANNEL_1;
  }
  else
  {
    return;
  }

  /* Glitch-mentes kitöltési tényező frissítés a futó PWM csatornán */
  __HAL_TIM_SET_COMPARE(htim, channel, value);
  Motor_PWMDuty = value;
}

void Motor_setPWMDutyPercent(float value)
{
  uint32_t duty;

  if (value >= 0.0f)
  {
    Motor_setDirection(Motor_DIR_FORWARD);
    if (value > 100.0f)
    {
      value = 100.0f;
    }
    duty = (uint32_t)(65535.0f * (value / 100.0f));
  }
  else
  {
    Motor_setDirection(Motor_DIR_REVERSE);
    if (value < -100.0f)
    {
      value = -100.0f;
    }
    duty = (uint32_t)(65535.0f * (-value / 100.0f));
  }

  Motor_setPWMDuty((uint16_t)duty);
}

void Motor_setOpMode(uint8_t mode)
{
  assert_param(IS_MOTOR_OPMODE(mode));
  Motor_opMode = mode;

  switch (Motor_opMode)
  {
    case Motor_OpModeA:
      HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
      HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
      Motor_setPinGPIO(MOTOR_FIN_PIN);
      Motor_setPinGPIO(MOTOR_RIN_PIN);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_RESET);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_RESET);
      HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
      HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
      break;

    case Motor_OpModeB:
      HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
      HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
      Motor_setPinGPIO(MOTOR_FIN_PIN);
      Motor_setPinGPIO(MOTOR_RIN_PIN);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_SET);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_RESET);
      HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
      HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
      break;

    case Motor_OpModeC:
      HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
      HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
      Motor_setPinGPIO(MOTOR_FIN_PIN);
      Motor_setPinGPIO(MOTOR_RIN_PIN);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_RESET);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_SET);
      HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
      HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
      break;

    case Motor_OpModeD:
      HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
      HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
      Motor_setPinGPIO(MOTOR_FIN_PIN);
      Motor_setPinGPIO(MOTOR_RIN_PIN);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_SET);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_SET);
      break;

    case Motor_OpModeE:
      HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
      Motor_setPinPWM(MOTOR_FIN_PIN);
      Motor_setPinGPIO(MOTOR_RIN_PIN);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_RESET);
      __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
      HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
      Motor_PWMDuty = 0;
      HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
      HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
      break;

    case Motor_OpModeF:
      HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
      Motor_setPinGPIO(MOTOR_FIN_PIN);
      Motor_setPinPWM(MOTOR_RIN_PIN);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_RESET);
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
      HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
      Motor_PWMDuty = 0;
      HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
      HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
      break;

    case Motor_OpModeI:
      Motor_setPinGPIO(MOTOR_FIN_PIN);
      Motor_setPinGPIO(MOTOR_RIN_PIN);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_SET);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_RESET);
      break;

    case Motor_OpModeJ:
      Motor_setPinGPIO(MOTOR_FIN_PIN);
      Motor_setPinGPIO(MOTOR_RIN_PIN);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_RESET);
      HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_SET);
      break;

    default:
      break;
  }
}

void Motor_setDirection(uint8_t dir)
{
  assert_param(IS_MOTOR_DIR(dir));

  if (dir == Motor_DIR_FORWARD)
  {
    if (Motor_opMode == Motor_OpModeF)
    {
      uint16_t PWM_temp = Motor_PWMDuty;
      Motor_setOpMode(Motor_OpModeE);
      Motor_setPWMDuty(PWM_temp);
    }
    else if (Motor_opMode == Motor_OpModeJ)
    {
      Motor_setOpMode(Motor_OpModeI);
    }
  }
  else if (dir == Motor_DIR_REVERSE)
  {
    if (Motor_opMode == Motor_OpModeE)
    {
      uint16_t PWM_temp = Motor_PWMDuty;
      Motor_setOpMode(Motor_OpModeF);
      Motor_setPWMDuty(PWM_temp);
    }
    else if (Motor_opMode == Motor_OpModeI)
    {
      Motor_setOpMode(Motor_OpModeJ);
    }
  }
}

void Motor_setVref(int32_t percent)
{
  float value = (float)percent * 40.95f;
  if (value < 0.0f) value = 0.0f;
  if (value > 4095.0f) value = 4095.0f;
  HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, (uint16_t)value);
  HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
}

void updateEncoderPosition(uint8_t phaseA, uint8_t phaseB)
{
  uint8_t s = encoder_state & 3;
  if (phaseA) s |= 4;
  if (phaseB) s |= 8;

  switch (s)
  {
    case 0: case 5: case 10: case 15:
      break;
    case 1: case 7: case 8: case 14:
      encoder_position_act++;
      break;
    case 2: case 4: case 11: case 13:
      encoder_position_act--;
      break;
    default:
      enc_error++;
      break;
  }

  encoder_state = (s >> 2);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == ENC_PHASE_A_Pin || GPIO_Pin == ENC_PHASE_B_Pin)
  {
    updateEncoderPosition(
      HAL_GPIO_ReadPin(ENC_PHASE_A_GPIO_Port, ENC_PHASE_A_Pin),
      HAL_GPIO_ReadPin(ENC_PHASE_B_GPIO_Port, ENC_PHASE_B_Pin)
    );
  }
}

void Motor_UpdateSpeedFromEncoder(TIM_HandleTypeDef *htim)
{
  int32_t position_difference = encoder_position_act - encoder_position_prev;
  encoder_position_prev = encoder_position_act;

  float frequency = (float)SystemCoreClock / ((float)(htim->Init.Period + 1) * (float)(htim->Init.Prescaler + 1));
  float speed = (float)position_difference * frequency;
  speed /= (float)(MOTOR_ENCODER_RESOLUTION * MOTOR_ENCODER_STEPS);

  encoder_speed_rpm = speed * 60.0f;
  output_speed_rpm = encoder_speed_rpm / (float)MOTOR_GEAR_RATIO;
}
