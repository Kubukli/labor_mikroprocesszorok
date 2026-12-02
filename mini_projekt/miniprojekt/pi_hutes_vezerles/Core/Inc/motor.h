/*
 * motor.h
 *
 *  A 17_fejezet_motorvezerles könyvtár alapján modularizálva (PWM hűtésvezérléshez).
 */

#ifndef MOTOR_H_
#define MOTOR_H_

#include "main.h"

#define MOTOR_SUPPLY_VOLTAGE        5.0F
#define MOTOR_KV                    3000
#define MOTOR_ENCODER_RESOLUTION    16U
#define MOTOR_ENCODER_STEPS         2U
#define MOTOR_GEAR_RATIO            120U

/* A motorvezérlő IC FIN és RIN lábai */
#define MOTOR_PORT                  GPIOA
#define MOTOR_FIN_PIN               GPIO_PIN_5
#define MOTOR_RIN_PIN               GPIO_PIN_6

/* A BD6211F motorvezérlő IC üzemmódjai */
#define Motor_OpModeA 0x00 // Készenléti üzemmód
#define Motor_OpModeB 0x01 // Előre üzemmód
#define Motor_OpModeC 0x02 // Hátra üzemmód
#define Motor_OpModeD 0x03 // Fék üzemmód
#define Motor_OpModeE 0x04 // Előre forgás PWM-mel (FIN=PWM, RIN=0)
#define Motor_OpModeF 0x05 // Hátra forgás PWM-mel (FIN=0, RIN=PWM)
#define Motor_OpModeG 0x06
#define Motor_OpModeH 0x07
#define Motor_OpModeI 0x08 // VREF analóg előre
#define Motor_OpModeJ 0x09 // VREF analóg hátra

#define Motor_DIR_FORWARD 0x00
#define Motor_DIR_REVERSE 0x01

extern uint8_t Motor_opMode;
extern uint16_t Motor_PWMDuty;
extern uint8_t encoder_state;
extern volatile int32_t encoder_position_act;
extern int32_t encoder_position_prev;
extern volatile int32_t enc_error;
extern float encoder_speed_rpm;
extern float output_speed_rpm;

void Motor_init(void);
void Motor_setPinGPIO(uint16_t pin);
void Motor_setPinPWM(uint16_t pin);
void Motor_setPWMDuty(uint16_t value);
void Motor_setPWMDutyPercent(float value);
void Motor_setOpMode(uint8_t mode);
void Motor_setDirection(uint8_t dir);
void Motor_setVref(int32_t percent);
void updateEncoderPosition(uint8_t phaseA, uint8_t phaseB);
void Motor_UpdateSpeedFromEncoder(TIM_HandleTypeDef *htim);

#endif /* MOTOR_H_ */
