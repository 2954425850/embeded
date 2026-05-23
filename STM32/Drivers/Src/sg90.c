#include "sg90.h"
#include "app_config.h"
#include "tim.h"

/* SG90: 0.5ms~2.5ms pulse for 0~180 degrees at 50Hz (20ms period) */
/* TIM2 tick = 1MHz, so 1 tick = 1us */
#define SG90_MIN_PULSE   500    /* 0.5ms = 500us */
#define SG90_MAX_PULSE   2500   /* 2.5ms = 2500us */

static volatile uint16_t current_pulse = 1500; /* center */

void SG90_Init(void)
{
    /* Start TIM2 output compare interrupt */
    HAL_TIM_OC_Start_IT(&htim2, TIM_CHANNEL_1);
}

void SG90_SetAngle(float angle)
{
    if (angle < 0.0f) angle = 0.0f;
    if (angle > 180.0f) angle = 180.0f;

    current_pulse = SG90_MIN_PULSE + (uint16_t)((SG90_MAX_PULSE - SG90_MIN_PULSE) * angle / 180.0f);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, current_pulse);
}

/* Called from TIM2 OC interrupt handler */
void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
        /* Software PWM: toggle PE13 */
        static uint8_t state = 0;
        if (!state) {
            /* Rising edge: set pin high, set compare to pulse width */
            HAL_GPIO_WritePin(SG90_PORT, SG90_PIN, GPIO_PIN_SET);
            __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, current_pulse);
            state = 1;
        } else {
            /* Falling edge: set pin low, set compare to end of period */
            HAL_GPIO_WritePin(SG90_PORT, SG90_PIN, GPIO_PIN_RESET);
            __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, TIM2_OC_PERIOD);
            state = 0;
        }
    }
}
