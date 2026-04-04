# -*- coding: utf-8 -*-
"""
MQTT 监听服务 - 接收传感器数据并存入数据库
"""

import json
import sqlite3

import paho.mqtt.client as mqtt

from config import Config


def start_mqtt_listener(app):
    """
    在后台线程中启动 MQTT 客户端，订阅传感器主题。
    收到消息后解析 JSON 并写入 energy 表。
    """

    def on_connect(client, userdata, flags, rc):
        """连接成功回调"""
        if rc == 0:
            print(f"[MQTT] 已连接到 {Config.MQTT_BROKER}:{Config.MQTT_PORT}")
            client.subscribe(Config.MQTT_TOPIC)
            print(f"[MQTT] 已订阅主题: {Config.MQTT_TOPIC}")
        else:
            print(f"[MQTT] 连接失败，返回码: {rc}")

    def on_message(client, userdata, msg):
        """
        收到消息回调
        期望 JSON 格式:
        {
            "temp": 25.0,
            "humi": 60.0,
            "smoke": 5.0,
            "vrms": 220.0,
            "irms": 0.5,
            "power": 110.0,
            "pf": 1.0,
            "freq": 50.0,
            "kwh": 0.01
        }
        """
        try:
            payload = msg.payload.decode("utf-8")
            data = json.loads(payload)
            print(f"[MQTT] 收到数据: {data}")

            # 提取各个字段，缺失则为 None
            temp = data.get("temp")
            humi = data.get("humi")
            smoke = data.get("smoke")
            vrms = data.get("vrms")
            irms = data.get("irms")
            power = data.get("power")
            pf = data.get("pf")
            freq = data.get("freq")
            kwh = data.get("kwh")

            # 写入数据库
            db = sqlite3.connect(Config.DATABASE)
            db.execute(
                """
                INSERT INTO energy (temp, humi, smoke, vrms, irms, power, pf, freq, kwh)
                VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
                """,
                (temp, humi, smoke, vrms, irms, power, pf, freq, kwh),
            )
            db.commit()
            db.close()
            print("[MQTT] 数据已存入数据库")

        except json.JSONDecodeError:
            print(f"[MQTT] JSON 解析失败: {msg.payload}")
        except Exception as e:
            print(f"[MQTT] 处理消息异常: {e}")

    # 创建 MQTT 客户端并连接
    client = mqtt.Client()
    client.on_connect = on_connect
    client.on_message = on_message

    try:
        client.connect(Config.MQTT_BROKER, Config.MQTT_PORT, keepalive=60)
        # 阻塞式循环，持续监听消息（在守护线程中运行）
        client.loop_forever()
    except Exception as e:
        print(f"[MQTT] 连接异常: {e}")
