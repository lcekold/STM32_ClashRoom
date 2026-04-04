#ifndef __ESP8266_H_
#define __ESP8266_H_

#include "main.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>

/* ESP8266使用USART3 */
#define ESP8266_UART        huart3
#define ESP8266_UART_HandleTypeDef huart3

/* ESP8266复位引脚 PB1 */
#define ESP8266_RST_PORT    GPIOB
#define ESP8266_RST_PIN     GPIO_PIN_1

/* 接收缓冲区大小 */
#define ESP8266_RX_BUF_SIZE 512

/* AT指令应答超时（毫秒） */
#define ESP8266_TIMEOUT     3000
#define ESP8266_LONG_TIMEOUT 8000

/* 全局变量 */
extern uint8_t  esp8266_rx_data;              /* 单字节接收缓存 */
extern uint8_t  esp8266_rx_buffer[ESP8266_RX_BUF_SIZE]; /* 接收缓冲区 */
extern volatile uint16_t esp8266_rx_len;      /* 当前接收长度 */

/* NTP时间 —— 全局时钟变量 */
extern volatile uint8_t  ntp_hour;
extern volatile uint8_t  ntp_minute;
extern volatile uint8_t  ntp_second;
extern volatile uint8_t  ntp_time_valid;      /* 1=时间已同步 */

/* 基本接口 */
uint8_t ESP8266_Init(void);
uint8_t ESP8266_ConnectWiFi(const char *ssid, const char *password);
uint8_t ESP8266_ConnectTCP(const char *ip, uint16_t port);
uint8_t ESP8266_Send(uint8_t *data, uint16_t len);
uint8_t ESP8266_SendAT(const char *cmd, const char *expect, uint32_t timeout);

/* NTP时间获取 */
uint8_t ESP8266_NTP_GetTime(void);

/* 接收处理 */
void ESP8266_ClearBuffer(void);
void ESP8266_UART_RxCpltCallback(UART_HandleTypeDef *huart);

/* 时钟维持 —— 在SysTick中断中每秒调用一次 */
void NTP_TimeTick(void);

#endif
