#include "l298n.h"
#include "app_config.h"
#include "tim.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

void L298N_Init(void)
{
    /* Start TIM3 PWM on CH3 (ENA) and CH4 (ENB) */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);

    /* Set initial direction: both motors stopped */
    L298N_Stop();
}

static void L298N_SetMotor(float speed, GPIO_TypeDef *in_port, uint16_t in_pin,
                           GPIO_TypeDef *in2_port, uint16_t in2_pin, uint32_t channel)
{
    if (speed > 1.0f) speed = 1.0f;
    if (speed < -1.0f) speed = -1.0f;

    uint16_t pulse = (uint16_t)(fabsf(speed) * (TIM3_PWM_PERIOD + 1));

    if (speed >= 0) {
        HAL_GPIO_WritePin(in_port, in_pin, GPIO_PIN_SET);
        HAL_GPIO_WritePin(in2_port, in2_pin, GPIO_PIN_RESET);
    } else {
        HAL_GPIO_WritePin(in_port, in_pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(in2_port, in2_pin, GPIO_PIN_SET);
    }
    /* Direct register write (HAL macro unreliable on this chip) */
    if (channel == TIM_CHANNEL_3)
        htim3.Instance->CCR3 = pulse;
    else
        htim3.Instance->CCR4 = pulse;
}

void L298N_SetMotorA(float speed)
{
    L298N_SetMotor(speed, L298N_IN1_PORT, L298N_IN1_PIN,
                   L298N_IN2_PORT, L298N_IN2_PIN, TIM_CHANNEL_3);
}

void L298N_SetMotorB(float speed)
{
    L298N_SetMotor(speed, L298N_IN3_PORT, L298N_IN3_PIN,
                   L298N_IN4_PORT, L298N_IN4_PIN, TIM_CHANNEL_4);
}

void L298N_Stop(void)
{
    htim3.Instance->CCR3 = 0;
    htim3.Instance->CCR4 = 0;
    HAL_GPIO_WritePin(L298N_IN1_PORT, L298N_IN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(L298N_IN2_PORT, L298N_IN2_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(L298N_IN3_PORT, L298N_IN3_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(L298N_IN4_PORT, L298N_IN4_PIN, GPIO_PIN_RESET);
}

/**
 * @brief Diagnostic: force 50% PWM on both channels and set direction.
 *        Call this to verify TIM3 output and GPIO are working.
 *        Motor A: PG0=HIGH, PG1=LOW, PB0 50% PWM
 *        Motor B: PG2=HIGH, PG3=LOW, PB1 50% PWM
 */
void L298N_TestDiag(void)
{
    char buf[128];

    /* Check TIM3 state */
    snprintf(buf, sizeof(buf), "[DIAG] TIM3 CR1=0x%04X CCR3=%lu CCR4=%lu ARR=%lu\r\n",
             (unsigned)htim3.Instance->CR1,
             (unsigned long)htim3.Instance->CCR3,
             (unsigned long)htim3.Instance->CCR4,
             (unsigned long)htim3.Instance->ARR);
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);

    /* Check GPIOG state */
    snprintf(buf, sizeof(buf), "[DIAG] GPIOG IDR=0x%04X (PG0-3: %d%d%d%d)\r\n",
             (unsigned)GPIOG->IDR,
             HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_0),
             HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_1),
             HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_2),
             HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_3));
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);

    /* Force Motor A: forward 50% */
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_0, GPIO_PIN_SET);    /* IN1 HIGH */
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_1, GPIO_PIN_RESET);  /* IN2 LOW */
    htim3.Instance->CCR3 = 2100;  /* 50% of 4200 */

    /* Force Motor B: forward 50% */
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_2, GPIO_PIN_SET);    /* IN3 HIGH */
    HAL_GPIO_WritePin(GPIOG, GPIO_PIN_3, GPIO_PIN_RESET);  /* IN4 LOW */
    htim3.Instance->CCR4 = 2100;  /* 50% of 4200 */

    /* Verify after setting */
    snprintf(buf, sizeof(buf), "[DIAG] AFTER: CCR3=%lu CCR4=%lu PG_IDR=0x%04X\r\n",
             (unsigned long)htim3.Instance->CCR3,
             (unsigned long)htim3.Instance->CCR4,
             (unsigned)GPIOG->IDR);
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);
}
