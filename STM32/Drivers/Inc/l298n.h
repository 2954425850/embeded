#ifndef __L298N_H
#define __L298N_H

#include "main.h"

void L298N_Init(void);
void L298N_SetMotorA(float speed);   /* speed: -1.0 to 1.0 */
void L298N_SetMotorB(float speed);   /* speed: -1.0 to 1.0 */
void L298N_Stop(void);
void L298N_TestDiag(void);

#endif /* __L298N_H */
