#ifndef __FUZZY_PID_H
#define __FUZZY_PID_H

#include "main.h"

/* Control mode */
#define FPID_MODE_FAST_STABLE  0
#define FPID_MODE_FAST_HEAT    1

typedef struct {
    float Kp0, Ki0, Kd0;
    float Tp, Ti, Td;
    float Se, Sec, Ngain;
} FuzzyParams_t;

void FuzzyPID_Init(void);
void FuzzyPID_SetMode(uint8_t mode);
uint8_t FuzzyPID_GetMode(void);
float FuzzyPID_Compute(float error, float load_temp);
void FuzzyPID_OverrideParams(float sec, float ki0, float ti);
void FuzzyPID_ResetOverrides(void);

#endif /* __FUZZY_PID_H */
