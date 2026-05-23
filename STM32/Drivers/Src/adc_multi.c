#include "adc_multi.h"
#include "app_config.h"
#include "adc.h"

/* DMA buffer: [0]=waterlevel (CH3/PA3), [1]=gas (CH4/PC4) */
/* Must be uint32_t to match DMA_PDATAALIGN_WORD configuration */
static volatile uint32_t adc_buf[ADC_NUM_CHANNELS];

void ADC_Multi_Start(void)
{
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_buf, ADC_NUM_CHANNELS);
}

float ADC_GetWaterLevel(void)
{
    /* Convert 12-bit ADC to voltage (3.3V reference), then to percentage */
    float voltage = (float)adc_buf[0] * 3.3f / 4095.0f;
    /* Typical water level sensor: 0~3.3V → 0~100% */
    float level = voltage / 3.3f * 100.0f;
    if (level > 100.0f) level = 100.0f;
    if (level < 0.0f) level = 0.0f;
    return level;
}

float ADC_GetGasConcentration(void)
{
    /* MQ-2 sensor: convert ADC to voltage */
    float voltage = (float)adc_buf[1] * 3.3f / 4095.0f;
    return voltage;
}
