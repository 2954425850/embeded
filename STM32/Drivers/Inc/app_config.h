#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

#include "main.h"
#include "cmsis_os.h"
#include "comm_protocol.h"

/* ---- Pin Definitions ---- */
/* MAX31865 (SPI1) */
#define MAX31865_CS_PORT    GPIOA
#define MAX31865_CS_PIN     GPIO_PIN_4

/* HX711 */
#define HX711_SCK_PORT      GPIOF
#define HX711_SCK_PIN       GPIO_PIN_14
#define HX711_DT_PORT       GPIOF
#define HX711_DT_PIN        GPIO_PIN_13

/* L298N Motor Driver */
#define L298N_ENA_PORT      GPIOB   /* TIM3_CH3 */
#define L298N_ENA_PIN       GPIO_PIN_0
#define L298N_ENB_PORT      GPIOB   /* TIM3_CH4 */
#define L298N_ENB_PIN       GPIO_PIN_1
#define L298N_IN1_PORT      GPIOG
#define L298N_IN1_PIN       GPIO_PIN_0
#define L298N_IN2_PORT      GPIOG
#define L298N_IN2_PIN       GPIO_PIN_1
#define L298N_IN3_PORT      GPIOG
#define L298N_IN3_PIN       GPIO_PIN_2
#define L298N_IN4_PORT      GPIOG
#define L298N_IN4_PIN       GPIO_PIN_3

/* SSR Relay */
#define SSR_PORT            GPIOF
#define SSR_PIN             GPIO_PIN_15

/* SG90 Servo */
#define SG90_PORT           GPIOE
#define SG90_PIN            GPIO_PIN_13

/* Water Pump Relay */
#define PUMP_PORT           GPIOE
#define PUMP_PIN            GPIO_PIN_14

/* LCD (SPI3) */
#define LCD_CS_PORT         GPIOD
#define LCD_CS_PIN          GPIO_PIN_11
#define LCD_DC_PORT         GPIOD
#define LCD_DC_PIN          GPIO_PIN_12
#define LCD_BL_PORT         GPIOD
#define LCD_BL_PIN          GPIO_PIN_13

/* Button */
#define BTN_PORT            GPIOA
#define BTN_PIN             GPIO_PIN_15

/* ---- ADC Channel Mapping ---- */
#define ADC_CH_WATERLEVEL   3   /* PA3, Rank 1 */
#define ADC_CH_GAS          14  /* PC4, Rank 2 */
#define ADC_NUM_CHANNELS    2

/* ---- Timer Config ---- */
#define TIM3_PWM_PERIOD     4199    /* 20kHz */
#define TIM2_OC_PERIOD      19999   /* 50Hz servo */
#define TIM6_PERIOD         999     /* 1s SSR cycle */

/* ---- MAX31865 Config ---- */
#define MAX31865_REG_CONFIG     0x00
#define MAX31865_REG_RTD_MSB    0x01
#define MAX31865_REG_RTD_LSB    0x02
#define MAX31865_REG_HFT_MSB    0x03
#define MAX31865_REG_HFT_LSB    0x04
#define MAX31865_REG_LFT_MSB    0x05
#define MAX31865_REG_LFT_LSB    0x06
#define MAX31865_REG_FAULT_STAT 0x07

/* Config register bits */
#define MAX31865_CFG_50HZ       0x01    /* 50Hz notch filter */
#define MAX31865_CFG_3WIRE      0x10    /* 3-wire RTD */
#define MAX31865_CFG_CONTINUOUS 0x40    /* continuous conversion */
#define MAX31865_CFG_FAULTCLR   0x02    /* clear fault status */
#define MAX31865_CFG_BIAS       0x80    /* Vbias on */

/* ---- Actuator Command Structure ---- */
typedef struct {
    uint8_t id;         /* actuator ID */
    float param;        /* parameter (speed, angle, etc.) */
    uint8_t reserved[3]; /* padding to 8 bytes */
} ActuatorCmd_t;

/* Actuator IDs */
#define ACT_ID_MOTOR_A   1
#define ACT_ID_MOTOR_B   2
#define ACT_ID_SG90      4

/* ---- Control Mode ---- */
#define MODE_FAST_STABLE    0
#define MODE_FAST_HEAT      1

/* ---- Alarm Threshold Defaults ----
 * Change these values to enable alarm triggering.
 * Current defaults are set to extreme values that will never trigger. */
#define ALARM_WATER_LOW_DEFAULT   0.0f      /* Water level low alarm: 0% (disabled, real range 0~100%) */
#define ALARM_GAS_HIGH_DEFAULT    99999.0f  /* Gas concentration high alarm: disabled (real range 0~1000+) */

/* ---- Queue Handles (extern) ---- */
extern osMessageQueueId_t CH1_2_QueueHandle;
extern osMessageQueueId_t CH1_3T_MailboxHandle;
extern osMessageQueueId_t CH2_PWM_MailboxHandle;
extern osMessageQueueId_t CH2_LCD_MailboxHandle;
extern osMessageQueueId_t CH3R_2_MailboxHandle;
extern osMessageQueueId_t CH3R_ACT_QueueHandle;
extern osMessageQueueId_t CH6_3_MailboxHandle;
extern osMessageQueueId_t CH8_3_MailboxHandle;
extern osMessageQueueId_t CH9_3_MailboxHandle;

/* ---- Task Handles (extern) ---- */
extern osThreadId_t TaskTempHandle;
extern osThreadId_t TaskFuzzyHandle;
extern osThreadId_t TaskSSRHandle;
extern osThreadId_t TaskActuatorHandle;
extern osThreadId_t TaskHX711Handle;
extern osThreadId_t TaskWaterHandle;
extern osThreadId_t TaskGasHandle;
extern osThreadId_t TaskLCDHandle;

/* ---- Timer Handles (extern) ---- */
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim6;

/* ---- Experiment State (extern) ---- */
extern volatile uint8_t  g_experiment_running;
extern volatile uint32_t g_run_seconds;
void ExperimentStart(void);
void ExperimentStop(void);
extern volatile uint8_t  g_motor_a_gear;
extern volatile uint8_t  g_motor_b_gear;

/* ---- Alarm Thresholds (extern) ---- */
extern volatile float    g_alarm_water_low;
extern volatile float    g_alarm_gas_high;
extern volatile uint8_t  g_alarm_triggered;

/* ---- Emergency Stop (extern) ---- */
extern volatile uint8_t  g_emergency_stop;

/* ---- Comm Queues (extern) ---- */
extern osMessageQueueId_t Comm_RxQueueHandle;       /* ISR parsed frames -> TaskComm */
extern osMessageQueueId_t Temp_TxMailboxHandle;      /* TaskTemp -> TaskComm, 12Hz */
extern osMessageQueueId_t Status_TxMailboxHandle;    /* TaskLCD -> TaskComm, 1Hz */
extern osMessageQueueId_t Alarm_TxQueueHandle;       /* TaskFuzzy -> TaskComm, alarm frames */

/* ---- Dispense (定重投放) State (extern) ---- */
extern volatile float   g_dispense_target;
extern volatile float   g_dispense_current;
extern volatile uint8_t g_dispense_state;

#endif /* __APP_CONFIG_H */
