#include "fan.h"

/* 打开风扇（继电器吸合） */
void Fan_On(void)
{
    HAL_GPIO_WritePin(FAN_PORT, FAN_PIN, GPIO_PIN_SET);
}

/* 关闭风扇（继电器断开） */
void Fan_Off(void)
{
    HAL_GPIO_WritePin(FAN_PORT, FAN_PIN, GPIO_PIN_RESET);
}

/* 获取风扇当前状态：1=开，0=关 */
uint8_t Fan_GetState(void)
{
    return (uint8_t)HAL_GPIO_ReadPin(FAN_PORT, FAN_PIN);
}
