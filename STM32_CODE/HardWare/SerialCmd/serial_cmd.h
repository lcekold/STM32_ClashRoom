#ifndef __SERIAL_CMD_H_
#define __SERIAL_CMD_H_

#include "main.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

/* USART2 接收缓冲区大小 */
#define SERIAL_RX_BUF_SIZE  512

/* 全局变量 */
extern uint8_t  serial_rx_data;              /* 单字节接收缓存 */
extern uint8_t  serial_rx_buffer[SERIAL_RX_BUF_SIZE];
extern volatile uint16_t serial_rx_len;
extern volatile uint8_t  serial_rx_ready;    /* 收到完整一行（\n结尾） */

/* 初始化串口命令模块（开启USART2中断接收） */
void SerialCmd_Init(void);

/* 主循环中调用，处理接收到的JSON指令 */
void SerialCmd_Process(void);

/* 向QT客户端发送传感器JSON数据 */
void SerialCmd_SendSensorData(void);

/* USART2中断回调 */
void SerialCmd_UART_RxCpltCallback(void);

#endif
