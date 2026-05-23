#include "relay.h"
#include "app_config.h"

/* PE14开漏输出，继电器模块低电平触发：LOW=ON, 高阻态(OD HIGH)=OFF */
void Relay_PumpOn(void)
{
    HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN, GPIO_PIN_RESET);  /* 拉低 → 继电器吸合 */
}

void Relay_PumpOff(void)
{
    HAL_GPIO_WritePin(PUMP_PORT, PUMP_PIN, GPIO_PIN_SET);    /* 高阻态 → 继电器模块内部上拉关断 */
}

void Relay_PumpToggle(void)
{
    HAL_GPIO_TogglePin(PUMP_PORT, PUMP_PIN);
}
