#include "ssr_pwm.h"
#include "app_config.h"
#include "tim.h"

static volatile float ssr_duty = 0.0f;
static volatile uint16_t ssr_counter = 0;

void SSR_Init(void)
{
    /* Start TIM6 update interrupt (1kHz) */
    HAL_TIM_Base_Start_IT(&htim6);
}

void SSR_SetDuty(float duty)
{
    if (duty < 0.0f) duty = 0.0f;
    if (duty > 100.0f) duty = 100.0f;
    ssr_duty = duty;
}

float SSR_GetDuty(void)
{
    return ssr_duty;
}

/* Called from TIM6 update interrupt (every 1ms) */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) {
        uint16_t threshold = (uint16_t)(ssr_duty * 10.0f);
        if (ssr_counter < threshold) {
            HAL_GPIO_WritePin(SSR_PORT, SSR_PIN, GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(SSR_PORT, SSR_PIN, GPIO_PIN_RESET);
        }
        ssr_counter++;
        if (ssr_counter >= 1000) {
            ssr_counter = 0;
        }
    }
    /* Call original TIM14 callback for HAL tick */
    if (htim->Instance == TIM14) {
        HAL_IncTick();
    }
}
