/*
 * pi_controller.c
 */

#include "pi_controller.h"

static float clampf(float val, float min_val, float max_val)
{
  if (val < min_val) return min_val;
  if (val > max_val) return max_val;
  return val;
}

void PI_Init(PI_Controller_t *pi, float kp, float ki, float ts, float out_min, float out_max)
{
  pi->kp = kp;
  pi->ki = ki;
  pi->ts = ts;
  pi->out_min = out_min;
  pi->out_max = out_max;
  pi->integral = 0.0f;
  pi->last_error = 0.0f;
  pi->last_output = 0.0f;
}

void PI_SetParameters(PI_Controller_t *pi, float kp, float ki)
{
  pi->kp = (kp >= 0.0f) ? kp : 0.0f;
  pi->ki = (ki >= 0.0f) ? ki : 0.0f;

  /* Ha az integráló tag nullára van tekerve, nullázzuk az integrátort a tiszta P működéshez */
  if (pi->ki < 0.01f)
  {
    pi->integral = 0.0f;
  }
}

void PI_Reset(PI_Controller_t *pi)
{
  pi->integral = 0.0f;
  pi->last_error = 0.0f;
  pi->last_output = 0.0f;
}

float PI_UpdateCooling(PI_Controller_t *pi, float setpoint, float measured)
{
  /* Hűtés esetén pozitív a hiba, ha a mért hőmérséklet magasabb a referenciánál */
  float error = measured - setpoint;
  float p_term = pi->kp * error;

  float candidate_integral = pi->integral + (pi->ki * error * pi->ts);
  float raw_output = p_term + candidate_integral;

  /* Feltételes integrálás (anti-windup): telítés irányába nem integrálunk tovább */
  if (!((raw_output > pi->out_max && error > 0.0f) ||
        (raw_output < pi->out_min && error < 0.0f)))
  {
    pi->integral = clampf(candidate_integral, pi->out_min, pi->out_max);
  }

  float output = clampf(p_term + pi->integral, pi->out_min, pi->out_max);

  pi->last_error = error;
  pi->last_output = output;

  return output;
}
