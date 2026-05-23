#ifndef __CONFIG_H
#define __CONFIG_H

/* ---- WiFi ---- */
#define WIFI_SSID       "OPPO"
#define WIFI_PASSWORD   "qwe123444"

/* ---- MQTT Broker (EMQX) ---- */
#define MQTT_BROKER     "8.130.74.129"
#define MQTT_PORT       1883
#define MQTT_USER       "esp32_reactor"
#define MQTT_PASS       "Gy200704"
#define MQTT_CLIENT_ID  "esp32_reactor"

/* ---- UART Pins (UART2 -> STM32) ---- */
#define STM32_UART_RX   16   /* ESP32 GPIO16 (RX2) <- STM32 PB10 (TX) */
#define STM32_UART_TX   17   /* ESP32 GPIO17 (TX2) -> STM32 PB11 (RX) */
#define STM32_BAUD      115200

/* ---- NTP ---- */
#define NTP_SERVER          "ntp.aliyun.com"
#define GMT_OFFSET_SEC      0
#define DAYLIGHT_OFFSET_SEC 0

/* ---- MQTT Topics (Uplink: ESP32 -> Broker) ---- */
#define TOPIC_TEMPERATURE   "reactor/temperature"
#define TOPIC_STATUS        "reactor/status"
#define TOPIC_RUNTIME       "reactor/runtime"
#define TOPIC_TIMER         "reactor/timer"
#define TOPIC_ALARM         "reactor/alarm"
#define TOPIC_DISPENSE_STATUS "reactor/dispense_status"
#define TOPIC_CMD_ACK       "reactor/cmd_ack"

/* ---- MQTT Topics (Downlink: Broker -> ESP32 -> STM32) ---- */
#define TOPIC_CMD_PREFIX        "reactor/cmd/"
#define TOPIC_CMD_TARGET_TEMP   "reactor/cmd/target_temp"
#define TOPIC_CMD_MOTOR_A       "reactor/cmd/motor_a"
#define TOPIC_CMD_MOTOR_B       "reactor/cmd/motor_b"
#define TOPIC_CMD_MODE          "reactor/cmd/mode"
#define TOPIC_CMD_PUMP          "reactor/cmd/pump"
#define TOPIC_CMD_ALARM_TH      "reactor/cmd/alarm_th"
#define TOPIC_CMD_EMERGENCY_STOP    "reactor/cmd/emergency_stop"
#define TOPIC_CMD_EMERGENCY_RECOVER "reactor/cmd/emergency_recover"
#define TOPIC_CMD_START_EXPERIMENT  "reactor/cmd/start_experiment"
#define TOPIC_CMD_STOP_EXPERIMENT   "reactor/cmd/stop_experiment"
#define TOPIC_CMD_DISPENSE_START   "reactor/cmd/dispense_start"
#define TOPIC_CMD_DISPENSE_STOP    "reactor/cmd/dispense_stop"

/* ---- Reconnect intervals ---- */
#define WIFI_RECONNECT_MS   5000
#define MQTT_RECONNECT_MS   5000

#endif /* __CONFIG_H */
