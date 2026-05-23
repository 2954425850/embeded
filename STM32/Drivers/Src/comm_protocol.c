#include "comm_protocol.h"
#include "app_config.h"
#include "usart.h"
#include <string.h>

/* RX queue defined in freertos.c, declared extern in app_config.h */

uint8_t Comm_BuildFrame(uint8_t cmd, const uint8_t *payload, uint8_t len, uint8_t *out)
{
    if (len > FRAME_MAX_PAYLOAD) len = FRAME_MAX_PAYLOAD;

    uint8_t idx = 0;
    out[idx++] = FRAME_HEAD;
    out[idx++] = cmd;
    out[idx++] = len;

    uint8_t xor_val = cmd ^ len;
    for (uint8_t i = 0; i < len; i++) {
        out[idx++] = payload[i];
        xor_val ^= payload[i];
    }

    out[idx++] = xor_val;
    out[idx++] = FRAME_TAIL;
    return idx;
}

void Comm_InitParser(CommParser_t *parser)
{
    parser->state = PARSE_WAIT_HEAD;
    parser->data_idx = 0;
    parser->xor_val = 0;
}

int Comm_FeedByte(CommParser_t *parser, uint8_t byte, CommFrame_t *out_frame)
{
    switch (parser->state) {
    case PARSE_WAIT_HEAD:
        if (byte == FRAME_HEAD) {
            parser->state = PARSE_READ_CMD;
            parser->xor_val = 0;
        }
        break;

    case PARSE_READ_CMD:
        parser->frame.cmd = byte;
        parser->xor_val = byte;
        parser->state = PARSE_READ_LEN;
        break;

    case PARSE_READ_LEN:
        parser->frame.len = byte;
        parser->xor_val ^= byte;
        parser->data_idx = 0;
        if (byte == 0) {
            parser->state = PARSE_READ_XOR;
        } else if (byte <= FRAME_MAX_PAYLOAD) {
            parser->state = PARSE_READ_DATA;
        } else {
            /* Invalid length, reset */
            parser->state = PARSE_WAIT_HEAD;
            return -1;
        }
        break;

    case PARSE_READ_DATA:
        parser->frame.data[parser->data_idx++] = byte;
        parser->xor_val ^= byte;
        if (parser->data_idx >= parser->frame.len) {
            parser->state = PARSE_READ_XOR;
        }
        break;

    case PARSE_READ_XOR:
        if (byte == parser->xor_val) {
            parser->state = PARSE_READ_TAIL;
        } else {
            /* Checksum error */
            parser->state = PARSE_WAIT_HEAD;
            return -1;
        }
        break;

    case PARSE_READ_TAIL:
        parser->state = PARSE_WAIT_HEAD;
        if (byte == FRAME_TAIL) {
            memcpy(out_frame, &parser->frame, sizeof(CommFrame_t));
            return 1;  /* Complete frame */
        }
        return -1;  /* Bad tail */

    default:
        parser->state = PARSE_WAIT_HEAD;
        break;
    }
    return 0;  /* Still parsing */
}

void Comm_OnReceive(const uint8_t *data, uint16_t len)
{
    static CommParser_t parser;
    static uint8_t parser_inited = 0;

    if (!parser_inited) {
        Comm_InitParser(&parser);
        parser_inited = 1;
    }

    CommFrame_t frame;
    for (uint16_t i = 0; i < len; i++) {
        int ret = Comm_FeedByte(&parser, data[i], &frame);
        if (ret == 1) {
            osMessageQueuePut(Comm_RxQueueHandle, &frame, 0, 0);
        }
    }
}
