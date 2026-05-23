/**
  * MAX31865 RTD-to-Digital Converter Driver
  * Ported from reference implementation, adapted for FreeRTOS
  */

#include "max31865.h"
#include "app_config.h"
#include "spi.h"
#include "cmsis_os.h"
#include <math.h>

/* ---- Global device instance (used by simple wrapper API) ---- */
static MAX31865_t g_max31865;

/* ---- Forward declarations ---- */
static void MAX31865_DevSetWires(MAX31865_t *dev, MAX31865_NumWires_t wires);
static void MAX31865_DevEnableBias(MAX31865_t *dev, bool enable);
static void MAX31865_DevAutoConvert(MAX31865_t *dev, bool enable);

/* ---- Private SPI Helpers ---- */

static void MAX31865_CS_Select(MAX31865_t *dev)
{
    HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_RESET);
}

static void MAX31865_CS_Deselect(MAX31865_t *dev)
{
    HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_SET);
}

static uint8_t MAX31865_ReadRegister8(MAX31865_t *dev, uint8_t addr)
{
    uint8_t tx_data = addr & 0x7F;
    uint8_t rx_data = 0;

    MAX31865_CS_Select(dev);
    HAL_SPI_Transmit(dev->hspi, &tx_data, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(dev->hspi, &rx_data, 1, HAL_MAX_DELAY);
    MAX31865_CS_Deselect(dev);

    return rx_data;
}

static uint16_t MAX31865_ReadRegister16(MAX31865_t *dev, uint8_t addr)
{
    uint8_t tx_data = addr & 0x7F;
    uint8_t rx_data[2] = {0, 0};

    MAX31865_CS_Select(dev);
    HAL_SPI_Transmit(dev->hspi, &tx_data, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(dev->hspi, rx_data, 2, HAL_MAX_DELAY);
    MAX31865_CS_Deselect(dev);

    return (uint16_t)(rx_data[0] << 8 | rx_data[1]);
}

static void MAX31865_WriteRegister8(MAX31865_t *dev, uint8_t addr, uint8_t data)
{
    uint8_t tx_buf[2];
    tx_buf[0] = addr | 0x80;
    tx_buf[1] = data;

    MAX31865_CS_Select(dev);
    HAL_SPI_Transmit(dev->hspi, tx_buf, 2, HAL_MAX_DELAY);
    MAX31865_CS_Deselect(dev);
}

/* ---- Struct-based API (from reference) ---- */

void MAX31865_DevInit(MAX31865_t *dev, SPI_HandleTypeDef *hspi, GPIO_TypeDef *cs_port, uint16_t cs_pin, MAX31865_NumWires_t wires, float rtd_nominal, float ref_resistor)
{
    dev->hspi = hspi;
    dev->cs_port = cs_port;
    dev->cs_pin = cs_pin;
    dev->num_wires = wires;
    dev->rtd_nominal = rtd_nominal;
    dev->ref_resistor = ref_resistor;
}

bool MAX31865_Begin(MAX31865_t *dev)
{
    MAX31865_CS_Deselect(dev);

    MAX31865_DevSetWires(dev, dev->num_wires);

    /* Enable 50Hz notch filter (China mains = 50Hz) */
    uint8_t cfg = MAX31865_ReadRegister8(dev, MAX31865_CONFIG_REG);
    cfg |= MAX31865_CONFIG_FILT50HZ;
    MAX31865_WriteRegister8(dev, MAX31865_CONFIG_REG, cfg);

    MAX31865_DevEnableBias(dev, false);
    MAX31865_DevAutoConvert(dev, false);
    MAX31865_DevClearFault(dev);

    return true;
}

uint8_t MAX31865_DevReadFault(MAX31865_t *dev)
{
    return MAX31865_ReadRegister8(dev, MAX31865_FAULTSTAT_REG);
}

void MAX31865_DevClearFault(MAX31865_t *dev)
{
    uint8_t t = MAX31865_ReadRegister8(dev, MAX31865_CONFIG_REG);
    t &= ~0x2C;
    t |= MAX31865_CONFIG_FAULTSTAT;
    MAX31865_WriteRegister8(dev, MAX31865_CONFIG_REG, t);
}

static void MAX31865_DevSetWires(MAX31865_t *dev, MAX31865_NumWires_t wires)
{
    uint8_t t = MAX31865_ReadRegister8(dev, MAX31865_CONFIG_REG);
    if (wires == MAX31865_3WIRE) {
        t |= MAX31865_CONFIG_3WIRE;
    } else {
        t &= ~MAX31865_CONFIG_3WIRE;
    }
    MAX31865_WriteRegister8(dev, MAX31865_CONFIG_REG, t);
}

static void MAX31865_DevEnableBias(MAX31865_t *dev, bool enable)
{
    uint8_t t = MAX31865_ReadRegister8(dev, MAX31865_CONFIG_REG);
    if (enable) {
        t |= MAX31865_CONFIG_BIAS;
    } else {
        t &= ~MAX31865_CONFIG_BIAS;
    }
    MAX31865_WriteRegister8(dev, MAX31865_CONFIG_REG, t);
}

static void MAX31865_DevAutoConvert(MAX31865_t *dev, bool enable)
{
    uint8_t t = MAX31865_ReadRegister8(dev, MAX31865_CONFIG_REG);
    if (enable) {
        t |= MAX31865_CONFIG_MODEAUTO;
    } else {
        t &= ~MAX31865_CONFIG_MODEAUTO;
    }
    MAX31865_WriteRegister8(dev, MAX31865_CONFIG_REG, t);
}

uint16_t MAX31865_DevReadRTD(MAX31865_t *dev)
{
    MAX31865_DevClearFault(dev);
    MAX31865_DevEnableBias(dev, true);
    osDelay(10);

    uint8_t t = MAX31865_ReadRegister8(dev, MAX31865_CONFIG_REG);
    t |= MAX31865_CONFIG_1SHOT;
    MAX31865_WriteRegister8(dev, MAX31865_CONFIG_REG, t);
    osDelay(65);

    uint16_t rtd = MAX31865_ReadRegister16(dev, MAX31865_RTDMSB_REG);

    /* Bit 0 is the fault bit, remove it */
    rtd >>= 1;

    return rtd;
}

uint16_t MAX31865_DevReadRTDValid(MAX31865_t *dev, uint8_t *fault_out)
{
    /* Check fault register first - 0xFF means SPI bus error */
    uint8_t fault = MAX31865_DevReadFault(dev);
    if (fault_out) *fault_out = fault;

    if (fault == 0xFF) {
        MAX31865_DevClearFault(dev);
        return 0; /* invalid, caller must check fault_out */
    }

    MAX31865_DevClearFault(dev);
    MAX31865_DevEnableBias(dev, true);
    osDelay(10);

    uint8_t t = MAX31865_ReadRegister8(dev, MAX31865_CONFIG_REG);
    t |= MAX31865_CONFIG_1SHOT;
    MAX31865_WriteRegister8(dev, MAX31865_CONFIG_REG, t);
    osDelay(65);

    uint16_t rtd = MAX31865_ReadRegister16(dev, MAX31865_RTDMSB_REG);

    /* Bit 0 is the fault bit, remove it */
    rtd >>= 1;

    /* 0x7FFF (32767) = all 1s, definitely invalid */
    if (rtd >= 32767) {
        if (fault_out) *fault_out = 0xFF;
        return 0;
    }

    /* Update fault from post-conversion read */
    fault = MAX31865_DevReadFault(dev);
    if (fault_out) *fault_out = fault;

    return rtd;
}

float MAX31865_DevTemperature(MAX31865_t *dev)
{
    return MAX31865_DevTemperatureWithRaw(dev, NULL);
}

static float MAX31865_CalcTemp(MAX31865_t *dev, float Rt)
{
    float Z1 = -RTD_A;
    float Z2 = RTD_A * RTD_A - (4.0f * RTD_B);
    float Z3 = (4.0f * RTD_B) / dev->rtd_nominal;
    float Z4 = 2.0f * RTD_B;

    float temp = Z2 + (Z3 * Rt);
    temp = (sqrtf(temp) + Z1) / Z4;

    if (temp >= 0.0f) return temp * 1.10485f - 4.9608f;

    /* Negative temperature polynomial fit */
    float rpoly = Rt;
    temp = -242.02f;
    temp += 2.2228f * rpoly;
    rpoly *= Rt;
    temp += 2.5859e-3f * rpoly;
    rpoly *= Rt;
    temp -= 4.8260e-6f * rpoly;
    rpoly *= Rt;
    temp -= 2.8183e-8f * rpoly;
    rpoly *= Rt;
    temp += 1.5243e-10f * rpoly;

    return temp;
}

float MAX31865_DevTemperatureWithRaw(MAX31865_t *dev, uint16_t *raw_out)
{
    uint16_t raw = MAX31865_DevReadRTD(dev);
    if (raw_out) *raw_out = raw;

    float Rt = (float)raw / 32768.0f * dev->ref_resistor;
    return MAX31865_CalcTemp(dev, Rt);
}

float MAX31865_DevTemperatureValid(MAX31865_t *dev, uint16_t *raw_out, uint8_t *fault_out)
{
    uint16_t raw = MAX31865_DevReadRTDValid(dev, fault_out);
    if (raw_out) *raw_out = raw;

    if (raw == 0 && fault_out && *fault_out != 0) return NAN;

    float Rt = (float)raw / 32768.0f * dev->ref_resistor;
    return MAX31865_CalcTemp(dev, Rt);
}

/* ---- Simple wrapper API (backward compatible) ---- */

void MAX31865_Init(void)
{
    MAX31865_DevInit(&g_max31865, &hspi1, MAX31865_CS_PORT, MAX31865_CS_PIN,
                     MAX31865_3WIRE, 100.0f, 430.0f);
    MAX31865_Begin(&g_max31865);
}

float MAX31865_ReadTemp(void)
{
    return MAX31865_DevTemperature(&g_max31865);
}

float MAX31865_ReadTempWithRaw(uint16_t *raw_out)
{
    return MAX31865_DevTemperatureWithRaw(&g_max31865, raw_out);
}

float MAX31865_ReadTempValid(uint16_t *raw_out, uint8_t *fault_out)
{
    return MAX31865_DevTemperatureValid(&g_max31865, raw_out, fault_out);
}

uint16_t MAX31865_ReadRaw(void)
{
    return MAX31865_DevReadRTD(&g_max31865);
}

uint8_t MAX31865_ReadFault(void)
{
    return MAX31865_DevReadFault(&g_max31865);
}

void MAX31865_ClearFault(void)
{
    MAX31865_DevClearFault(&g_max31865);
}
