# -*- coding: utf-8 -*-
"""
生成虚构的传感器/用电历史数据（2026-01-01 ~ 2026-04-03）
覆盖写入 QT客户端与 Flask后端数据库，用于无设备期间的演示
"""
import sqlite3
import random
import os
from datetime import datetime, timedelta

# 数据时间范围
START = datetime(2026, 1, 1, 8, 0, 0)
END   = datetime(2026, 4, 3, 22, 0, 0)
RANDOM_SEED = 20260404

def generate_records():
    """每天 08:00~22:00 每隔10分钟生成一条记录"""
    records = []
    day = START.date()
    end_day = END.date()
    kwh_accum = 0.0  # 累计电能

    while day <= end_day:
        hour = 8
        while hour < 22:
            for minute in range(0, 60, 10):
                ts = datetime(day.year, day.month, day.day, hour, minute, 0)
                # 温度: 白天略高, 冬天偏低夏天偏高
                month_factor = (day.month - 1) / 11.0  # 0~1
                base_temp = 10 + month_factor * 20  # 10~30
                temp = round(base_temp + random.uniform(-3, 3))
                humi = round(40 + random.uniform(0, 30))
                smoke = round(random.uniform(0.1, 2.0), 1)
                # 电力参数
                vrms = round(220 + random.uniform(-5, 5), 1)
                irms = round(random.uniform(0.1, 2.5), 3)
                power = round(vrms * irms * random.uniform(0.85, 1.0), 1)
                pf = round(random.uniform(0.85, 1.0), 2)
                freq = round(50 + random.uniform(-0.3, 0.3), 1)
                kwh_accum += power / 6000.0  # 10分钟 = 1/6小时
                kwh = round(kwh_accum, 2)
                fan = 1 if temp > 25 else 0
                buzzer = 0

                records.append((
                    ts.strftime("%Y-%m-%d %H:%M:%S"),
                    temp, humi, smoke,
                    vrms, irms, power, pf, freq, kwh,
                    fan, buzzer
                ))
            hour += 1
        day += timedelta(days=1)
    return records

def write_qt_db(records, db_path):
    """写入QT客户端的 clashroom.db"""
    os.makedirs(os.path.dirname(db_path), exist_ok=True)
    conn = sqlite3.connect(db_path)
    conn.execute("""CREATE TABLE IF NOT EXISTS sensor_data (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,
        temp REAL, humi REAL, smoke REAL,
        vrms REAL, irms REAL, power REAL,
        pf REAL, freq REAL, kwh REAL,
        fan INTEGER, buzzer INTEGER)""")
    conn.execute("DELETE FROM sensor_data")
    conn.executemany(
        "INSERT INTO sensor_data (timestamp,temp,humi,smoke,vrms,irms,power,pf,freq,kwh,fan,buzzer) "
        "VALUES (?,?,?,?,?,?,?,?,?,?,?,?)", records)
    conn.commit()
    print(f"[QT DB] 覆盖写入 {len(records)} 条记录 -> {db_path}")
    conn.close()

def write_server_db(records, db_path):
    """写入Flask后端的 database.db"""
    os.makedirs(os.path.dirname(db_path), exist_ok=True)
    conn = sqlite3.connect(db_path)
    conn.execute("""CREATE TABLE IF NOT EXISTS energy (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
        temp REAL, humi REAL, smoke REAL,
        vrms REAL, irms REAL, power REAL,
        pf REAL, freq REAL, kwh REAL)""")
    conn.execute("DELETE FROM energy")
    # energy表没有fan/buzzer列
    server_records = [(r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9]) for r in records]
    conn.executemany(
        "INSERT INTO energy (timestamp,temp,humi,smoke,vrms,irms,power,pf,freq,kwh) "
        "VALUES (?,?,?,?,?,?,?,?,?,?)", server_records)
    conn.commit()
    print(f"[Server DB] 覆盖写入 {len(server_records)} 条记录 -> {db_path}")
    conn.close()

if __name__ == "__main__":
    base = os.path.dirname(os.path.abspath(__file__))
    random.seed(RANDOM_SEED)
    records = generate_records()
    print(f"共生成 {len(records)} 条虚构数据 ({START.date()} ~ {END.date()})")

    # QT客户端数据库（工程目录 + 常见build输出目录）
    qt_dbs = [
        os.path.join(base, "QT_CODE", "clashroom.db"),
        os.path.join(base, "build-ClashRoom-Desktop_Qt_5_15_2_MinGW_64_bit-Debug", "clashroom.db"),
        os.path.join(base, "build-ClashRoom-Desktop_Qt_5_15_2_MinGW_64_bit-Debug", "debug", "clashroom.db"),
    ]
    for qt_db in qt_dbs:
        write_qt_db(records, qt_db)

    # Flask后端数据库
    server_db = os.path.join(base, "SERVER_CODE", "database.db")
    write_server_db(records, server_db)

    print("完成!")
