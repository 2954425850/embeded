#ifndef __SSR_PWM_H
#define __SSR_PWM_H

#include "main.h"

void SSR_Init(void);
void SSR_SetDuty(float duty);       /* 0.0 ~ 100.0 */
float SSR_GetDuty(void);

#endif /* __SSR_PWM_H */
