#ifndef __COMM_PROTOCOL_H
#define __COMM_PROTOCOL_H

#include "main.h"
#include <stdint.h>

/* ---- Frame Constants ---- */
#define FRAME_HEAD          0xAA
#define FRAME_TAIL          0x55
#define FRAME_MAX_PAYLOAD   16

/* ---- Uplink CMD IDs (STM32 -> ESP32) ---- */
#define CMD_TEMP_REPORT       0x01   /* float temperature, 12Hz */
#define CMD_STATUS_REPORT     0x02   /* float water + float gas + float pressure, 1Hz */
#define CMD_RUNTIME_REPORT    0x03   /* uint32 seconds, 1Hz */
#define CMD_ALARM_REPORT      0x04   /* uint8 type + float value, event-driven */
#define CMD_DISPENSE_STATUS   0x07   /* float cur + float target + uint8 state, 1Hz / event */

/* ---- Downlink CMD IDs (ESP32 -> STM32) ---- */
#define CMD_SET_TARGET_TEMP   0x10   /* float target temp */
#define CMD_SET_MOTOR_A       0x11   /* uint8 gear: 0/25/50/75/100 */
#define CMD_SET_MOTOR_B       0x12   /* uint8 gear: 0/25/50/75/100 */
#define CMD_SET_MODE          0x13   /* uint8 mode: 0=FastStable, 1=FastHeat */
#define CMD_SET_ALARM_TH      0x15   /* float water_low + float gas_high */
#define CMD_EMERGENCY_STOP    0x16   /* no payload */
#define CMD_EMERGENCY_RECOVER 0x17   /* no payload */
#define CMD_START_EXPERIMENT  0x18   /* no payload */
#define CMD_STOP_EXPERIMENT   0x19   /* no payload */
#define CMD_ANTI_INTERFERENCE 0x1A   /* uint8: 1=on, 0=off */
#define CMD_DISPENSE_START    0x1B   /* float target_weight(g), trigger dispense */
#define CMD_DISPENSE_STOP     0x1C   /* no payload, manual stop dispense */

/* ---- Alarm Types ---- */
#define ALARM_WATER_LOW     0x01
#define ALARM_GAS_HIGH      0x02
#define ALARM_TEMP_HIGH     0x03

/* ---- Dispense States ---- */
#define DISPENSE_IDLE       0
#define DISPENSE_RUNNING    1
#define DISPENSE_COMPLETE   2
#define DISPENSE_STOPPED    3
#define DISPENSE_STARTING   4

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

/**
 * @brief Build a frame for transmission.
 * @param cmd    CMD_ID
 * @param payload  payload data (can be NULL if len==0)
 * @param len    payload length (0~16)
 * @param out    output buffer, must be at least len+5 bytes
 * @return total frame length written to out
 */
uint8_t Comm_BuildFrame(uint8_t cmd, const uint8_t *payload, uint8_t len, uint8_t *out);

/**
 * @brief Initialize parser state.
 */
void Comm_InitParser(CommParser_t *parser);

/**
 * @brief Feed one byte to the parser.
 * @param parser  parser context
 * @param byte    received byte
 * @param out_frame  output frame when complete
 * @return 1=complete frame in out_frame, 0=still parsing, -1=error (frame discarded)
 */
int Comm_FeedByte(CommParser_t *parser, uint8_t byte, CommFrame_t *out_frame);

/**
 * @brief Feed a block of bytes (from DMA callback).
 *        Calls Comm_FeedByte for each byte; complete frames are put into rx_queue.
 * @param data   received data buffer
 * @param len    number of bytes
 */
void Comm_OnReceive(const uint8_t *data, uint16_t len);

#endif /* __COMM_PROTOCOL_H */
