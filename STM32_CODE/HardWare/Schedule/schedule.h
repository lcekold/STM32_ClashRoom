#ifndef __SCHEDULE_H_
#define __SCHEDULE_H_

#include "main.h"
#include "buzzer.h"
#include "esp8266.h"

/* 最大铃声时间点数量 */
#define SCHEDULE_MAX_BELLS  30

/* 铃声时间点结构 */
typedef struct {
    uint8_t hour;
    uint8_t minute;
} BellTime_t;

/* 初始化默认课表铃声 */
void Schedule_Init(void);

/* 主循环中每秒调用一次，检查是否需要响铃 */
void Schedule_Check(void);

#endif
