#ifndef INC_LIGHT_SENSOR_H_
#define INC_LIGHT_SENSOR_H_

// A fénymérő regiszterei.
// A szenzor adatlapja szerint a regiszter címéhez hozzá kell "vagyolni" 0x80-at.
// Példa:
//    DATA0LOW regiszter adatlap szerinti címe: 0x0A
//    A ténylegesen írandó cím: 0x0A | 0x80, tehát 0x8A
enum I2C_LIGHT_SENSOR_REGISTERS
{
	CONTROL = 0x80,
	TIMING,
	THRESHLOWLOW,
	THRESHLOWHIGH,
	THRESHHIGHLOW,
	THRESHHIGHHIGH,
	INTERRUPT,
	ID = 0x8A,
	DATA0LOW = 0x8C,
	DATA0HIGH,
	DATA1LOW,
	DATA1HIGH
};

// A fénymérő lehetséges címei az ADDRSEL láb függvényében.
// A HAL library úgy várja el a címet, hogy a bájt "tetején" helyezkedik el.
// Ehhez el kell tolni a 7 bites címet balra 1 bittel.
// Példa:
//    A szenzor adatlapja szerint, ha a lábat a földre kötjük a 7 bites címe: 0b00101001
//    A ténylegesen felhasználandó cím: 0b00101001 << 1, tehát 0b01010010
enum I2C_LIGHT_SENSOR_ADDRESS
{
	ADDR_SEL_ON_GROUND = 0x52,
	ADDR_SEL_FLOATS = 0x72,
	ADDR_SEL_ON_VDD = 0x92,
};

// A példakódban két módon fogjuk használni a HAL library-t.
// A SIMPLE_MODE azt fogja megmutatni, hogyan kell a fejezetben megismert szekvenciát kódként megfogalmazni.
// A MEMORY_MODE segítségével el tudjuk fedni a szekvenciát, rövidebb kódot tudunk írni és a kód olvashatósága is javul.
enum I2C_USAGE_MODE
{
	SIMPLE_MODE,
	MEMORY_MODE
};

// Ezt a két függvényt tudjuk használni a fénymérő bekapcsolására és az ADC0 csatornájának az olvasására.
// A függvények paraméterként kapják meg azt, hogy az előbbi két használati mód közül hogyan végezzék el a műveletet.
void Light_Sensor_Power_On(enum I2C_USAGE_MODE mode);
uint16_t Light_Sensor_Read_Value(enum I2C_USAGE_MODE mode);

#endif /* INC_LIGHT_SENSOR_H_ */
