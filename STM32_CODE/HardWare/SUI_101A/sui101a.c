#include "sui101a.h"

uint8_t sui101a_rx_buffer[SUI101A_RX_BUFFER_SIZE];
uint8_t sui101a_rx_data;        // 单字节接收缓存
volatile uint8_t sui101a_rx_len = 0;   // 接收数据长度
volatile uint8_t sui101a_rx_ready = 0; // 接收完成标志

/* 电能参数*/
volatile double Vrms = 0;
volatile double Irms = 0;
volatile double PActive = 0;
volatile double PowerFactor = 0;
volatile double Frequency = 0;
volatile double W_KWH = 0;

uint8_t SUI_101A_Get(uint8_t adder)
{
    uint8_t rxlen = 0;
    uint8_t i = 0;
    uint8_t sum = 0;
    uint8_t n = 0;

    // 指令帧
    uint8_t CmdTxBuf[] = {0x55,0x55,0x01,0x02,0x00,0x00,0xAD};
    CmdTxBuf[2] = adder;
    CmdTxBuf[6] = CmdTxBuf[0]+CmdTxBuf[1]+CmdTxBuf[2]+CmdTxBuf[3]+CmdTxBuf[4]+CmdTxBuf[5];

    // 清空接收
    sui101a_rx_len = 0;
    sui101a_rx_ready = 0;
    memset(sui101a_rx_buffer, 0, SUI101A_RX_BUFFER_SIZE);

    // 发送指令
    HAL_UART_Transmit(&huart1, CmdTxBuf, sizeof(CmdTxBuf), 10);

    // 等待接收完成（最多 200ms）
    uint32_t tick = HAL_GetTick();
    while(!sui101a_rx_ready)
    {
        if(HAL_GetTick() - tick > 200)
        {
            return 2; // 超时
        }
    }

    rxlen = sui101a_rx_len;

    // 长度判断
    if(rxlen != (sui101a_rx_buffer[5] + 7))
    {
        return 3;
    }

    // 校验和
    sum = 0;
    for(i = 0; i < rxlen - 1; i++)
    {
        sum += sui101a_rx_buffer[i];
    }
    if(sum != sui101a_rx_buffer[rxlen - 1])
    {
        return 1;
    }

    // 数据解析
    Vrms        = (double)(((uint32_t)sui101a_rx_buffer[6] <<24)|((uint32_t)sui101a_rx_buffer[7] <<16)|((uint32_t)sui101a_rx_buffer[8] <<8)|((uint32_t)sui101a_rx_buffer[9] ))/1000.0;
    Irms        = (double)(((uint32_t)sui101a_rx_buffer[10]<<24)|((uint32_t)sui101a_rx_buffer[11]<<16)|((uint32_t)sui101a_rx_buffer[12]<<8)|((uint32_t)sui101a_rx_buffer[13]))/1000.0;
    PActive     = (double)(((uint32_t)sui101a_rx_buffer[14]<<24)|((uint32_t)sui101a_rx_buffer[15]<<16)|((uint32_t)sui101a_rx_buffer[16]<<8)|((uint32_t)sui101a_rx_buffer[17]))/1000.0;
    n = 18;
    PowerFactor = (double)(int32_t)(((int32_t)sui101a_rx_buffer[n]<<24)|((int32_t)sui101a_rx_buffer[n+1]<<16)|((int32_t)sui101a_rx_buffer[n+2]<<8)|((int32_t)sui101a_rx_buffer[n+3]))/10000.0; n+=4;
    Frequency   = (double)(((uint32_t)sui101a_rx_buffer[n]<<24)|((uint32_t)sui101a_rx_buffer[n+1]<<16)|((uint32_t)sui101a_rx_buffer[n+2]<<8)|((uint32_t)sui101a_rx_buffer[n+3]))/1000.0;  n+=4;
    W_KWH       = (double)(((uint32_t)sui101a_rx_buffer[n]<<24)|((uint32_t)sui101a_rx_buffer[n+1]<<16)|((uint32_t)sui101a_rx_buffer[n+2]<<8)|((uint32_t)sui101a_rx_buffer[n+3]))/10000.0;

    return 0;
}

void SUI101A_UART_RxCpltCallback()
{
    // 把收到的字节存入缓冲区
    if(sui101a_rx_len < SUI101A_RX_BUFFER_SIZE - 1)
    {
        sui101a_rx_buffer[sui101a_rx_len++] = sui101a_rx_data;
    }

    // 根据协议长度字段判断一帧是否接收完成
    // 帧格式：[0x55][0x55][addr][cmd][...][len][data×len][sum]
    // 完整帧长度 = len（buffer[5]）+ 7
    if(sui101a_rx_len >= 7 && sui101a_rx_len == (sui101a_rx_buffer[5] + 7))
    {
        sui101a_rx_ready = 1; // 通知主循环数据已就绪
    }

    // 继续开启下一次接收
    HAL_UART_Receive_IT(&huart1, &sui101a_rx_data, 1);
}