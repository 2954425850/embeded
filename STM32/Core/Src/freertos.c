/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_config.h"
#include "max31865.h"
#include "hx711.h"
#include "adc_multi.h"
#include "l298n.h"
#include "sg90.h"
#include "ssr_pwm.h"
#include "relay.h"
#include "fuzzy_pid.h"
#include "rl_disturbance.h"
#include "lcd_st7789.h"
#include "usart.h"
#include "comm_protocol.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
volatile float g_target_temp = 50.0f;  /* shared target temperature for LCD display */

/* Experiment state */
volatile uint8_t  g_experiment_running = 0;
volatile uint32_t g_run_seconds = 0;
volatile uint8_t  g_motor_a_gear = 0;
volatile uint8_t  g_motor_b_gear = 0;

/* Alarm thresholds */
volatile float    g_alarm_water_low = ALARM_WATER_LOW_DEFAULT;
volatile float    g_alarm_gas_high = ALARM_GAS_HIGH_DEFAULT;
volatile uint8_t  g_alarm_triggered = 0;

/* Emergency stop flag */
volatile uint8_t  g_emergency_stop = 0;

/* Water level cache for alarm check in TaskFuzzy */
static volatile float g_water_level_cache = 0.0f;
static volatile float g_gas_cache = 0.0f;

/* Dispense (定重投放) state */
volatile float   g_dispense_target = 0.0f;
volatile float   g_dispense_current = 0.0f;
volatile uint8_t g_dispense_state = DISPENSE_IDLE;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TaskTemp */
osThreadId_t TaskTempHandle;
const osThreadAttr_t TaskTemp_attributes = {
  .name = "TaskTemp",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for TaskFuzzy */
osThreadId_t TaskFuzzyHandle;
const osThreadAttr_t TaskFuzzy_attributes = {
  .name = "TaskFuzzy",
  .stack_size = 1536 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TaskSSR */
osThreadId_t TaskSSRHandle;
const osThreadAttr_t TaskSSR_attributes = {
  .name = "TaskSSR",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TaskActuator */
osThreadId_t TaskActuatorHandle;
const osThreadAttr_t TaskActuator_attributes = {
  .name = "TaskActuator",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TaskHX711 */
osThreadId_t TaskHX711Handle;
const osThreadAttr_t TaskHX711_attributes = {
  .name = "TaskHX711",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for TaskWater */
osThreadId_t TaskWaterHandle;
const osThreadAttr_t TaskWater_attributes = {
  .name = "TaskWater",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for TaskGas */
osThreadId_t TaskGasHandle;
const osThreadAttr_t TaskGas_attributes = {
  .name = "TaskGas",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for TaskLCD */
osThreadId_t TaskLCDHandle;
const osThreadAttr_t TaskLCD_attributes = {
  .name = "TaskLCD",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for TaskComm */
osThreadId_t TaskCommHandle;
const osThreadAttr_t TaskComm_attributes = {
  .name = "TaskComm",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for TaskDispense */
osThreadId_t TaskDispenseHandle;
const osThreadAttr_t TaskDispense_attributes = {
  .name = "TaskDispense",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for CH1_2_Queue */
osMessageQueueId_t CH1_2_QueueHandle;
const osMessageQueueAttr_t CH1_2_Queue_attributes = {
  .name = "CH1_2_Queue"
};
/* Definitions for CH1_3T_Mailbox */
osMessageQueueId_t CH1_3T_MailboxHandle;
const osMessageQueueAttr_t CH1_3T_Mailbox_attributes = {
  .name = "CH1_3T_Mailbox"
};
/* Definitions for CH2_PWM_Mailbox */
osMessageQueueId_t CH2_PWM_MailboxHandle;
const osMessageQueueAttr_t CH2_PWM_Mailbox_attributes = {
  .name = "CH2_PWM_Mailbox"
};
/* Definitions for CH2_LCD_Mailbox (duty copy for LCD display) */
osMessageQueueId_t CH2_LCD_MailboxHandle;
const osMessageQueueAttr_t CH2_LCD_Mailbox_attributes = {
  .name = "CH2_LCD_Mailbox"
};
/* Definitions for CH3R_2_Mailbox */
osMessageQueueId_t CH3R_2_MailboxHandle;
const osMessageQueueAttr_t CH3R_2_Mailbox_attributes = {
  .name = "CH3R_2_Mailbox"
};
/* Definitions for CH3R_ACT_Queue */
osMessageQueueId_t CH3R_ACT_QueueHandle;
const osMessageQueueAttr_t CH3R_ACT_Queue_attributes = {
  .name = "CH3R_ACT_Queue"
};
/* Definitions for CH6_3_Mailbox */
osMessageQueueId_t CH6_3_MailboxHandle;
const osMessageQueueAttr_t CH6_3_Mailbox_attributes = {
  .name = "CH6_3_Mailbox"
};
/* Definitions for CH8_3_Mailbox */
osMessageQueueId_t CH8_3_MailboxHandle;
const osMessageQueueAttr_t CH8_3_Mailbox_attributes = {
  .name = "CH8_3_Mailbox"
};
/* Definitions for CH9_3_Mailbox */
osMessageQueueId_t CH9_3_MailboxHandle;
const osMessageQueueAttr_t CH9_3_Mailbox_attributes = {
  .name = "CH9_3_Mailbox"
};
/* Definitions for Comm_RxQueue */
osMessageQueueId_t Comm_RxQueueHandle;
const osMessageQueueAttr_t Comm_RxQueue_attributes = {
  .name = "Comm_RxQueue"
};
/* Definitions for Temp_TxMailbox */
osMessageQueueId_t Temp_TxMailboxHandle;
const osMessageQueueAttr_t Temp_TxMailbox_attributes = {
  .name = "Temp_TxMailbox"
};
/* Definitions for Status_TxMailbox */
osMessageQueueId_t Status_TxMailboxHandle;
const osMessageQueueAttr_t Status_TxMailbox_attributes = {
  .name = "Status_TxMailbox"
};
/* Definitions for Alarm_TxQueue (TaskFuzzy -> TaskComm, alarm frames) */
osMessageQueueId_t Alarm_TxQueueHandle;
const osMessageQueueAttr_t Alarm_TxQueue_attributes = {
  .name = "Alarm_TxQueue"
};
/* Definitions for Dispense_TxMailbox (TaskDispense -> TaskComm, 1Hz status or event) */
osMessageQueueId_t Dispense_TxMailboxHandle;
const osMessageQueueAttr_t Dispense_TxMailbox_attributes = {
  .name = "Dispense_TxMailbox"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTaskTemp(void *argument);
void StartTaskFuzzy(void *argument);
void StartTaskSSR(void *argument);
void StartTaskActuator(void *argument);
void StartTaskHX711(void *argument);
void StartTaskWater(void *argument);
void StartTaskGas(void *argument);
void StartTaskLCD(void *argument);
void StartTaskComm(void *argument);
void StartTaskDispense(void *argument);

/* Forward declarations for emergency functions */
void EmergencyStop(void);
void EmergencyRecover(void);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of CH1_2_Queue */
  CH1_2_QueueHandle = osMessageQueueNew (12, sizeof(float), &CH1_2_Queue_attributes);

  /* creation of CH1_3T_Mailbox */
  CH1_3T_MailboxHandle = osMessageQueueNew (1, sizeof(float), &CH1_3T_Mailbox_attributes);

  /* creation of CH2_PWM_Mailbox */
  CH2_PWM_MailboxHandle = osMessageQueueNew (1, sizeof(float), &CH2_PWM_Mailbox_attributes);

  /* creation of CH2_LCD_Mailbox (duty copy for LCD display) */
  CH2_LCD_MailboxHandle = osMessageQueueNew (1, sizeof(float), &CH2_LCD_Mailbox_attributes);

  /* creation of CH3R_2_Mailbox */
  CH3R_2_MailboxHandle = osMessageQueueNew (1, sizeof(float), &CH3R_2_Mailbox_attributes);

  /* creation of CH3R_ACT_Queue */
  CH3R_ACT_QueueHandle = osMessageQueueNew (10, 8, &CH3R_ACT_Queue_attributes);

  /* creation of CH6_3_Mailbox */
  CH6_3_MailboxHandle = osMessageQueueNew (1, sizeof(float), &CH6_3_Mailbox_attributes);

  /* creation of CH8_3_Mailbox */
  CH8_3_MailboxHandle = osMessageQueueNew (1, sizeof(float), &CH8_3_Mailbox_attributes);

  /* creation of CH9_3_Mailbox */
  CH9_3_MailboxHandle = osMessageQueueNew (1, sizeof(float), &CH9_3_Mailbox_attributes);

  /* creation of Comm_RxQueue (ISR -> TaskComm, holds parsed CommFrame_t) */
  Comm_RxQueueHandle = osMessageQueueNew (8, sizeof(CommFrame_t), &Comm_RxQueue_attributes);

  /* creation of Temp_TxMailbox (TaskTemp -> TaskComm, float, 12Hz) */
  Temp_TxMailboxHandle = osMessageQueueNew (16, sizeof(float), &Temp_TxMailbox_attributes);

  /* creation of Status_TxMailbox (TaskLCD -> TaskComm, 3 floats, 1Hz) */
  Status_TxMailboxHandle = osMessageQueueNew (2, 3 * sizeof(float), &Status_TxMailbox_attributes);

  /* creation of Alarm_TxQueue (TaskFuzzy -> TaskComm, pre-built alarm frames) */
  Alarm_TxQueueHandle = osMessageQueueNew (4, sizeof(CommFrame_t), &Alarm_TxQueue_attributes);

  /* creation of Dispense_TxMailbox (TaskDispense -> TaskComm, 9-byte status pack) */
  Dispense_TxMailboxHandle = osMessageQueueNew (2, 9, &Dispense_TxMailbox_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of TaskTemp */
  TaskTempHandle = osThreadNew(StartTaskTemp, NULL, &TaskTemp_attributes);

  /* creation of TaskFuzzy */
  TaskFuzzyHandle = osThreadNew(StartTaskFuzzy, NULL, &TaskFuzzy_attributes);

  /* creation of TaskSSR */
  TaskSSRHandle = osThreadNew(StartTaskSSR, NULL, &TaskSSR_attributes);

  /* creation of TaskActuator */
  TaskActuatorHandle = osThreadNew(StartTaskActuator, NULL, &TaskActuator_attributes);

  /* creation of TaskHX711 */
  TaskHX711Handle = osThreadNew(StartTaskHX711, NULL, &TaskHX711_attributes);

  /* creation of TaskWater */
  TaskWaterHandle = osThreadNew(StartTaskWater, NULL, &TaskWater_attributes);

  /* creation of TaskGas */
  TaskGasHandle = osThreadNew(StartTaskGas, NULL, &TaskGas_attributes);

  /* creation of TaskLCD */
  TaskLCDHandle = osThreadNew(StartTaskLCD, NULL, &TaskLCD_attributes);

  /* creation of TaskComm */
  TaskCommHandle = osThreadNew(StartTaskComm, NULL, &TaskComm_attributes);

  /* creation of TaskDispense */
  TaskDispenseHandle = osThreadNew(StartTaskDispense, NULL, &TaskDispense_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* System monitor - blink LED or report stack usage */
  for(;;)
  {
    osDelay(5000);
    /* Could add stack high-water mark monitoring here */
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTaskTemp */
/**
* @brief Function implementing the TaskTemp thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskTemp */
void StartTaskTemp(void *argument)
{
  /* USER CODE BEGIN StartTaskTemp */
  /* T1: Temperature acquisition, 1-shot mode ~85ms cycle */
  MAX31865_Init();
  float temp = 0.0f;
  float temp_last_valid = 0.0f;
  uint32_t tick = 0;
  for(;;)
  {
    uint16_t raw;
    uint8_t fault;
    temp = MAX31865_ReadTempValid(&raw, &fault);

    if (fault == 0 && raw > 0 && raw < 32767) {
        /* Valid reading */
        temp_last_valid = temp;
    }

    /* Fuzzy control: 1Hz, only valid data */
    if (fault == 0 && raw > 0 && raw < 32767) {
        if (++tick >= 12) {
            tick = 0;
            osMessageQueuePut(CH1_2_QueueHandle, &temp_last_valid, 0, 5);
            osMessageQueuePut(CH1_3T_MailboxHandle, &temp_last_valid, 0, 5);
        }

        /* Report temperature to upper computer via TaskComm (every valid reading ~12Hz) */
        if (!g_emergency_stop) {
            osMessageQueuePut(Temp_TxMailboxHandle, &temp_last_valid, 0, 0);
        }
    }
    osDelay(10);
  }
  /* USER CODE END StartTaskTemp */
}

/* USER CODE BEGIN Header_StartTaskFuzzy */
/**
* @brief Function implementing the TaskFuzzy thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskFuzzy */
void StartTaskFuzzy(void *argument)
{
  /* USER CODE BEGIN StartTaskFuzzy */
  /* T2: Fuzzy PID control, 1s cycle */
  FuzzyPID_Init();
  RL_Init();

  float temp_buf[16]; /* collect ~16 samples per second */
  int buf_idx = 0;
  /* target_temp uses g_target_temp (global, shared with LCD task) */
  float last_error = 0.0f;
  uint32_t last_wake = osKernelGetTickCount();

  for(;;)
  {
    /* Collect temperature samples for 1 second */
    buf_idx = 0;
    uint32_t start = osKernelGetTickCount();
    while ((osKernelGetTickCount() - start) < 1000) {
      float temp;
      if (osMessageQueueGet(CH1_2_QueueHandle, &temp, NULL, 100) == osOK) {
        if (buf_idx < 16) {
          temp_buf[buf_idx++] = temp;
        }
      }
    }

    if (buf_idx == 0) continue;

    /* Compute 1s average temperature */
    float avg_temp = 0.0f;
    for (int i = 0; i < buf_idx; i++) avg_temp += temp_buf[i];
    avg_temp /= buf_idx;

    /* Drain mailbox to prevent queue full (g_target_temp is set by TaskComm) */
    float new_target;
    if (osMessageQueueGet(CH3R_2_MailboxHandle, &new_target, NULL, 0) == osOK) {
      /* discard — TaskComm already wrote g_target_temp directly */
    }

    /* Compute error */
    float error = g_target_temp - avg_temp;
    float error_change = error - last_error;

    /* RL anti-disturbance check */
    if (RL_CheckDisturbance(error, error_change, FuzzyPID_GetMode())) {
      float sec, ki0, ti;
      RL_GetParams(&sec, &ki0, &ti);
      FuzzyPID_OverrideParams(sec, ki0, ti);
    } else {
      FuzzyPID_ResetOverrides();
    }

    /* Run fuzzy PID (pass current temp for residual heat feedforward) */
    float duty = FuzzyPID_Compute(error, avg_temp);

    /* Debug print: temperature & target info (complements FuzzyPID_Compute debug) */
    {
        char tbuf[160];
        int tn = snprintf(tbuf, sizeof(tbuf),
            "[TEMP] target=%.2f avg=%.2f samples=%d err=%.2f dErr=%.2f duty=%.2f mode=%d\r\n",
            (double)g_target_temp, (double)avg_temp, buf_idx,
            (double)error, (double)error_change, (double)duty,
            FuzzyPID_GetMode());
        if (tn > 0) HAL_UART_Transmit(&huart1, (uint8_t*)tbuf, (uint16_t)tn, 200);
    }

    /* Send duty to SSR task and LCD display */
    osMessageQueuePut(CH2_PWM_MailboxHandle, &duty, 0, 5);
    osMessageQueuePut(CH2_LCD_MailboxHandle, &duty, 0, 5);

    last_error = error;

    /* Alarm detection */
    if (g_experiment_running && !g_alarm_triggered) {
        float wl = g_water_level_cache;
        float gc = g_gas_cache;

        if (wl < g_alarm_water_low) {
            g_alarm_triggered = 1;
            EmergencyStop();
            /* Queue alarm frame to TaskComm for TX */
            uint8_t alarm_data[5];
            alarm_data[0] = ALARM_WATER_LOW;
            memcpy(alarm_data + 1, &wl, 4);
            CommFrame_t alarm_frame;
            alarm_frame.cmd = CMD_ALARM_REPORT;
            alarm_frame.len = 5;
            memcpy(alarm_frame.data, alarm_data, 5);
            osMessageQueuePut(Alarm_TxQueueHandle, &alarm_frame, 0, 5);
        } else if (gc > g_alarm_gas_high) {
            g_alarm_triggered = 1;
            EmergencyStop();
            uint8_t alarm_data[5];
            alarm_data[0] = ALARM_GAS_HIGH;
            memcpy(alarm_data + 1, &gc, 4);
            CommFrame_t alarm_frame;
            alarm_frame.cmd = CMD_ALARM_REPORT;
            alarm_frame.len = 5;
            memcpy(alarm_frame.data, alarm_data, 5);
            osMessageQueuePut(Alarm_TxQueueHandle, &alarm_frame, 0, 5);
        }
    }

    /* Use vTaskDelayUntil for precise 1s period */
    vTaskDelayUntil(&last_wake, 1000);
  }
  /* USER CODE END StartTaskFuzzy */
}

/* USER CODE BEGIN Header_StartTaskSSR */
/**
* @brief Function implementing the TaskSSR thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskSSR */
void StartTaskSSR(void *argument)
{
  /* USER CODE BEGIN StartTaskSSR */
  /* T_PWM: SSR duty cycle update, event-driven */
  SSR_Init();
  float duty;
  for(;;)
  {
    if (osMessageQueueGet(CH2_PWM_MailboxHandle, &duty, NULL, osWaitForever) == osOK) {
      if (!g_emergency_stop && g_experiment_running) SSR_SetDuty(duty);
    }
  }
  /* USER CODE END StartTaskSSR */
}

/* USER CODE BEGIN Header_StartTaskActuator */
/**
* @brief Function implementing the TaskActuator thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskActuator */
void StartTaskActuator(void *argument)
{
  /* USER CODE BEGIN StartTaskActuator */
  /* T_ACT: Actuator control, event-driven */
  L298N_Init();
  SG90_Init();

  ActuatorCmd_t cmd;
  char dbg[48];
  for(;;)
  {
    if (osMessageQueueGet(CH3R_ACT_QueueHandle, &cmd, NULL, osWaitForever) == osOK) {
      /* Skip all actuator commands during emergency stop or experiment not running */
      if (g_emergency_stop) continue;
      if (!g_experiment_running) continue;

      /* DEBUG: confirm command received */
      snprintf(dbg, sizeof(dbg), "[ACT] id=%d param=%.2f\r\n", cmd.id, cmd.param);
      HAL_UART_Transmit(&huart1, (uint8_t*)dbg, strlen(dbg), 100);

      switch (cmd.id) {
        case ACT_ID_MOTOR_A:
          L298N_SetMotorA(cmd.param);
          break;
        case ACT_ID_MOTOR_B:
          L298N_SetMotorB(cmd.param);
          break;
        case ACT_ID_SG90:
          SG90_SetAngle(cmd.param);
          break;
        default:
          break;
      }
    }
  }
  /* USER CODE END StartTaskActuator */
}

/* USER CODE BEGIN Header_StartTaskHX711 */
/**
* @brief Function implementing the TaskHX711 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskHX711 */
void StartTaskHX711(void *argument)
{
  /* USER CODE BEGIN StartTaskHX711 */
  /* T6: HX711 pressure sensor, 100ms cycle */
  HX711_Init();
  HX711_Tare();

  float weight;
  for(;;)
  {
    weight = HX711_ReadWeight();
    osMessageQueuePut(CH6_3_MailboxHandle, &weight, 0, 5);
    osDelay(100);
  }
  /* USER CODE END StartTaskHX711 */
}

/* USER CODE BEGIN Header_StartTaskWater */
/**
* @brief Function implementing the TaskWater thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskWater */
void StartTaskWater(void *argument)
{
  /* USER CODE BEGIN StartTaskWater */
  /* T8: Water level sensor, 500ms cycle */
  ADC_Multi_Start();

  float level;
  for(;;)
  {
    level = ADC_GetWaterLevel();
    osMessageQueuePut(CH8_3_MailboxHandle, &level, 0, 5);
    osDelay(500);
  }
  /* USER CODE END StartTaskWater */
}

/* USER CODE BEGIN Header_StartTaskGas */
/**
* @brief Function implementing the TaskGas thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskGas */
void StartTaskGas(void *argument)
{
  /* USER CODE BEGIN StartTaskGas */
  /* T9: Gas sensor (MQ-2), 1000ms cycle */
  float gas_val;
  for(;;)
  {
    gas_val = ADC_GetGasConcentration();
    osMessageQueuePut(CH9_3_MailboxHandle, &gas_val, 0, 5);
    osDelay(1000);
  }
  /* USER CODE END StartTaskGas */
}

/* USER CODE BEGIN Header_StartTaskDispense */
/**
* @brief Function implementing the TaskDispense thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskDispense */
void StartTaskDispense(void *argument)
{
  /* USER CODE BEGIN StartTaskDispense */
  /* T_DISPENSE: 定重投放闭环控制, 50ms cycle (20Hz) */
  float cur_weight;
  uint8_t status_pack[9];
  uint32_t last_wake = osKernelGetTickCount();

  for(;;)
  {
    /* Read latest weight from HX711 (non-blocking) */
    if (osMessageQueueGet(CH6_3_MailboxHandle, &cur_weight, NULL, 0) == osOK) {
      g_dispense_current = cur_weight;
    }

    /* Non-blocking dispense start sequence (was previously osDelay in TaskComm) */
    if (g_dispense_state == DISPENSE_STARTING) {
      static uint8_t start_phase = 0;
      static uint8_t start_cnt = 0;
      switch (start_phase) {
      case 0:
        Relay_PumpOff();
        start_phase = 1;
        break;
      case 1:
        /* 50ms elapsed (1 cycle of vTaskDelayUntil) */
        HX711_Tare();
        start_cnt = 0;
        start_phase = 2;
        break;
      case 2:
        if (++start_cnt >= 4) {
          /* 200ms elapsed */
          g_dispense_state = DISPENSE_RUNNING;
          Relay_PumpOn();
          start_phase = 0;
        }
        break;
      }
    }

    if (g_dispense_state == DISPENSE_RUNNING) {
      if (g_emergency_stop) {
        Relay_PumpOff();
        g_dispense_state = DISPENSE_STOPPED;
        status_pack[8] = DISPENSE_STOPPED;
        float current = g_dispense_current;
        float target = g_dispense_target;
        memcpy(status_pack, &current, 4);
        memcpy(status_pack + 4, &target, 4);
        osMessageQueuePut(Dispense_TxMailboxHandle, status_pack, 0, 0);
      } else if (cur_weight >= g_dispense_target) {
        Relay_PumpOff();
        g_dispense_state = DISPENSE_COMPLETE;
        status_pack[8] = DISPENSE_COMPLETE;
        float current = g_dispense_current;
        float target = g_dispense_target;
        memcpy(status_pack, &current, 4);
        memcpy(status_pack + 4, &target, 4);
        osMessageQueuePut(Dispense_TxMailboxHandle, status_pack, 0, 0);
      }
    }

    /* Periodic status report at ~1Hz during dispensing */
    {
      static uint8_t report_cnt = 0;
      if (g_dispense_state == DISPENSE_RUNNING) {
        if (++report_cnt >= 20) {
          report_cnt = 0;
          status_pack[8] = DISPENSE_RUNNING;
          float current = g_dispense_current;
          float target = g_dispense_target;
          memcpy(status_pack, &current, 4);
          memcpy(status_pack + 4, &target, 4);
          osMessageQueuePut(Dispense_TxMailboxHandle, status_pack, 0, 0);
        }
      } else {
        report_cnt = 0;
      }
    }

    vTaskDelayUntil(&last_wake, 50);
  }
  /* USER CODE END StartTaskDispense */
}

/* USER CODE BEGIN Header_StartTaskLCD */
/**
* @brief Function implementing the TaskLCD thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskLCD */
void StartTaskLCD(void *argument)
{
  /* USER CODE BEGIN StartTaskLCD */
  /* T_LCD: LCD display with PA15 key page switching, 200ms refresh */
  LCD_Init();

  /* DEBUG: confirm LCD task started */
  HAL_UART_Transmit(&huart1, (uint8_t*)"[LCD] Task started\r\n", 20, 50);

  uint8_t page = 0;
  uint8_t btn_prev = 1;
  char line[32];
  float temp = 0, pressure = 0, water = 0, gas = 0, duty = 0;

  for(;;)
  {
    /* PA15 button: active low, detect falling edge */
    uint8_t btn = HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN);
    if (btn == GPIO_PIN_RESET && btn_prev == GPIO_PIN_SET) {
      page = (page + 1) % 3;
      LCD_Clear();
    }
    btn_prev = btn;

    /* Read latest values from mailboxes (non-blocking).
     * Variables declared outside loop so they keep the last
     * successfully read value when the queue is empty. */
    osMessageQueueGet(CH1_3T_MailboxHandle, &temp, NULL, 0);
    osMessageQueueGet(CH6_3_MailboxHandle, &pressure, NULL, 0);
    osMessageQueueGet(CH8_3_MailboxHandle, &water, NULL, 0);
    osMessageQueueGet(CH9_3_MailboxHandle, &gas, NULL, 0);
    osMessageQueueGet(CH2_LCD_MailboxHandle, &duty, NULL, 0);

    /* Update caches for alarm checking in TaskFuzzy */
    g_water_level_cache = water;
    g_gas_cache = gas;

    LCD_SetColor(LCD_WHITE);
    LCD_SetBackColor(LCD_BLACK);

    switch (page) {
    case 0: {
      /* Page 0: Temperature control status */
      LCD_SetAsciiFont(&ASCII_Font24);

      LCD_DisplayString(10, 10,  "Temp:");
      LCD_DisplayDecimals(100, 10, temp, 6, 1);

      LCD_DisplayString(10, 50,  "Target:");
      LCD_DisplayDecimals(120, 50, g_target_temp, 6, 1);

      LCD_DisplayString(10, 90,  "Duty:");
      snprintf(line, sizeof(line), "%5.1f%%", duty);
      LCD_DisplayString(100, 90, line);

      LCD_DisplayString(10, 130, "Mode:");
      uint8_t mode = FuzzyPID_GetMode();
      LCD_DisplayString(100, 130, mode == FPID_MODE_FAST_HEAT ? "HEAT " : "STABLE");
      break;
    }
    case 1: {
      /* Page 1: Sensor readings */
      LCD_SetAsciiFont(&ASCII_Font24);

      LCD_DisplayString(10, 10,  "Pressure:");
      LCD_DisplayDecimals(10, 50, pressure, 8, 2);

      LCD_DisplayString(10, 90,  "Water:");
      snprintf(line, sizeof(line), "%5.1f%%", water);
      LCD_DisplayString(10, 130, line);

      LCD_DisplayString(10, 170, "Gas:");
      LCD_DisplayDecimals(10, 210, gas, 8, 3);
      break;
    }
    case 2: {
      /* Page 2: Dispense fixed-weight status */
      LCD_SetAsciiFont(&ASCII_Font24);

      LCD_DisplayString(10, 10,  "Target:");
      snprintf(line, sizeof(line), "%5.1fg", g_dispense_target);
      LCD_DisplayString(120, 10, line);

      LCD_DisplayString(10, 50,  "Current:");
      snprintf(line, sizeof(line), "%5.1fg", g_dispense_current);
      LCD_DisplayString(120, 50, line);

      LCD_DisplayString(10, 90,  "State:");
      switch (g_dispense_state) {
        case DISPENSE_STARTING: LCD_DisplayString(120, 90, "STARTING"); break;
        case DISPENSE_IDLE:     LCD_DisplayString(120, 90, "IDLE   "); break;
        case DISPENSE_RUNNING:  LCD_DisplayString(120, 90, "RUNNING"); break;
        case DISPENSE_COMPLETE: LCD_DisplayString(120, 90, "COMPLETE"); break;
        case DISPENSE_STOPPED:  LCD_DisplayString(120, 90, "STOPPED"); break;
        default:                LCD_DisplayString(120, 90, "---    "); break;
      }

      LCD_DisplayString(10, 130, "Progress:");
      if (g_dispense_target > 0.0f) {
        uint8_t pct = (uint8_t)(g_dispense_current / g_dispense_target * 100.0f);
        if (pct > 100) pct = 100;
        snprintf(line, sizeof(line), "%3u%%", pct);
      } else {
        snprintf(line, sizeof(line), "---");
      }
      LCD_DisplayString(120, 130, line);
      break;
      }
    }

    /* Report combined status to upper computer via TaskComm (1Hz) */
    {
        static uint8_t tx_cnt = 0;
        if (++tx_cnt >= 5) {
            tx_cnt = 0;
            if (!g_emergency_stop) {
                float status_pack[3] = {water, gas, pressure};
                osMessageQueuePut(Status_TxMailboxHandle, status_pack, 0, 0);
            }
        }
    }

    osDelay(200);
  }
  /* USER CODE END StartTaskLCD */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/**
 * @brief Emergency stop - shut down all actuators immediately.
 */
void EmergencyStop(void)
{
    g_emergency_stop = 1;
    g_experiment_running = 0;
    g_motor_a_gear = 0;
    g_motor_b_gear = 0;
    L298N_Stop();           /* Both motors brake */
    SSR_SetDuty(0.0f);      /* Heater off */
    Relay_PumpOff();         /* Water pump off */
    if (g_dispense_state == DISPENSE_RUNNING) {
        g_dispense_state = DISPENSE_STOPPED;
    }
    /* Reset PID output to zero */
    float zero = 0.0f;
    osMessageQueuePut(CH2_PWM_MailboxHandle, &zero, 0, 0);
    osMessageQueuePut(CH2_LCD_MailboxHandle, &zero, 0, 0);
    /* Flush actuator queue so queued commands don't override stop */
    ActuatorCmd_t dummy;
    while (osMessageQueueGet(CH3R_ACT_QueueHandle, &dummy, NULL, 0) == osOK) {}
}

/**
 * @brief Recover from emergency stop - return to standby state.
 */
void EmergencyRecover(void)
{
    g_emergency_stop = 0;
    g_alarm_triggered = 0;
    g_run_seconds = 0;
    g_experiment_running = 0;  /* Upper computer must explicitly start experiment */
}

/**
 * @brief Start experiment - apply saved actuator states and enable outputs.
 */
void ExperimentStart(void)
{
    if (g_emergency_stop) return;   /* Must recover first */
    g_run_seconds = 0;
    g_alarm_triggered = 0;
    /* Flush actuator queue (clear stale commands from previous run) */
    ActuatorCmd_t dummy;
    while (osMessageQueueGet(CH3R_ACT_QueueHandle, &dummy, NULL, 0) == osOK) {}
    /* Enable experiment — backend sends param commands (motor/target/mode)
       via CMD_SET_MOTOR_A/B etc. immediately after CMD_START_EXPERIMENT ack */
    g_experiment_running = 1;
}

/**
 * @brief Stop experiment - turn off all outputs and clear state.
 */
void ExperimentStop(void)
{
    g_experiment_running = 0;
    g_alarm_triggered = 0;
    L298N_Stop();
    SSR_SetDuty(0.0f);
    float zero = 0.0f;
    osMessageQueuePut(CH2_PWM_MailboxHandle, &zero, 0, 0);
    osMessageQueuePut(CH2_LCD_MailboxHandle, &zero, 0, 0);
}

/**
 * @brief TaskComm - Central communication task.
 *        All USART3 TX and RX handling goes through here.
 *        Runs at 83ms period (~12Hz) to match temperature reporting rate.
 */
void StartTaskComm(void *argument)
{
    /* Start USART3 DMA reception with idle-line detection */
    extern uint8_t uart3_rx_buf[];
    HAL_UARTEx_ReceiveToIdle_DMA(&huart3, uart3_rx_buf, 64);
    /* Disable half-transfer interrupt (fires too often in circular mode) */
    __HAL_DMA_DISABLE_IT(huart3.hdmarx, DMA_IT_HT);

    CommFrame_t frame;
    float temp_val;
    uint8_t status_pack[12];  /* 3 x float */
    uint32_t tick_1s = 0;
    uint8_t tx_buf[20];       /* TX frame buffer */

    for (;;)
    {
        /* ---- Process downlink commands ---- */
        while (osMessageQueueGet(Comm_RxQueueHandle, &frame, NULL, 0) == osOK) {
            switch (frame.cmd) {
            case CMD_SET_TARGET_TEMP: {
                float t;
                memcpy(&t, frame.data, 4);
                g_target_temp = t;
                osMessageQueuePut(CH3R_2_MailboxHandle, &t, 0, 5);
                /* DEBUG: trace command received */
                {
                    char dbg[48];
                    snprintf(dbg, sizeof(dbg), "[COMM] cmd=%.1f glb=%.1f\r\n", t, g_target_temp);
                    HAL_UART_Transmit(&huart1, (uint8_t*)dbg, strlen(dbg), 50);
                }
                break;
            }
            case CMD_SET_MOTOR_A: {
                uint8_t gear = frame.data[0];
                g_motor_a_gear = gear;
                if (g_emergency_stop) break;
                if (!g_experiment_running) {
                    g_experiment_running = 1;
                    g_run_seconds = 0;
                    g_alarm_triggered = 0;
                }
                L298N_SetMotorA(gear / 100.0f);
                break;
            }
            case CMD_SET_MOTOR_B: {
                uint8_t gear = frame.data[0];
                g_motor_b_gear = gear;
                if (g_emergency_stop) break;
                if (!g_experiment_running) {
                    g_experiment_running = 1;
                    g_run_seconds = 0;
                    g_alarm_triggered = 0;
                }
                L298N_SetMotorB(gear / 100.0f);
                break;
            }
            case CMD_SET_MODE:
                FuzzyPID_SetMode(frame.data[0]);
                break;
            case CMD_SET_ALARM_TH:
                memcpy((void*)&g_alarm_water_low, frame.data, 4);
                memcpy((void*)&g_alarm_gas_high, frame.data + 4, 4);
                break;
            case CMD_EMERGENCY_STOP:
                /* DEBUG: confirm emergency stop received */
                {
                    char dbg[] = "[COMM] >>> EMERGENCY STOP received\r\n";
                    HAL_UART_Transmit(&huart1, (uint8_t*)dbg, sizeof(dbg)-1, 100);
                }
                EmergencyStop();
                break;
            case CMD_EMERGENCY_RECOVER:
                /* DEBUG: confirm recover received */
                {
                    char dbg[] = "[COMM] >>> EMERGENCY RECOVER received\r\n";
                    HAL_UART_Transmit(&huart1, (uint8_t*)dbg, sizeof(dbg)-1, 100);
                }
                EmergencyRecover();
                break;
            case CMD_START_EXPERIMENT:
                ExperimentStart();
                break;
            case CMD_STOP_EXPERIMENT:
                ExperimentStop();
                break;
            case CMD_ANTI_INTERFERENCE:
                if (frame.data[0]) RL_Enable();
                else RL_Disable();
                break;
            case CMD_DISPENSE_START: {
                float target;
                memcpy(&target, frame.data, 4);
                if (target <= 0.0f) break;
                if (g_dispense_state == DISPENSE_RUNNING) break;
                g_dispense_target = target;
                g_dispense_current = 0.0f;
                g_dispense_state = DISPENSE_STARTING;
                break;
            }
            case CMD_DISPENSE_STOP: {
                Relay_PumpOff();
                g_dispense_state = DISPENSE_STOPPED;
                break;
            }
            default:
                break;
            }
        }

        /* ---- Uplink: alarm frames (highest priority) ---- */
        {
            CommFrame_t alarm_fr;
            while (osMessageQueueGet(Alarm_TxQueueHandle, &alarm_fr, NULL, 0) == osOK) {
                uint8_t len = Comm_BuildFrame(alarm_fr.cmd, alarm_fr.data, alarm_fr.len, tx_buf);
                HAL_UART_Transmit_DMA(&huart3, tx_buf, len);
                while (huart3.gState != HAL_UART_STATE_READY) {
                    osDelay(1);
                }
            }
        }

        /* ---- Uplink: temperature 12Hz ---- */
        if (osMessageQueueGet(Temp_TxMailboxHandle, &temp_val, NULL, 0) == osOK) {
            uint8_t len = Comm_BuildFrame(CMD_TEMP_REPORT,
                (uint8_t*)&temp_val, 4, tx_buf);
            HAL_UART_Transmit_DMA(&huart3, tx_buf, len);
            /* Wait for DMA completion before sending next frame */
            while (huart3.gState != HAL_UART_STATE_READY) {
                osDelay(1);
            }
        }

        /* ---- Uplink: combined status 1Hz ---- */
        if (osMessageQueueGet(Status_TxMailboxHandle, status_pack, NULL, 0) == osOK) {
            uint8_t len = Comm_BuildFrame(CMD_STATUS_REPORT,
                status_pack, 12, tx_buf);
            HAL_UART_Transmit_DMA(&huart3, tx_buf, len);
            while (huart3.gState != HAL_UART_STATE_READY) {
                osDelay(1);
            }
        }

        /* ---- Uplink: runtime 1Hz ---- */
        if (++tick_1s >= 12) {  /* 83ms x 12 ~ 1s */
            tick_1s = 0;
            {
                if (g_experiment_running) g_run_seconds++;
                uint8_t len = Comm_BuildFrame(CMD_RUNTIME_REPORT,
                    (uint8_t*)&g_run_seconds, 4, tx_buf);
                HAL_UART_Transmit_DMA(&huart3, tx_buf, len);
                while (huart3.gState != HAL_UART_STATE_READY) {
                    osDelay(1);
                }
            }
        }

        /* ---- Uplink: dispense status (event-driven) ---- */
        {
            uint8_t disp_pack[9];
            if (osMessageQueueGet(Dispense_TxMailboxHandle, disp_pack, NULL, 0) == osOK) {
                uint8_t len = Comm_BuildFrame(CMD_DISPENSE_STATUS,
                    disp_pack, 9, tx_buf);
                HAL_UART_Transmit_DMA(&huart3, tx_buf, len);
                while (huart3.gState != HAL_UART_STATE_READY) {
                    osDelay(1);
                }
            }
        }

        osDelay(83);  /* ~12Hz loop */
    }
}

/* USER CODE END Application */

