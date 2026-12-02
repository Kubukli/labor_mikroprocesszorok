#ifndef _THERMISTOR_MISC_H
#define _THERMISTOR_MISC_H

#include <stdint.h>

/**
  * @brief  NTC termisztor hőmérsékletének számítása a 12 bites ADC értékből (14. fejezet alapján).
  * @param  conversion_result: 12 bites ADC érték (0..4095)
  * @retval Számított hőmérséklet Celsius-fokban
  */
float CalculateTemperature(uint32_t conversion_result);

#endif /* _THERMISTOR_MISC_H */
