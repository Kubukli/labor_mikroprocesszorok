/*
 * motor.h
 *
 *  Created on: 2019. nov. 22.
 *      Author: girgaszpeter
 */

#ifndef MOTOR_H_
#define MOTOR_H_

#include "main.h"

#define MOTOR_SUPPLY_VOLTAGE		5.0F
#define MOTOR_KV					3000
/*
 * Konstans az enkóder felbontására. Ez az enkóder pulzusok
 * számát jelenti egy motorfordulat alatt.
 */
#define MOTOR_ENCODER_RESOLUTION	16U

/*
 * Konstans az enkóder kiértékelésére. Az egy enkóder lépés alatt bekövetkező
 * enkóder pulzusok számát jelenti.
 */
#define MOTOR_ENCODER_STEPS			2U

/*
 * Konstans a motor áttételére. A tengely 1 körülfordulása alatt bekövetkező
 * motorfordulatok számát jelenti.
 */
#define MOTOR_GEAR_RATIO			120U

/*
 * A motorvezérlő IC FIN és RIN lábaihoz csatlakoztatott
 * MCU port és kimeneti lábak meghatározására szolgáló konstansok.
 */
#define MOTOR_PORT GPIOA
#define MOTOR_FIN_PIN GPIO_PIN_5
#define MOTOR_RIN_PIN GPIO_PIN_6

/*
 * A motorvezérlő IC üzemmódjait tartalmazó konstansok.
 * Bővebben lásd a BD6211 IC adatlapjában a 10. oldal 4-es táblázatában
 */
#define Motor_OpModeA 0x00 // Készenléti üzemmód
#define Motor_OpModeB 0x01 // Előre üzemmód
#define Motor_OpModeC 0x02 // Hátra üzemmód
#define Motor_OpModeD 0x03 // Fék üzemmód
#define Motor_OpModeE 0x04 // PWM vezérlési üzemmód
#define Motor_OpModeF 0x05 // PWM vezérlési üzemmód
#define Motor_OpModeG 0x06 // PWM vezérlési üzemmód
#define Motor_OpModeH 0x07 // PWM vezérlési üzemmód
#define Motor_OpModeI 0x08 // VREF vezérlési üzemmód
#define Motor_OpModeJ 0x09 // VREF vezérlési üzemmód

/*
 * Konstans a motor forgásának meghatározására.
 */
#define Motor_DIR_FORWARD 0x00
#define Motor_DIR_REVERSE 0x01

/*
 * Aktuális működési módja a motorvezérlő IC-nek.
 * Motor_OpModeX konstansok valamelyike lehet.
 */
uint8_t Motor_opMode;

/*
 * A maximális sebesség szükséges százaléka.
 */
int32_t set_speed_percent;

/*
 * A HMI kapcsolók előző állapota.
 */
uint8_t switch_state_prev;

/*
 * A motor PWM kitöltési tényezője.
 * Ez a változó a motorvezérlő IC üzemmódok közötti
 * váltáskor a kitöltési tényező tárolására szolgál,
 * mivel az üzemmódváltás visszaállítja 0-ra a
 * kitöltési tényezőt. Értéke 0x0000 és 0xFFFF között lehet.
 */
uint16_t Motor_PWMDuty;

/*
 * Az enkóder bemenetek legutóbbi állapota. Erre szükség van
 * az új állapotok kiértékeléséhez a megszakításokban.
 * Értéke a 0b0000, 0b0001, 0b0010, 0b0011 valamelyike lehet.
 * Az LSB tárolja az A fázis értékét, a második bit pedig a B fázisét.
 */
uint8_t encoder_state;

/*
 * Az enkóder aktuális pozíciója.
 */
int32_t encoder_position_act;

/*
 * Az enkóder előző pozíciója.
 */
int32_t encoder_position_prev;

/*
 * Enkóder hibaszámlálója
 */
int32_t enc_error;

/*
 * Enkóder sebessége RPM-ben.
 */
float encoder_speed_rpm;

/*
 * Tengely sebessége RPM-ben.
 */
float output_speed_rpm;

/*
 * @brief Motorvezérlő globális változóinak inicializálása.
 *
 * @param Nincs
 */
void Motor_init(void);

/*
 * @brief Motor üzemmódjának beállítása a HMI kapcsolóknak megfelelően.
 *        Ha változás van, akkor a PWM beállítása 0 lesz.
 *
 * @param set_pwm, aktuális PWM kitöltési tényező
 */
int32_t SetMotorOpMode (int32_t actual_pwm);

/*
 * @brief Adott láb beállítása GPIO lábnak, ha a
 *        felhasználási módban a lábat vagy csak magas
 *        vagy csak alacsony logikai állapotban használjuk.
 *
 * @param A GPIO-nak beállítandó láb
 */
void Motor_setPinGPIO(uint8_t pin);

/*
 * @brief Adott láb alternatív funkciókkal rendelkező
 *        GPIO lábra állítása, amikor a használt felhasználási
 *        módban PWM bemenetként használjuk a lábat.
 *
 * @param Az alternatív funkciókkal bíró GPIO-nak beállítandó láb.
 */
void Motor_setPinPWM(uint8_t pin);

/*
 * @brief Az aktuális PWM kimenet kitöltési tényezőjének állítása.
 *        A használt időzítő (TIM2 vagy TIM3) CCR regiszterének
 *        beállítása a kapott paraméternek megfelelően. Értéke
 *        0x0000 és 0xFFFF között lehet.
 *
 * @param Az új CCR érték.
 */
void Motor_setPWMDuty(uint16_t value);

/*
 * @brief A kitöltési tényező beállítása az aktuális PWM kimenet százalékaként.
 *        A használt időzítő (TIM2 vagy TIM3) CCR regiszterének
 *        beállítása a kapott paraméternek megfelelően.
 *        Az érték -100.0f és 100.0f között lehet.
 *
 * @param A PWM új kitöltési tényezője.
 */
void Motor_setPWMDutyPercent(float value);


/*
 * @brief Motor sebességének beállítása RPM-ben
 *
 * @param Az új motorsebesség RPM-ben
 */
void Motor_setMotorSpeedRPM(float speed);

/*
 * @brief Tengely sebességének beállítása RPM-ben
 *
 * @param Az új tengelysebesség RPM-ben
 */
void Motor_setOutputSpeedRPM(float speed);

/*
 * @brief Motorvezérlő IC működési módjának beállítása.
 *        Lásd a BD6211 IC adatlapjának 10. oldalán a 4. táblázatban.
 *        Értéke a Motor_OpModeX konstansok valamelyike lehet.
 *
 * @param Az új üzemmód
 */
void Motor_setOpMode(uint8_t mode);

/*
 * @brief Motor forgásirányának beállítása.
 * 		  Ez a függvény meg fogja változtatni a motorvezérlő üzemmódját
 * 		  a paraméternek megfelelően ami vagy MOTOR_DIR_FORWARD
 *        vagy MOTOR_DIR_REVERSE lehet.
 *
 * @param Az új forgásirány.
 */
void Motor_setDirection(uint8_t dir);

/*
 * @brief Direkt függvény a motor maximális sebességgel történő
 *        előre forgásának beállítására. Ez a függvény meg fogja
 *        változtatni a működési módot Motor_OpModeB-re.
 */
void Motor_runForward();

/*
 * @brief VREF_M láb DAC értékének beállítása
 *
 * @param A teljes kivezérlési tartomány adott százaléka
 */
void Motor_setVref(int32_t percent);

/*
 * @brief Direkt függvény a motor maximális sebességgel történő
 *        hátrafelé forgásának beállítására. Ez a függvény meg fogja
 *        változtatni a működési módot Motor_OpModeC-re.
 */
void Motor_runReverse();

/*
 * @brief Direkt függvény a motor tétlen állapotba vezérlésére.
 *        Az üzemmódot Motor_OpModeA-ra állítja, tehát mindegyik
 *        kimenet High-Z (nagy impedanciás) módba kerül.
 */
void Motor_stop();

/*
 * @brief Direkt függvény a motor fékező módba állítására.
 *        Az üzemmódot Motor_OpModeD-re állítja, tehát mindegyik
 *        kimenet magas logikai szintre kerül.
 */
void Motor_brake();

/*
 * @brief Direkt függvény a motor maximális fordulatszámmal
 *        történő előre forgására analóg módban. A belső DAC-t 0xFF értékre állítja.
 *
 * @note  A VREF_M és a VREF lábakat csatlakoztatni kell egymáshoz a breadboardon.
 */
void Motor_runForwardAnalog();

/*
 * @brief Direkt függvény a motor maximális fordulatszámmal
 *        történő hátrafelé forgására analóg módban. A belső DAC-t 0xFF értékre állítja.
 *
 * @note  A VREF_M és a VREF lábakat csatlakoztatni kell egymáshoz a breadboardon.
 */
void Motor_runReverseAnalog();

/*
 * @brief Sebesség beállítása analóg módban a paraméternek megfelelően.
 *        Az értéknek 0x0000 és 0x0FFF között kell lenni, mivel ez a DAC bemenete.
 *
 * @param speed	A motor új sebessége.
 */
void Motor_setAnalogSpeed(uint16_t speed);

/*
 * @brief Motor sebességének beállítása analóg módban a megadott százalékra.
 *        Az értéknek 0.0f és 100.0f között kell lennie.
 *
 * @param percent	A motor új sebessége
 */
void Motor_setAnalogSpeedPercent(float percent);

/*
 * @brief Callback függvény az EXTI (külső megszakítás) vonalhoz.
 *        Ez kerül meghívásra, ha változás történik (lefutó vagy felfutó él)
 *        az ENC_PHASE_A vagy az ENC_PHASE_B bemeneteken.
 *
 * @param phaseA	Az ENC_PHASE_A aktuális logikai értéke
 *
 * @param phaseB	AZ ENC_PHASE_B aktuális logikai értéke
 *
 */
void updateEncoderPosition(uint8_t phaseA, uint8_t phaseB);

/*
 * @brief A HAL könyvtár által hívott megszakításkezelő függvény,
 *        amikor változás történik az EXTI5-9 vonalak valamelyikén.
 *
 * @param A GPIO láb, amelyik a megszakítást okozta
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

/*
 * @brief Egy egyszerű arányos szabályozó megvalósítása.
 *        Ez a P-típusú vezérlő a kimeneti tengelyt ugyanabba
 *        a pozícióba forgatja, amelybe a potenciométerek fordul.
 *        Az a potenciométér, amely a fejlesztőpanelhez tartozik
 *        300 fokot fordul, tehát a kimeneti tengely is maximum ennyit fordul.
 *        Az áttétel miatt ez 300*120=36000 = 100 teljes fordulat az
 *        áttétel előtti oldalon, azaz a motorra nézve.
 */
void runProportionalController();

/*
 * @brief Callback függvény a TIM 10 túlcsordulására
 *
 * @param A megszakítást kiváltó időzítő példánya
 *
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim);

#endif /* MOTOR_H_ */
