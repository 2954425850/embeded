#ifndef __RL_DISTURBANCE_H
#define __RL_DISTURBANCE_H

#include "main.h"

void RL_Init(void);
void RL_Enable(void);
void RL_Disable(void);
uint8_t RL_IsEnabled(void);
uint8_t RL_CheckDisturbance(float error, float error_change, uint8_t mode);
void RL_GetParams(float *sec, float *ki0, float *ti);

#endif /* __RL_DISTURBANCE_H */
