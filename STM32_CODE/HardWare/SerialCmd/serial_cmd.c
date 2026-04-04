#include "serial_cmd.h"
#include "cJSON.h"
#include "buzzer.h"
#include "fan.h"
#include "dht11.h"
#include "mq2.h"
#include "sui101a.h"
#include "esp8266.h"

/* USART2 接收变量 */
uint8_t  serial_rx_data;
uint8_t  serial_rx_buffer[SERIAL_RX_BUF_SIZE];
volatile uint16_t serial_rx_len = 0;
volatile uint8_t  serial_rx_ready = 0;

/*---------------------------------------------------------------------------
 * 初始化串口命令模块
 *---------------------------------------------------------------------------*/
void SerialCmd_Init(void)
{
    serial_rx_len = 0;
    serial_rx_ready = 0;
    HAL_UART_Receive_IT(&huart2, &serial_rx_data, 1);
}

/*---------------------------------------------------------------------------
 * USART2 中断回调 —— 逐字节接收，以'\n'为一帧结束
 *---------------------------------------------------------------------------*/
void SerialCmd_UART_RxCpltCallback(void)
{
    if(serial_rx_data == '\n')
    {
        serial_rx_buffer[serial_rx_len] = '\0';
        serial_rx_ready = 1;
    }
    else if(serial_rx_data != '\r')
    {
        if(serial_rx_len < SERIAL_RX_BUF_SIZE - 1)
        {
            serial_rx_buffer[serial_rx_len++] = serial_rx_data;
        }
    }
    HAL_UART_Receive_IT(&huart2, &serial_rx_data, 1);
}

/*---------------------------------------------------------------------------
 * 处理接收到的JSON控制指令
 * 格式: {"cmd":"fan","val":1} 或 {"cmd":"buzzer","val":1}
 *---------------------------------------------------------------------------*/
void SerialCmd_Process(void)
{
    cJSON *root, *cmd, *val;

    if(!serial_rx_ready) return;

    root = cJSON_Parse((char *)serial_rx_buffer);
    if(root != NULL)
    {
        cmd = cJSON_GetObjectItem(root, "cmd");
        val = cJSON_GetObjectItem(root, "val");

        if(cmd != NULL && val != NULL && cJSON_IsString(cmd) && cJSON_IsNumber(val))
        {
            if(strcmp(cmd->valuestring, "fan") == 0)
            {
                if(val->valueint) Fan_On();
                else Fan_Off();
            }
            else if(strcmp(cmd->valuestring, "buzzer") == 0)
            {
                if(val->valueint) Buzzer_On();
                else Buzzer_Off();
            }
        }
        cJSON_Delete(root);
    }

    /* 清空缓冲区，准备接收下一条 */
    serial_rx_len = 0;
    serial_rx_ready = 0;
    memset(serial_rx_buffer, 0, SERIAL_RX_BUF_SIZE);
}

/*---------------------------------------------------------------------------
 * 向QT客户端发送传感器JSON数据（通过USART2）
 * 使用sprintf直接拼接JSON，避免cJSON动态内存分配（堆太小会导致malloc失败）
 *---------------------------------------------------------------------------*/
void SerialCmd_SendSensorData(void)
{
    static char json_buf[256];
    int len;

    len = snprintf(json_buf, sizeof(json_buf),
        "{\"temp\":%d,\"humi\":%d,\"smoke\":%.1f,"
        "\"vrms\":%.1f,\"irms\":%.3f,\"power\":%.1f,"
        "\"pf\":%.2f,\"freq\":%.1f,\"kwh\":%.2f,"
        "\"fan\":%d,\"buzzer\":%d}\n",
        DHT11_Data.temp_int, DHT11_Data.humi_int, MQ2_Quality,
        Vrms, Irms, PActive,
        PowerFactor, Frequency, W_KWH,
        Fan_GetState(), Buzzer_GetState());

    if(len > 0 && len < (int)sizeof(json_buf))
    {
        HAL_UART_Transmit(&huart2, (uint8_t *)json_buf, len, 200);
    }
}
