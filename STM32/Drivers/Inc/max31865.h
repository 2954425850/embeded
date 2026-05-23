#ifndef __MAX31865_H
#define __MAX31865_H

#include "main.h"
#include <stdbool.h>

/* Configuration Register Bits */
#define MAX31865_CONFIG_REG            0x00
#define MAX31865_CONFIG_BIAS           0x80
#define MAX31865_CONFIG_MODEAUTO       0x40
#define MAX31865_CONFIG_MODEOFF        0x00
#define MAX31865_CONFIG_1SHOT          0x20
#define MAX31865_CONFIG_3WIRE          0x10
#define MAX31865_CONFIG_24WIRE         0x00
#define MAX31865_CONFIG_FAULTSTAT      0x02
#define MAX31865_CONFIG_FILT50HZ       0x01
#define MAX31865_CONFIG_FILT60HZ       0x00

/* Register Addresses */
#define MAX31865_RTDMSB_REG           0x01
#define MAX31865_RTDLSB_REG           0x02
#define MAX31865_HFAULTMSB_REG        0x03
#define MAX31865_HFAULTLSB_REG        0x04
#define MAX31865_LFAULTMSB_REG        0x05
#define MAX31865_LFAULTLSB_REG        0x06
#define MAX31865_FAULTSTAT_REG        0x07

/* Fault Status Bits */
#define MAX31865_FAULT_HIGHTHRESH     0x80
#define MAX31865_FAULT_LOWTHRESH      0x40
#define MAX31865_FAULT_REFINLOW       0x20
#define MAX31865_FAULT_REFINHIGH      0x10
#define MAX31865_FAULT_RTDINLOW       0x08
#define MAX31865_FAULT_OVUV           0x04

/* RTD Constants */
#define RTD_A 3.9083e-3f
#define RTD_B -5.775e-7f

typedef enum {
  MAX31865_2WIRE = 0,
  MAX31865_3WIRE = 1,
  MAX31865_4WIRE = 0
} MAX31865_NumWires_t;

typedef struct {
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
    float rtd_nominal;
    float ref_resistor;
    MAX31865_NumWires_t num_wires;
} MAX31865_t;

/* Struct-based API (from reference) */
void MAX31865_DevInit(MAX31865_t *dev, SPI_HandleTypeDef *hspi, GPIO_TypeDef *cs_port, uint16_t cs_pin, MAX31865_NumWires_t wires, float rtd_nominal, float ref_resistor);
bool MAX31865_Begin(MAX31865_t *dev);
uint8_t MAX31865_DevReadFault(MAX31865_t *dev);
void MAX31865_DevClearFault(MAX31865_t *dev);
uint16_t MAX31865_DevReadRTD(MAX31865_t *dev);
float MAX31865_DevTemperature(MAX31865_t *dev);
float MAX31865_DevTemperatureWithRaw(MAX31865_t *dev, uint16_t *raw_out);
float MAX31865_DevTemperatureValid(MAX31865_t *dev, uint16_t *raw_out, uint8_t *fault_out);
uint16_t MAX31865_DevReadRTDValid(MAX31865_t *dev, uint8_t *fault_out);

/* Simple wrapper API (backward compatible with freertos.c) */
void MAX31865_Init(void);
float MAX31865_ReadTemp(void);
float MAX31865_ReadTempWithRaw(uint16_t *raw_out);
float MAX31865_ReadTempValid(uint16_t *raw_out, uint8_t *fault_out);
uint16_t MAX31865_ReadRaw(void);
uint8_t MAX31865_ReadFault(void);
void MAX31865_ClearFault(void);

#endif /* __MAX31865_H */
