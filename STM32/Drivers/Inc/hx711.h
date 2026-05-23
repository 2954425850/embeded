#ifndef __HX711_H
#define __HX711_H

#include "main.h"

void HX711_Init(void);
int32_t HX711_ReadRaw(void);
float HX711_ReadWeight(void);
void HX711_Tare(void);
void HX711_SetScale(float s);  /* 标定时设置比例系数 */

#endif /* __HX711_H */
