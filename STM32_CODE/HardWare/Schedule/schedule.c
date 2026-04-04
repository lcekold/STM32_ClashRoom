#include "schedule.h"

/* 默认铃声时间表
 * 上午：08:00-12:00，下午：14:00-22:00
 * 每节课45分钟，课间10分钟，蜂鸣器响5秒
 */
static BellTime_t bell_times[] = {
    /* 上午 */
    { 8,  0}, { 8, 45},  /* 第1节 */
    { 8, 55}, { 9, 40},  /* 第2节 */
    { 9, 50}, {10, 35},  /* 第3节 */
    {10, 45}, {11, 30},  /* 第4节 */
    {11, 40}, {12,  0},  /* 第5节（到午休） */

    /* 下午 */
    {14,  0}, {14, 45},  /* 第6节 */
    {14, 55}, {15, 40},  /* 第7节 */
    {15, 50}, {16, 35},  /* 第8节 */
    {16, 45}, {17, 30},  /* 第9节 */

    /* 晚上 */
    {17, 40}, {18, 25},  /* 第10节 */
    {18, 35}, {19, 20},  /* 第11节 */
    {19, 30}, {20, 15},  /* 第12节 */
    {20, 25}, {21, 10},  /* 第13节 */
    {21, 20}, {22,  0},  /* 第14节（放学） */
};

static uint8_t bell_count;
static uint8_t buzzer_ringing = 0;       /* 蜂鸣器正在响 */
static uint32_t buzzer_start_tick = 0;   /* 蜂鸣器开始响的时刻 */
#define BUZZER_RING_DURATION  5000       /* 蜂鸣器响铃持续时间5秒 */

/* 记录上一次检查的分钟，防止同一分钟内重复触发 */
static uint8_t last_check_minute = 0xFF;

/*---------------------------------------------------------------------------
 * 初始化课表
 *---------------------------------------------------------------------------*/
void Schedule_Init(void)
{
    bell_count = sizeof(bell_times) / sizeof(bell_times[0]);
    buzzer_ringing = 0;
}

/*---------------------------------------------------------------------------
 * 在主循环中每秒调用，检查是否到了铃声时间
 *---------------------------------------------------------------------------*/
void Schedule_Check(void)
{
    uint8_t i;

    /* 如果NTP时间还没同步，跳过 */
    if(!ntp_time_valid) return;

    /* 如果蜂鸣器正在响，检查是否到了关闭时间 */
    if(buzzer_ringing)
    {
        if(HAL_GetTick() - buzzer_start_tick >= BUZZER_RING_DURATION)
        {
            Buzzer_Off();
            buzzer_ringing = 0;
        }
        return;
    }

    /* 防止同一分钟重复触发 */
    if(ntp_minute == last_check_minute) return;
    last_check_minute = ntp_minute;

    /* 检查当前时间是否匹配任一铃声时间点 */
    for(i = 0; i < bell_count; i++)
    {
        if(ntp_hour == bell_times[i].hour && ntp_minute == bell_times[i].minute)
        {
            /* 到点了，响铃5秒 */
            Buzzer_On();
            buzzer_ringing = 1;
            buzzer_start_tick = HAL_GetTick();
            return;
        }
    }
}
