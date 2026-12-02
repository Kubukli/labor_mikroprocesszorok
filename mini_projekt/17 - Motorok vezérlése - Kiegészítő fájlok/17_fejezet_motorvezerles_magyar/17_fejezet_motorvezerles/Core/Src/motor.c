/*
 * motor.c
 *
 *  Created on: 2019. nov. 22.
 *      Author: girgaszpeter
 */

#include "motor.h"
#include "tim.h"
#include "dac.h"

//#include "hmi.h"

/*
 * Makró annak ellenőrzésére, hogy a kapott paraméter
 * érvényes MCU kimeneti láb-e a motorvezérlő IC-nek.
 */
#define IS_MOTOR_PIN(PIN) (((PIN) == MOTOR_FIN_PIN) || \
						   ((PIN) == MOTOR_RIN_PIN))

/*
 * Makró annak ellenőrzésére, hogy a kapott paraméter
 * érvényes működési módja-e a motorvezérlő IC-nek.
 */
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

/*
 * Makró annak ellenőrzésére, hogy a kapott paraméter
 * érvényes forgásirány-e a motornak.
 */
#define IS_MOTOR_DIR(DIR) (((DIR) == Motor_DIR_FORWARD) || \
						   ((DIR) == Motor_DIR_REVERSE))

/*
 * Inicializálási értékek a motorvezérlő
 * könyvtár globális változóinak.
 */
void Motor_init(void)
{
	Motor_opMode = Motor_OpModeA;
	enc_error = 0;
	switch_state_prev = 0;
	Motor_PWMDuty = 0;
	encoder_state = 0;
	encoder_position_act = 0;
	__HAL_TIM_ENABLE_IT(&htim10, TIM_IT_UPDATE );
}

void Motor_setPinGPIO(uint8_t pin) {
	// Ellenőrzés, hogy a paraméter érvényes láb-e
	assert_param(IS_MOTOR_PIN(pin));

	GPIO_InitTypeDef GPIO_InitStruct = {0};

	// Láb kimeneti GPIO módra állítása
	GPIO_InitStruct.Pin = pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(MOTOR_PORT, &GPIO_InitStruct);
}

void Motor_setPinPWM(uint8_t pin) {
	// Ellenőrzés, hogy a paraméter érvényes láb-en
	assert_param(IS_MOTOR_PIN(pin));

	GPIO_InitTypeDef GPIO_InitStruct = {0};
	uint32_t alternate;

	/*
	 * A PWM kimenet a FIN lábon a TIM2 által kerül generálásra,
	 * a PWM kimenet a RIN lábon a TIM3 által kerül generálásra,
	 * mivel csak ezek az időzítő kimenetek használhatók alternatív
	 * funkcióként ezeken a lábakon. Ez a kódrészlet dönt, hogy
	 * melyik időzítő kimenetét kell a kiválasztott lábhoz csatlakoztatni.
	 */
	if(pin == MOTOR_FIN_PIN) {
		alternate = GPIO_AF1_TIM2;
	} else {
		alternate = GPIO_AF2_TIM3;
	}

	// InitStruct kitöltése és a láb módjának beállítása
	GPIO_InitStruct.Pin = pin;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.Alternate = alternate;
	HAL_GPIO_Init(MOTOR_PORT, &GPIO_InitStruct);
}


void Motor_setPWMDuty(uint16_t value){
	TIM_OC_InitTypeDef sConfigOC = {0};
	TIM_HandleTypeDef* htim;
	uint32_t channel;

	/*
	 * A PWM kimenet a FIN lábon a TIM2 által kerül generálásra,
	 * a PWM kimenet a RIN lábon a TIM3 által kerül generálásra.
	 * Az aktuális működési mód alapján a megfelelő időzítőt kell
	 * az új pulzus periódusra állítani.
	 *
	 * E és H módban a FIN láb van PWM kimenetként használva az MCU-n
	 * (és a motorvezérlő IC bemenetén), F és H módban pedig a RIN
	 * láb a PWM kimenet. Lásd bővebben a BD6211 motorvezérlő IC adatlapjának
	 * a 10. oldalán a 4-es táblázatban.
	 */
	if(Motor_opMode == Motor_OpModeE || Motor_opMode == Motor_OpModeH) {
		htim = &htim2;
		channel = TIM_CHANNEL_1;
	} else if(Motor_opMode == Motor_OpModeF || Motor_opMode == Motor_OpModeG) {
		htim = &htim3;
		channel = TIM_CHANNEL_1;
	} else {
		return;
	}

	// InitStruct kitöltése az időzítőhöz és az új mód beállítása
	sConfigOC.OCMode = TIM_OCMODE_PWM1;
	sConfigOC.Pulse = value;
	sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
	sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
	if (HAL_TIM_PWM_ConfigChannel(htim, &sConfigOC, channel) != HAL_OK) {
		Error_Handler();
	}

	// PWM generálás kezdete
	HAL_TIM_PWM_Start(htim, channel);
	/*
	 * Az új PWM kitöltési tényező eltárolása globális változóba
	 * annak esetére, ha megváltozik a működési mód
	 */
	Motor_PWMDuty = value;
}

void Motor_setPWMDutyPercent(float value) {
	uint32_t duty;

	/*
	 * Capture-compare regiszter új értékének számítása.
	 * Mindegyik időzítő CC regisztere 16 bites, tehát az értéknek
	 * 0x0000 (0) és 0xFFFF (65565) között kell lennie.
	 * A 0 jelenti a 0%-os, míg a 65565 a 100%-os kitöltési tényezőt.
	 */

	if(value > 0)
	{
		Motor_setDirection(Motor_DIR_FORWARD);
		if(value > 100)
		{
			value = 100;
		}
		duty = 65535 * (value/100);
	}
	else
	{
		Motor_setDirection(Motor_DIR_REVERSE);
		if(value < -100)
		{
			value = -100;
		}
		duty = 65535 * (-value/100);
	}



	Motor_setPWMDuty(duty);
}

int32_t SetMotorOpMode (int32_t actual_pwm) {
	uint8_t switch_state = 0;
	switch_state |= HAL_GPIO_ReadPin(HMI_SW_1_GPIO_Port, HMI_SW_1_Pin);
	switch_state |= HAL_GPIO_ReadPin(HMI_SW_2_GPIO_Port, HMI_SW_2_Pin) << 1;
	switch_state |= HAL_GPIO_ReadPin(HMI_SW_3_GPIO_Port, HMI_SW_3_Pin) << 2;
	switch_state |= HAL_GPIO_ReadPin(HMI_SW_4_GPIO_Port, HMI_SW_4_Pin) << 3;

	if (switch_state_prev == switch_state) {
		return actual_pwm;
	}
	switch (switch_state) {

	case 0:
		Motor_opMode = Motor_OpModeA;
		break;

	case 1:
		Motor_opMode = Motor_OpModeB;
		break;

	case 2:
		Motor_opMode = Motor_OpModeC;
		break;

	case 4:
		Motor_opMode = Motor_OpModeE;
		break;

	case 8:
		Motor_opMode = Motor_OpModeI;
		break;

	default:
		Motor_opMode = Motor_OpModeA;
		break;
	}

	switch_state_prev = switch_state;
	Motor_setOpMode(Motor_opMode);
	return 0;
}

void Motor_setOpMode(uint8_t mode) {
	// Ellenőzés, hogy a kapott üzemmód érvényes-e
	assert_param(IS_MOTOR_OPMODE(mode));

	// Globális változó beállítása az aktuális üzemmódnak megfelelően
	Motor_opMode = mode;

	switch(Motor_opMode) {
		/*
		 * Ha az új üzemmód az A, akkor mind a FIN és a RIN lábak logikai
		 * lábak alacsony logikai értékkel.
		 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
		 */
		case Motor_OpModeA:
			Motor_setPinGPIO(MOTOR_FIN_PIN);
			Motor_setPinGPIO(MOTOR_RIN_PIN);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_RESET);
			HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 0);
			HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
			break;
		/*
		 * Ha az új üzemmód az B, akkor mind a FIN és a RIN lábak logikai
		 * lábak, a FIN magas, míg a RIN alacsony logikai értékkel.
		 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
		 */
		case Motor_OpModeB:
			Motor_setPinGPIO(MOTOR_FIN_PIN);
			Motor_setPinGPIO(MOTOR_RIN_PIN);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_SET);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_RESET);
			HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
			HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
			break;
		/*
		 * Ha az új üzemmód az C, akkor mind a FIN és a RIN lábak logikai
		 * lábak, a FIN alacsony, míg a RIN magas logikai értékkel.
		 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
		 */
		case Motor_OpModeC:
			Motor_setPinGPIO(MOTOR_FIN_PIN);
			Motor_setPinGPIO(MOTOR_RIN_PIN);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_SET);
			HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
			HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
			break;
		/*
		 * Ha az új üzemmód az D, akkor mind a FIN és a RIN lábak logikai
		 * lábak, magas logikai értékkel.
		 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
		 */
		case Motor_OpModeD:
			Motor_setPinGPIO(MOTOR_FIN_PIN);
			Motor_setPinGPIO(MOTOR_RIN_PIN);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_SET);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_SET);
			break;
		/*
		 * Ha az új üzemmód az E, akkor a FIN láb PWM kimenet,
		 * a RIN pedig logikai láb alacsony értékkel.
		 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
		 *
		 * A motor meg fog állni a módbeállítást követően, mivel a PWM
		 * kitöltési tényezője 0% lesz.
		 */
		case Motor_OpModeE:
			Motor_setPinPWM(MOTOR_FIN_PIN);
			Motor_setPinGPIO(MOTOR_RIN_PIN);
			Motor_setPWMDuty(0);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_RESET);
			HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
			HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
			break;
		/*
		 * Ha az új üzemmód az F, akkor a FIN láb logikai kimenet alacsony értékkel,
		 * a RIN pedig PWM kimenet alacsony logikai értékkel.
		 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
		 *
		 * A motor meg fog állni a módbeállítást követően, mivel a PWM
		 * kitöltési tényezője 0% lesz.
		 */
		case Motor_OpModeF:
			Motor_setPinGPIO(MOTOR_FIN_PIN);
			Motor_setPinPWM(MOTOR_RIN_PIN);
			Motor_setPWMDuty(0);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_RESET);
			HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 4095);
			HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
			break;

		/*
		 * Ha az új üzemmód I, akkor mind a FIN és a RIN lábak logikai kimenetek,
		 * a FIN magas, míg a RIN alapcsony értékű.
		 * A motor fordulatszámát a motorvezérlő IC VREF lábára kapcsolt 0-5V-os
		 * feszültség fogja vezérelni, amely szintén a kártya tüskesoros kimenetén található.
		 *
		 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
		 *
		 * Vedd figyelembe, hogy a VREF bemenetre 0-5V-os feszültséget kell csatlakoztatni.
		 * Ez lehet az MCU DAC-ja által generált VREF_M feszültség, vagy bármilyen más feszültség bemenet.
		 */
		case Motor_OpModeI:
			Motor_setPinGPIO(MOTOR_FIN_PIN);
			Motor_setPinGPIO(MOTOR_RIN_PIN);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_SET);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_RESET);
			break;
		/*
		 * Ha az új üzemmód J, akkor mind a FIN és a RIN lábak logikai kimenetek,
		 * a FIN alacsony, míg a RIN magas értékű.
		 * A motor fordulatszámát a motorvezérlő IC VREF lábára kapcsolt 0-5V-os
		 * feszültség fogja vezérelni, amely szintén a kártya tüskesoros kimenetén található.
		 *
		 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
		 *
		 * Vedd figyelembe, hogy a VREF bemenetre 0-5V-os feszültséget kell csatlakoztatni.
		 * Ez lehet az MCU DAC-ja által generált VREF_M feszültség, vagy bármilyen más feszültség bemenet.
		 */
		case Motor_OpModeJ:
			Motor_setPinGPIO(MOTOR_FIN_PIN);
			Motor_setPinGPIO(MOTOR_RIN_PIN);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_FIN_PIN, GPIO_PIN_RESET);
			HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_RIN_PIN, GPIO_PIN_SET);
			break;
	}
}


void Motor_setDirection(uint8_t dir) {
	// Ellenőrzés, hogy a kapott paraméter érvényes forgásirány-e
	assert_param(IS_MOTOR_DIR(dir));

	/*
	 * A forgásirány megváltoztatására csak akkor van szükség,
	 * ha a motor jelenleg nem a megadott irányba forog. A forgásirány
	 * megváltoztatásához meg kell változtatani a motorvezérlő IC
	 * működési módját megtartva a PWM értéket és a GPIO lábak állapotát.
	 *
	 * Lásd a BD6211 IC adatlapjának 10. oldalán a 4-es táblázatban.
	 */
	if(dir == Motor_DIR_FORWARD) {
		if(Motor_opMode == Motor_OpModeF) {
			uint16_t PWM_temp = Motor_PWMDuty;
			Motor_setOpMode(Motor_OpModeE);
			Motor_setPWMDuty(PWM_temp);
		}
		if(Motor_opMode == Motor_OpModeJ) {
			Motor_setOpMode(Motor_OpModeI);
		}
	}
	if(dir == Motor_DIR_REVERSE) {
		if(Motor_opMode == Motor_OpModeE) {
			uint16_t PWM_temp = Motor_PWMDuty;
			Motor_setOpMode(Motor_OpModeF);
			Motor_setPWMDuty(PWM_temp);
		}
		if(Motor_opMode == Motor_OpModeI) {
			Motor_setOpMode(Motor_OpModeJ);
		}
	}
}

void Motor_setVref(int32_t percent) {
	float value = 0.0;
	uint16_t value_uint = 0;
	value = percent * 40.95; //40.95 = (4095 / 100)
	HAL_DAC_SetValue(&hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, (uint16_t) value);
	HAL_DAC_Start(&hdac, DAC_CHANNEL_1);
}

void updateEncoderPosition(uint8_t phaseA, uint8_t phaseB) {
	/*
	 * A legutolsó enkóder állapot másolása az ideiglenes
	 * változóba, csak az utolsó 2 bit megtartása.
	 */
	uint8_t s = encoder_state & 3;

	/*
	 * Az új enkóder fázisok belerakása az ideiglenes változókba
	 */
	if (phaseA) s |= 4;
	if (phaseB) s |= 8;

	/*
	 * Az s változó tartalmazza a legutóbbi és
	 * az új állapotát az enkóder csatornának állapotának.
	 *
	 * Eset   Új B   Új A	 Legutóbbi B   Legutóbbi A
	 * 0:       0      0     	 0     			0
	 * 1:       0      0    	 0     			1
	 * 2:       0      0      	 1     			0
	 * 3:       0      0     	 1      		1
	 * 4:       0      1     	 0     			0
	 * 5:       0      1     	 0    			1
	 * 6:       0      1     	 1      		0
	 * 7:       0      1     	 1      		1
	 * 8:       1      0     	 0      		0
	 * 9:       1      0     	 0      		1
	 * 10:      1      0     	 1      		0
	 * 11:      1      0     	 1      		1
	 * 12:      1      1     	 0      		0
	 * 13:      1      1     	 0      		1
	 * 14:      1      1     	 1      		0
	 * 15:      1      1     	 1      		1
	 *
	 */
	switch (s) {
		/*
		 * Ha az új érték megegyezik a korábbival, akkor semmi sem változott.
		 */
		case 0: case 5: case 10: case 15:
			break;
		/*
		 * Ha az A csatornán lefutó él van, amíg a B alacsony,
		 * vagy a B csatornán lefutó él van, amíg az A magas,
		 * vagy az A csatornán felfutó él van, amíg a B magas,
		 * vagy a B csatornán felfutó él van, amíg az A alacsony,
		 * akkor az enkóder pozitív irányba fordult, ezért az
		 * encoder_position változó értékét növelni kell.
		 */
		case 1: case 7: case 8: case 14:
			encoder_position_act++; break;
		/*
		 * Ha az A csatornán felfutó él van, amíg a B alacsony,
		 * vagy a B csatornán felfutó él van, amíg az A magas,
		 * vagy az A csatornán lefutó él van, amíg a B magas,
		 * vagy a B csatornán lefutó él van, amíg az A alacsony,
		 * akkor az enkóder negatív irányba fordult, ezért az
		 * encoder_position változó értékét csökkenteni kell.
		 */
		case 2: case 4: case 11: case 13:
			encoder_position_act--; break;
		/*
		 * Ha mind az A és a B csatornák értéke egy lépésben megváltozik,
		 * akkor minimum egy élváltás kimaradt. Az hiba számlálót
		 * szükséges növelni ilyen esetben.
		 */
		default:
			enc_error++; break;
	}
	/*
	 * Az enkóder csatornál értékét az encoder_state globális
	 * változóba helyezi a következő kiértékeléséig ennek a
	 * megszakítás kezelő rutinnak.
	 */
	encoder_state = (s >> 2);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	/*
	 * Ellenőrzés, hogy a megszakításkérés az enkóder lábak
	 * valamelyikétől érkezett-e.
	 */
    if ( GPIO_Pin == ENC_PHASE_A_Pin || GPIO_Pin == ENC_PHASE_B_Pin)
    {
    	// Ha igen, akkor végre kell hajtani az encoder_state frissítő függvényt.
    	updateEncoderPosition(
    		HAL_GPIO_ReadPin(ENC_PHASE_A_GPIO_Port, ENC_PHASE_A_Pin),
    		HAL_GPIO_ReadPin(ENC_PHASE_B_GPIO_Port, ENC_PHASE_B_Pin)
    	);
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim){
	if(htim == &htim10)
	{
		/* Enkóder pozíció változásának kiszámítása */
		int32_t position_difference = encoder_position_act - encoder_position_prev;
		encoder_position_prev = encoder_position_act;

		float frequency = (float) SystemCoreClock / ((float) (htim->Init.Period + 1) * (float) (htim->Init.Prescaler + 1));
		float speed = (float) position_difference * frequency;
		speed /= MOTOR_ENCODER_RESOLUTION * MOTOR_ENCODER_STEPS;

		encoder_speed_rpm = speed * 60;
		output_speed_rpm = encoder_speed_rpm / MOTOR_GEAR_RATIO;

		/*
		 * Újra engedélyezzük a megszakításokat miután végrehajtottuk a szabályozást.
		 */
		HAL_TIM_Base_Start_IT(htim);
	}
}
