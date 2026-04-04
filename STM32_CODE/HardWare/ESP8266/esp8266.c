#include "esp8266.h"
#include "delay.h"

/* 接收相关变量 */
uint8_t  esp8266_rx_data;
uint8_t  esp8266_rx_buffer[ESP8266_RX_BUF_SIZE];
volatile uint16_t esp8266_rx_len = 0;

/* NTP时间变量 */
volatile uint8_t  ntp_hour   = 0;
volatile uint8_t  ntp_minute = 0;
volatile uint8_t  ntp_second = 0;
volatile uint8_t  ntp_time_valid = 0;

/*---------------------------------------------------------------------------
 * 清空接收缓冲区
 *---------------------------------------------------------------------------*/
void ESP8266_ClearBuffer(void)
{
    esp8266_rx_len = 0;
    memset(esp8266_rx_buffer, 0, ESP8266_RX_BUF_SIZE);
}

/*---------------------------------------------------------------------------
 * USART3 中断回调 —— 逐字节存入缓冲区
 *---------------------------------------------------------------------------*/
void ESP8266_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART3)
    {
        if(esp8266_rx_len < ESP8266_RX_BUF_SIZE - 1)
        {
            esp8266_rx_buffer[esp8266_rx_len++] = esp8266_rx_data;
            esp8266_rx_buffer[esp8266_rx_len] = '\0';
        }
        HAL_UART_Receive_IT(&huart3, &esp8266_rx_data, 1);
    }
}

/*---------------------------------------------------------------------------
 * 发送AT指令并等待期望应答
 * 返回: 0=成功, 1=超时
 *---------------------------------------------------------------------------*/
uint8_t ESP8266_SendAT(const char *cmd, const char *expect, uint32_t timeout)
{
    uint32_t tick;

    ESP8266_ClearBuffer();

    /* 发送AT指令 */
    HAL_UART_Transmit(&huart3, (uint8_t *)cmd, strlen(cmd), 100);
    HAL_UART_Transmit(&huart3, (uint8_t *)"\r\n", 2, 10);

    /* 等待期望应答 */
    tick = HAL_GetTick();
    while(HAL_GetTick() - tick < timeout)
    {
        if(strstr((char *)esp8266_rx_buffer, expect) != NULL)
        {
            return 0;
        }
    }
    return 1;
}

/*---------------------------------------------------------------------------
 * 硬件复位ESP8266
 *---------------------------------------------------------------------------*/
static void ESP8266_HardReset(void)
{
    HAL_GPIO_WritePin(ESP8266_RST_PORT, ESP8266_RST_PIN, GPIO_PIN_RESET);
    delay_ms(100);
    HAL_GPIO_WritePin(ESP8266_RST_PORT, ESP8266_RST_PIN, GPIO_PIN_SET);
    delay_ms(2000);
}

/*---------------------------------------------------------------------------
 * 初始化ESP8266：复位 → 关闭回显 → 设置Station模式
 * 返回: 0=成功, 1=失败
 *---------------------------------------------------------------------------*/
uint8_t ESP8266_Init(void)
{
    /* 开启串口3中断接收 */
    HAL_UART_Receive_IT(&huart3, &esp8266_rx_data, 1);

    /* 硬件复位 */
    ESP8266_HardReset();
    ESP8266_ClearBuffer();

    /* 测试AT通信 */
    if(ESP8266_SendAT("AT", "OK", ESP8266_TIMEOUT) != 0)
        return 1;

    /* 关闭回显 */
    ESP8266_SendAT("ATE0", "OK", ESP8266_TIMEOUT);

    /* 设置为Station模式 */
    if(ESP8266_SendAT("AT+CWMODE=1", "OK", ESP8266_TIMEOUT) != 0)
        return 1;

    return 0;
}

/*---------------------------------------------------------------------------
 * 连接WiFi
 * 返回: 0=成功, 1=失败
 *---------------------------------------------------------------------------*/
uint8_t ESP8266_ConnectWiFi(const char *ssid, const char *password)
{
    char cmd[128];

    snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"", ssid, password);

    if(ESP8266_SendAT(cmd, "OK", ESP8266_LONG_TIMEOUT) != 0)
        return 1;

    return 0;
}

/*---------------------------------------------------------------------------
 * 建立TCP连接
 * 返回: 0=成功, 1=失败
 *---------------------------------------------------------------------------*/
uint8_t ESP8266_ConnectTCP(const char *ip, uint16_t port)
{
    char cmd[128];

    snprintf(cmd, sizeof(cmd), "AT+CIPSTART=\"TCP\",\"%s\",%d", ip, port);

    if(ESP8266_SendAT(cmd, "CONNECT", ESP8266_LONG_TIMEOUT) != 0)
        return 1;

    return 0;
}

/*---------------------------------------------------------------------------
 * 通过TCP发送数据（透传前使用CIPSEND）
 * 返回: 0=成功, 1=失败
 *---------------------------------------------------------------------------*/
uint8_t ESP8266_Send(uint8_t *data, uint16_t len)
{
    char cmd[32];

    snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%d", len);

    /* 发送CIPSEND指令，等待 > 提示符 */
    if(ESP8266_SendAT(cmd, ">", ESP8266_TIMEOUT) != 0)
        return 1;

    /* 发送实际数据 */
    ESP8266_ClearBuffer();
    HAL_UART_Transmit(&huart3, data, len, 500);

    /* 等待SEND OK */
    uint32_t tick = HAL_GetTick();
    while(HAL_GetTick() - tick < ESP8266_TIMEOUT)
    {
        if(strstr((char *)esp8266_rx_buffer, "SEND OK") != NULL)
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------
 * 通过AT+CIPSNTPCFG和AT+CIPSNTPTIME获取NTP时间
 * 解析时间字符串中的 HH:MM:SS 部分
 * 返回: 0=成功, 1=失败
 *---------------------------------------------------------------------------*/
uint8_t ESP8266_NTP_GetTime(void)
{
    char *p;

    /* 配置SNTP：时区+8，使用NTP服务器 */
    if(ESP8266_SendAT("AT+CIPSNTPCFG=1,8,\"ntp.aliyun.com\"", "OK", ESP8266_TIMEOUT) != 0)
        return 1;

    delay_ms(2000);  /* 等待NTP同步完成 */

    /* 查询NTP时间 */
    if(ESP8266_SendAT("AT+CIPSNTPTIME?", "OK", ESP8266_TIMEOUT) != 0)
        return 1;

    /* 应答格式示例：+CIPSNTPTIME:Mon Jun 02 14:30:45 2025
     * 从中提取 HH:MM:SS */
    p = strstr((char *)esp8266_rx_buffer, ":");
    if(p == NULL) return 1;

    /* 跳过 "+CIPSNTPTIME:" 前缀，找到时间部分 HH:MM:SS
     * 时间格式中 "HH:MM:SS" 在日期字符串中的位置不固定，
     * 但一般格式为 "Day Mon DD HH:MM:SS YYYY"
     * 我们搜索 "XX:XX:XX" 模式 */
    p = (char *)esp8266_rx_buffer;
    /* 在缓冲区中查找时间模式 */
    while(*p)
    {
        /* 寻找 HH:MM:SS 格式（两位数字:两位数字:两位数字） */
        if(p[2] == ':' && p[5] == ':' &&
           p[0] >= '0' && p[0] <= '2' &&
           p[1] >= '0' && p[1] <= '9' &&
           p[3] >= '0' && p[3] <= '5' &&
           p[6] >= '0' && p[6] <= '5')
        {
            ntp_hour   = (p[0] - '0') * 10 + (p[1] - '0');
            ntp_minute = (p[3] - '0') * 10 + (p[4] - '0');
            ntp_second = (p[6] - '0') * 10 + (p[7] - '0');
            ntp_time_valid = 1;
            return 0;
        }
        p++;
    }

    return 1;
}

/*---------------------------------------------------------------------------
 * NTP时钟维持 —— 每秒调用一次（放在SysTick回调或主循环1秒定时中）
 *---------------------------------------------------------------------------*/
void NTP_TimeTick(void)
{
    if(!ntp_time_valid) return;

    ntp_second++;
    if(ntp_second >= 60)
    {
        ntp_second = 0;
        ntp_minute++;
        if(ntp_minute >= 60)
        {
            ntp_minute = 0;
            ntp_hour++;
            if(ntp_hour >= 24)
            {
                ntp_hour = 0;
            }
        }
    }
}
