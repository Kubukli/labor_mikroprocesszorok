#include "i2c.h"
#include "light_sensor.h"

// A fénymérő címét ezzel a konstanssal tudjuk definiálni.
// Így csak egy helyen kell átírni, ha változtatnánk a bekötésünkön.
const uint8_t LIGHT_SENSOR_ADDRESS = ADDR_SEL_FLOATS;

// A CONTROL regiszterbe az adatlap szerint a 0x03 értéket kell írni ahhoz, hogy elindítsuk a fénymérést.
const uint8_t POWER_ON = 0x03;

// A light_sensor.h fájlban ismertetett módok közül ez a függvény fogja az írási szekvenciát bemutatni.
HAL_StatusTypeDef Light_Sensor_Power_On_Simple()
{
	uint8_t bytes_to_send[2] = { CONTROL, POWER_ON };	// küldeni kívánt adatok megadása
	HAL_StatusTypeDef write_status = HAL_I2C_Master_Transmit(&hi2c1, LIGHT_SENSOR_ADDRESS, &bytes_to_send[0], 2, 100); 	// adatküldés
	//az adatküldés sikerességének megfelelő visszatérés
	return write_status;
}

// A light_sensor.h fájlban ismertetett módok közül ez a függvény fogja elrejteni az írási szekvenciát.
HAL_StatusTypeDef Light_Sensor_Power_On_Memory()
{
	uint8_t control_reg_content = POWER_ON;			// regiszterbe betölteni kívánt adat
	// regiszter írás
	HAL_StatusTypeDef write_status = HAL_I2C_Mem_Write(&hi2c1,
			LIGHT_SENSOR_ADDRESS, CONTROL, I2C_MEMADD_SIZE_8BIT,
			&control_reg_content, 1, 100);
	//az adatküldés sikerességének megfelelő visszatérés
	return write_status;
}

// A light_sensor.h fájlban deklarált függvény implementációja.
// Paraméterként megkapott módon fogja végrehajtani a CONTROL regiszterbe való POWER_ON érték írását.
void Light_Sensor_Power_On(enum I2C_USAGE_MODE mode)
{
	HAL_StatusTypeDef write_status = HAL_ERROR;

	switch (mode)
	{
	case SIMPLE_MODE:
		write_status = Light_Sensor_Power_On_Simple();
		break;
	case MEMORY_MODE:
		write_status = Light_Sensor_Power_On_Memory();
		break;
	}
	// Hibakezelés, ha nem sikeres az érték írás
	if (write_status != HAL_OK)
	{
		Error_Handler();
	}
}

// A light_sensor.h fájlban ismertetett módok közül ez a függvény fogja bemutatni a több bájtos olvasási szekvenciát.
HAL_StatusTypeDef Light_Sensor_Read_Value_Simple(uint16_t *output_value)
{
	uint8_t byte_to_send = { DATA0LOW };		// küldeni kívánt adat, jelen esetben az olvasni kívánt regiszter
	HAL_StatusTypeDef write_status = HAL_ERROR;
	write_status = HAL_I2C_Master_Transmit(&hi2c1, LIGHT_SENSOR_ADDRESS, &byte_to_send, 1, 100);	//adatküldés

	//az adatküldés sikerességének megfelelő visszatérés
	if(write_status != HAL_OK) {
		return write_status;
	}

	uint8_t register_content[2] = { 0 };		// tömb létrehozása a kiolvasandó adatoknak
	HAL_StatusTypeDef read_status = HAL_I2C_Master_Receive(&hi2c1, LIGHT_SENSOR_ADDRESS, &register_content[0], 2, 100);		//adat fogadás

	*output_value = register_content[1] << 8 | register_content[0];		//tömb értékeinek összeadása egy változóba

	return read_status;
}

// A light_sensor.h fájlban ismertetett módok közül ez a függvény fogja elrejteni a több bájtos olvasási szekvenciát.
HAL_StatusTypeDef Light_Sensor_Read_Value_Memory(uint16_t *output_value)
{
	uint8_t register_content[2] = { 0 };		// tömb létrehozása a kiolvasandó adatoknak

	// memória olvasás a megadott DATA0LOW címről
	HAL_StatusTypeDef read_status = HAL_I2C_Mem_Read(&hi2c1,
			LIGHT_SENSOR_ADDRESS, DATA0LOW, I2C_MEMADD_SIZE_8BIT,
			&register_content[0], 2, 100);

	*output_value = register_content[1] << 8 | register_content[0];		//tömb értékeinek összeadása egy változóba

	return read_status;
}

// A light_sensor.h fájlban deklarált függvény implementációja.
// Paraméterként megkapott módon fogja végrehajtani a DATA0LOW és DATA0HIGH regiszterekből való több bájtos olvasást.
uint16_t Light_Sensor_Read_Value(enum I2C_USAGE_MODE mode)
{
	HAL_StatusTypeDef read_status = HAL_ERROR;

	uint16_t light_sensor_value = 0;
	switch (mode)
	{
	case SIMPLE_MODE:
		read_status = Light_Sensor_Read_Value_Simple(&light_sensor_value);
		break;
	case MEMORY_MODE:
		read_status = Light_Sensor_Read_Value_Memory(&light_sensor_value);
		break;
	}
	// Hibakezelés, ha nem sikeres az olvasás
	if (read_status != HAL_OK)
	{
		Error_Handler();
	}

	return light_sensor_value;
}
