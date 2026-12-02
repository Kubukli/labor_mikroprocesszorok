/*
 * pi_controller.h
 * Diszkrét idejű PI szabályozó hűtési folyamathoz (anti-windup védelemmel).
 */

#ifndef INC_PI_CONTROLLER_H_
#define INC_PI_CONTROLLER_H_

#include <stdint.h>

typedef struct
{
  float kp;           /* Arányos erősítés (PC0 potméterről) */
  float ki;           /* Integráló erősítés [1/s] (PC1 potméterről) */
  float ts;           /* Mintavételi idő [s] (pl. 0.1 s) */
  float out_min;      /* Minimális kimenet [%] (0.0) */
  float out_max;      /* Maximális kimenet [%] (100.0) */
  float integral;     /* Integrátor állapot */
  float last_error;   /* Utolsó hibajel (T_mért - T_ref) */
  float last_output;  /* Utolsó telített kimenet [%] */
} PI_Controller_t;

void PI_Init(PI_Controller_t *pi, float kp, float ki, float ts, float out_min, float out_max);
void PI_SetParameters(PI_Controller_t *pi, float kp, float ki);
void PI_Reset(PI_Controller_t *pi);

/**
  * @brief  Egy PI szabályozási lépés kiszámítása hűtéshez.
  *         Pozitív hiba (T_mért > T_ref) esetén növeli a hűtőmotor PWM jelét.
  * @param  pi: Szabályozó struktúra pointer
  * @param  setpoint: Referencia hőmérséklet [°C]
  * @param  measured: Mért hőmérséklet [°C]
  * @retval Számított PWM kitöltési tényező [out_min .. out_max] %
  */
float PI_UpdateCooling(PI_Controller_t *pi, float setpoint, float measured);

#endif /* INC_PI_CONTROLLER_H_ */
