#include "buzzer.h"

/* 打开蜂鸣器 */
void Buzzer_On(void)
{
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
}

/* 关闭蜂鸣器 */
void Buzzer_Off(void)
{
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
}

/* 获取蜂鸣器当前状态：1=开，0=关 */
uint8_t Buzzer_GetState(void)
{
    return (uint8_t)HAL_GPIO_ReadPin(BUZZER_PORT, BUZZER_PIN);
}
