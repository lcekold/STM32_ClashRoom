#ifndef __SUI101A.H__
#define __SUI101A.H__

#include "main.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

#define SUI101A_RX_BUFFER_SIZE 128

extern uint8_t sui101a_rx_buffer[SUI101A_RX_BUFFER_SIZE];
extern uint8_t sui101a_rx_data;          // 单字节接收缓存
extern volatile uint8_t sui101a_rx_len;  // 接收数据长度
extern volatile uint8_t sui101a_rx_ready;// 接收完成标志（中断置1，Get函数清0）

extern volatile double Vrms;
extern volatile double Irms;
extern volatile double PActive;
extern volatile double PowerFactor;
extern volatile double Frequency;
extern volatile double W_KWH;


uint8_t SUI_101A_Get(uint8_t adder);
void SUI101A_UART_RxCpltCallback();


#endif
