# -*- coding: utf-8 -*-
"""
智慧教室管理系统 - Flask 后端主程序
"""

import sqlite3
import threading

from flask import Flask, g
from flask_cors import CORS
from flask_jwt_extended import JWTManager

from config import Config
from routes.auth import auth_bp
from routes.energy import energy_bp
from routes.schedule import schedule_bp
from services.mqtt_listener import start_mqtt_listener


def get_db():
    """获取当前请求的数据库连接"""
    if "db" not in g:
        g.db = sqlite3.connect(Config.DATABASE)
        g.db.row_factory = sqlite3.Row
    return g.db


def close_db(e=None):
    """关闭当前请求的数据库连接"""
    db = g.pop("db", None)
    if db is not None:
        db.close()


def init_db(app):
    """初始化数据库，创建所有表"""
    with app.app_context():
        db = sqlite3.connect(Config.DATABASE)
        # 用户表
        db.execute("""
            CREATE TABLE IF NOT EXISTS users (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                username TEXT UNIQUE NOT NULL,
                password_hash TEXT NOT NULL,
                role TEXT NOT NULL DEFAULT 'teacher',
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            )
        """)
        # 能耗/传感器数据表
        db.execute("""
            CREATE TABLE IF NOT EXISTS energy (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                temp REAL,
                humi REAL,
                smoke REAL,
                vrms REAL,
                irms REAL,
                power REAL,
                pf REAL,
                freq REAL,
                kwh REAL
            )
        """)
        # 课表/排程表
        db.execute("""
            CREATE TABLE IF NOT EXISTS schedules (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL,
                data TEXT NOT NULL,
                created_by TEXT,
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            )
        """)
        db.commit()
        db.close()
        print("[数据库] 初始化完成")


def create_app():
    """创建并配置 Flask 应用"""
    app = Flask(__name__)
    app.config.from_object(Config)

    # 初始化扩展
    CORS(app)
    JWTManager(app)

    # 注册蓝图
    app.register_blueprint(auth_bp)
    app.register_blueprint(energy_bp)
    app.register_blueprint(schedule_bp)

    # 注册数据库清理回调
    app.teardown_appcontext(close_db)

    # 初始化数据库
    init_db(app)

    # 在后台线程中启动 MQTT 监听
    mqtt_thread = threading.Thread(target=start_mqtt_listener, args=(app,), daemon=True)
    mqtt_thread.start()

    return app


# 将 get_db 挂到模块级别，方便其他模块导入使用
def get_database():
    return get_db()


if __name__ == "__main__":
    app = create_app()
    print("[服务器] 智慧教室管理系统启动，监听 0.0.0.0:5000")
    app.run(host="0.0.0.0", port=5000, debug=True)
