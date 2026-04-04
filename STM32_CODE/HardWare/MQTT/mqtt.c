#include "mqtt.h"

volatile uint8_t mqtt_connected = 0;

/* MQTT接收缓冲区（复用ESP8266的缓冲区） */
static uint8_t mqtt_tx_buf[512];

/*---------------------------------------------------------------------------
 * 构造并发送MQTT CONNECT报文
 * 协议: MQTT 3.1.1, QoS 0, Clean Session
 * 返回: 0=成功(收到CONNACK), 1=失败
 *---------------------------------------------------------------------------*/
uint8_t MQTT_Connect(const char *clientId)
{
    uint16_t len;
    uint16_t clientIdLen = strlen(clientId);
    uint16_t remainLen;
    uint16_t pos = 0;

    /* 可变头(10字节) + Payload(2字节长度前缀 + clientId长度) */
    remainLen = 10 + 2 + clientIdLen;

    /* 固定头 */
    mqtt_tx_buf[pos++] = 0x10;  /* CONNECT */

    /* 剩余长度编码 */
    if(remainLen < 128)
    {
        mqtt_tx_buf[pos++] = remainLen;
    }
    else
    {
        mqtt_tx_buf[pos++] = (remainLen % 128) | 0x80;
        mqtt_tx_buf[pos++] = remainLen / 128;
    }

    /* 可变头: 协议名 "MQTT" */
    mqtt_tx_buf[pos++] = 0x00;
    mqtt_tx_buf[pos++] = 0x04;
    mqtt_tx_buf[pos++] = 'M';
    mqtt_tx_buf[pos++] = 'Q';
    mqtt_tx_buf[pos++] = 'T';
    mqtt_tx_buf[pos++] = 'T';

    /* 协议级别: 4 (MQTT 3.1.1) */
    mqtt_tx_buf[pos++] = 0x04;

    /* 连接标志: Clean Session */
    mqtt_tx_buf[pos++] = 0x02;

    /* Keep Alive: 60秒 */
    mqtt_tx_buf[pos++] = 0x00;
    mqtt_tx_buf[pos++] = 0x3C;

    /* Payload: Client ID */
    mqtt_tx_buf[pos++] = (clientIdLen >> 8) & 0xFF;
    mqtt_tx_buf[pos++] = clientIdLen & 0xFF;
    memcpy(&mqtt_tx_buf[pos], clientId, clientIdLen);
    pos += clientIdLen;

    len = pos;

    /* 通过ESP8266发送 */
    if(ESP8266_Send(mqtt_tx_buf, len) != 0)
        return 1;

    /* 等待CONNACK (0x20 0x02 0x00 0x00) */
    delay_ms(500);

    /* 检查接收缓冲区中是否有CONNACK */
    uint16_t i;
    for(i = 0; i < esp8266_rx_len; i++)
    {
        if(esp8266_rx_buffer[i] == 0x20 && (i + 1) < esp8266_rx_len)
        {
            mqtt_connected = 1;
            return 0;
        }
    }

    return 1;
}

/*---------------------------------------------------------------------------
 * 发布消息到指定主题
 * QoS 0, 不需要ACK
 * 返回: 0=成功, 1=失败
 *---------------------------------------------------------------------------*/
uint8_t MQTT_Publish(const char *topic, const char *payload)
{
    uint16_t topicLen = strlen(topic);
    uint16_t payloadLen = strlen(payload);
    uint16_t remainLen;
    uint16_t pos = 0;

    remainLen = 2 + topicLen + payloadLen;

    /* 固定头: PUBLISH, QoS0 */
    mqtt_tx_buf[pos++] = 0x30;

    /* 剩余长度编码 */
    if(remainLen < 128)
    {
        mqtt_tx_buf[pos++] = remainLen;
    }
    else if(remainLen < 16384)
    {
        mqtt_tx_buf[pos++] = (remainLen % 128) | 0x80;
        mqtt_tx_buf[pos++] = remainLen / 128;
    }
    else
    {
        return 1;  /* 消息太长 */
    }

    /* 主题名 */
    mqtt_tx_buf[pos++] = (topicLen >> 8) & 0xFF;
    mqtt_tx_buf[pos++] = topicLen & 0xFF;
    memcpy(&mqtt_tx_buf[pos], topic, topicLen);
    pos += topicLen;

    /* 消息内容 */
    memcpy(&mqtt_tx_buf[pos], payload, payloadLen);
    pos += payloadLen;

    return ESP8266_Send(mqtt_tx_buf, pos);
}

/*---------------------------------------------------------------------------
 * 订阅主题
 * QoS 0
 * 返回: 0=成功, 1=失败
 *---------------------------------------------------------------------------*/
uint8_t MQTT_Subscribe(const char *topic)
{
    uint16_t topicLen = strlen(topic);
    uint16_t remainLen;
    uint16_t pos = 0;
    static uint16_t packetId = 1;

    /* 可变头(2字节PacketID) + 主题(2字节长度 + 主题 + 1字节QoS) */
    remainLen = 2 + 2 + topicLen + 1;

    /* 固定头: SUBSCRIBE */
    mqtt_tx_buf[pos++] = 0x82;

    /* 剩余长度 */
    if(remainLen < 128)
    {
        mqtt_tx_buf[pos++] = remainLen;
    }
    else
    {
        mqtt_tx_buf[pos++] = (remainLen % 128) | 0x80;
        mqtt_tx_buf[pos++] = remainLen / 128;
    }

    /* Packet ID */
    mqtt_tx_buf[pos++] = (packetId >> 8) & 0xFF;
    mqtt_tx_buf[pos++] = packetId & 0xFF;
    packetId++;

    /* 主题过滤器 */
    mqtt_tx_buf[pos++] = (topicLen >> 8) & 0xFF;
    mqtt_tx_buf[pos++] = topicLen & 0xFF;
    memcpy(&mqtt_tx_buf[pos], topic, topicLen);
    pos += topicLen;

    /* QoS */
    mqtt_tx_buf[pos++] = 0x00;

    return ESP8266_Send(mqtt_tx_buf, pos);
}

/*---------------------------------------------------------------------------
 * 发送心跳保活报文
 * 返回: 0=成功, 1=失败
 *---------------------------------------------------------------------------*/
uint8_t MQTT_PingReq(void)
{
    mqtt_tx_buf[0] = 0xC0;  /* PINGREQ */
    mqtt_tx_buf[1] = 0x00;

    return ESP8266_Send(mqtt_tx_buf, 2);
}

/*---------------------------------------------------------------------------
 * 处理MQTT接收数据
 * 从ESP8266接收缓冲区中解析MQTT PUBLISH报文（控制指令）
 * 解析后通过回调处理控制命令
 *---------------------------------------------------------------------------*/

/* 控制命令回调（弱定义，由main.c或serial_cmd.c实现） */
__weak void MQTT_OnControlMessage(const char *payload, uint16_t len)
{
    /* 用户在main.c中重写此函数来处理控制指令 */
}

void MQTT_ProcessReceived(void)
{
    uint16_t i;
    uint8_t *buf = esp8266_rx_buffer;
    uint16_t bufLen = esp8266_rx_len;

    /* 在缓冲区中查找 +IPD 数据标记 */
    for(i = 0; i < bufLen; i++)
    {
        /* 检查是否是PUBLISH报文 (0x30) */
        if((buf[i] & 0xF0) == 0x30)
        {
            uint16_t pos = i + 1;
            uint32_t remainLen = 0;
            uint8_t  multiplier = 1;
            uint8_t  byte;

            /* 解码剩余长度 */
            do {
                if(pos >= bufLen) return;
                byte = buf[pos++];
                remainLen += (byte & 0x7F) * multiplier;
                multiplier *= 128;
            } while((byte & 0x80) != 0);

            /* 主题长度 */
            if(pos + 1 >= bufLen) return;
            uint16_t topicLen = (buf[pos] << 8) | buf[pos + 1];
            pos += 2;

            /* 跳过主题名 */
            pos += topicLen;

            /* 剩余的就是payload */
            uint16_t payloadLen = remainLen - 2 - topicLen;
            if(pos + payloadLen > bufLen) return;

            /* 调用控制消息回调 */
            MQTT_OnControlMessage((char *)&buf[pos], payloadLen);

            /* 处理完毕，清空缓冲区 */
            ESP8266_ClearBuffer();
            return;
        }
    }
}
