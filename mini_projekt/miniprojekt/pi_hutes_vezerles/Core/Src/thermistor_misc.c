/*
 * thermistor_misc.c
 * A 14_fejezet_kalibralas_peldakod alapján (tartalék analóg NTC szenzor kiértékelése PA1 lábon).
 */

#include "thermistor_misc.h"
#include <math.h>
#include <float.h>

static float CalculateImpedance(uint32_t conversion_result)
{
  const float VDD = 3.3f;
  const float REFERENCE_IMPEDANCE = 10000.0f;

  float input_voltage = VDD * (float)conversion_result / 4095.0f;

  if (input_voltage <= 0.001f)
  {
    return FLT_MAX;
  }

  return (VDD / input_voltage - 1.0f) * REFERENCE_IMPEDANCE;
}

float CalculateTemperature(uint32_t conversion_result)
{
  const float ZERO_IN_KELVIN = 273.15f;
  const float A = 1.135824991E-3f;
  const float B = 2.328905183E-4f;
  const float C = 0.9367585770E-7f;

  float thermistor_impedance = CalculateImpedance(conversion_result);
  if (thermistor_impedance <= 0.0f)
  {
    return 0.0f;
  }

  float ln_r = logf(thermistor_impedance);
  float reciprocal_temp = A + B * ln_r + C * ln_r * ln_r * ln_r;
  float temp = 1.0f / reciprocal_temp;

  return (temp - ZERO_IN_KELVIN);
}
