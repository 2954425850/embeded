#include "hx711.h"
#include "app_config.h"
#include "cmsis_os.h"
#include <limits.h>

static int32_t offset = 0;
static float scale = 460.0f;  /* AD差值→克，与C51参考一致，可根据实际标定调整 */

static void HX711_SCK_High(void) { HAL_GPIO_WritePin(HX711_SCK_PORT, HX711_SCK_PIN, GPIO_PIN_SET); }
static void HX711_SCK_Low(void)  { HAL_GPIO_WritePin(HX711_SCK_PORT, HX711_SCK_PIN, GPIO_PIN_RESET); }
static uint8_t HX711_DT_Read(void) { return HAL_GPIO_ReadPin(HX711_DT_PORT, HX711_DT_PIN); }

static void delay_us(uint32_t us)
{
    volatile uint32_t count = us * 42;
    while (count--);
}

void HX711_Init(void)
{
    HX711_SCK_Low();
    osDelay(200);
}

int32_t HX711_ReadRaw(void)
{
    int32_t data = 0;

    /* Wait for DT to go low (data ready) */
    uint32_t timeout = 100000;
    while (HX711_DT_Read() && timeout--) {
        delay_us(1);
    }
    if (timeout == 0) return INT32_MIN;  /* timeout sentinel */

    /* Clock out 24 bits, read on SCK rising edge (matches C51 reference) */
    for (int i = 0; i < 24; i++) {
        HX711_SCK_High();
        data <<= 1;
        delay_us(1);
        HX711_SCK_Low();
        if (HX711_DT_Read()) data |= 1;
        delay_us(1);
    }

    /* 25th clock pulse: select gain 128 for next conversion */
    HX711_SCK_High();
    data ^= 0x800000;  /* XOR bit23: 转换为有符号值（与C51参考一致） */
    delay_us(1);
    HX711_SCK_Low();
    delay_us(1);

    return data;
}

void HX711_Tare(void)
{
    /* 丢弃前几次不稳定读数，取20次平均 */
    HX711_ReadRaw();
    HX711_ReadRaw();
    HX711_ReadRaw();

    int32_t sum = 0;
    int valid = 0;
    for (int i = 0; i < 20; i++) {
        int32_t val = HX711_ReadRaw();
        if (val != INT32_MIN) {
            sum += val;
            valid++;
        }
        osDelay(50);
    }
    if (valid > 0) offset = sum / valid;
}

float HX711_ReadWeight(void)
{
    int32_t raw = HX711_ReadRaw();
    if (raw == INT32_MIN) return 0.0f;  /* 读取超时 */
    float weight = (float)(raw - offset) / scale;
    if (weight < 0.0f) weight = 0.0f;  /* 负值截断 */
    return weight;
}

void HX711_SetScale(float s)
{
    if (s != 0.0f) scale = s;
}
