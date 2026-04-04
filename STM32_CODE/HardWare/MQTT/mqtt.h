#ifndef __MQTT_H_
#define __MQTT_H_

#include "main.h"
#include "esp8266.h"
#include <string.h>
#include <stdio.h>

/* MQTT服务器配置 */
#define MQTT_SERVER     "broker.emqx.io"
#define MQTT_PORT       1883
#define MQTT_CLIENT_ID  "ClashRoom_STM32"

/* MQTT主题 */
#define MQTT_TOPIC_SENSOR   "classroom/sensor"
#define MQTT_TOPIC_CONTROL  "classroom/control"
#define MQTT_TOPIC_STATUS   "classroom/status"

/* MQTT连接状态 */
extern volatile uint8_t mqtt_connected;

/* 接口函数 */
uint8_t MQTT_Connect(const char *clientId);
uint8_t MQTT_Publish(const char *topic, const char *payload);
uint8_t MQTT_Subscribe(const char *topic);
uint8_t MQTT_PingReq(void);
void    MQTT_ProcessReceived(void);

#endif
