#ifndef __COMM_PROTOCOL_H
#define __COMM_PROTOCOL_H

#include <stdint.h>
#include <string.h>

/* ---- Frame Constants ---- */
#define FRAME_HEAD          0xAA
#define FRAME_TAIL          0x55
#define FRAME_MAX_PAYLOAD   16

/* ---- Uplink CMD IDs (STM32 -> ESP32) ---- */
#define CMD_TEMP_REPORT     0x01
#define CMD_STATUS_REPORT   0x02
#define CMD_RUNTIME_REPORT  0x03
#define CMD_ALARM_REPORT    0x04
#define CMD_DISPENSE_STATUS 0x07

/* ---- Downlink CMD IDs (ESP32 -> STM32) ---- */
#define CMD_SET_TARGET_TEMP 0x10
#define CMD_SET_MOTOR_A     0x11
#define CMD_SET_MOTOR_B     0x12
#define CMD_SET_MODE        0x13
#define CMD_SET_PUMP        0x14
#define CMD_SET_ALARM_TH    0x15
#define CMD_EMERGENCY_STOP  0x16
#define CMD_EMERGENCY_RECOVER 0x17
#define CMD_START_EXPERIMENT  0x18
#define CMD_STOP_EXPERIMENT   0x19
#define CMD_ANTI_INTERFERENCE  0x1A
#define CMD_DISPENSE_START  0x1B
#define CMD_DISPENSE_STOP   0x1C

/* ---- Alarm Types ---- */
#define ALARM_WATER_LOW     0x01
#define ALARM_GAS_HIGH      0x02
#define ALARM_TEMP_HIGH     0x03

/* ---- Dispense States ---- */
#define DISPENSE_IDLE       0
#define DISPENSE_RUNNING    1
#define DISPENSE_COMPLETE   2
#define DISPENSE_STOPPED    3

/* ---- Received Frame Structure ---- */
typedef struct {
    uint8_t cmd;
    uint8_t len;
    uint8_t data[FRAME_MAX_PAYLOAD];
} CommFrame_t;

/* ---- Parser State ---- */
typedef enum {
    PARSE_WAIT_HEAD = 0,
    PARSE_READ_CMD,
    PARSE_READ_LEN,
    PARSE_READ_DATA,
    PARSE_READ_XOR,
    PARSE_READ_TAIL
} ParseState_t;

typedef struct {
    ParseState_t state;
    CommFrame_t  frame;
    uint8_t      data_idx;
    uint8_t      xor_val;
} CommParser_t;

/* ---- Functions ---- */
uint8_t Comm_BuildFrame(uint8_t cmd, const uint8_t *payload, uint8_t len, uint8_t *out);
void    Comm_InitParser(CommParser_t *parser);
int     Comm_FeedByte(CommParser_t *parser, uint8_t byte, CommFrame_t *out_frame);

/* Helper: decode payload as float (little-endian, same as STM32) */
static inline float Comm_PayloadToFloat(const uint8_t *data) {
    float val;
    memcpy(&val, data, sizeof(float));
    return val;
}

/* Helper: decode payload as uint32 */
static inline uint32_t Comm_PayloadToU32(const uint8_t *data) {
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

#endif /* __COMM_PROTOCOL_H */
