# -*- coding: utf-8 -*-
"""
配置文件 - 智慧教室管理系统
"""

import os


class Config:
    # 数据库配置（使用 SQLite）
    BASE_DIR = os.path.dirname(os.path.abspath(__file__))
    DATABASE = os.path.join(BASE_DIR, "database.db")

    # JWT 密钥
    JWT_SECRET_KEY = "clash-room-secret-key-2026"

    # MQTT 配置
    MQTT_BROKER = "broker.emqx.io"
    MQTT_PORT = 1883
    MQTT_TOPIC = "classroom/sensor"
