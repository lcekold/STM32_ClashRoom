# -*- coding: utf-8 -*-
"""
能耗数据路由 - 按日/按月查询传感器数据
"""

import sqlite3

from flask import Blueprint, request, jsonify
from flask_jwt_extended import jwt_required

from config import Config

energy_bp = Blueprint("energy", __name__)


@energy_bp.route("/api/energy/daily", methods=["GET"])
@jwt_required()
def get_daily_energy():
    """
    查询某一天的传感器数据
    参数: date=2026-04-01 (格式 YYYY-MM-DD)
    """
    date = request.args.get("date")
    if not date:
        return jsonify({"success": False, "message": "请提供 date 参数，格式 YYYY-MM-DD"}), 400

    db = sqlite3.connect(Config.DATABASE)
    db.row_factory = sqlite3.Row
    rows = db.execute(
        """
        SELECT id, timestamp, temp, humi, smoke, vrms, irms, power, pf, freq, kwh
        FROM energy
        WHERE DATE(timestamp) = ?
        ORDER BY timestamp ASC
        """,
        (date,),
    ).fetchall()
    db.close()

    # 将 sqlite3.Row 转为字典列表
    result = [dict(row) for row in rows]

    return jsonify({"success": True, "date": date, "count": len(result), "data": result}), 200


@energy_bp.route("/api/energy/monthly", methods=["GET"])
@jwt_required()
def get_monthly_energy():
    """
    查询某月的每日用电量汇总
    参数: year=2026, month=4
    """
    year = request.args.get("year")
    month = request.args.get("month")

    if not year or not month:
        return jsonify({"success": False, "message": "请提供 year 和 month 参数"}), 400

    # 补零，确保月份为两位数
    month_str = str(month).zfill(2)
    like_pattern = f"{year}-{month_str}-%"

    db = sqlite3.connect(Config.DATABASE)
    db.row_factory = sqlite3.Row
    rows = db.execute(
        """
         SELECT DATE(timestamp) as day,
             DATE(timestamp) as date,
             COALESCE(MAX(kwh) - MIN(kwh), 0) as daily_kwh,
             COALESCE(MAX(kwh) - MIN(kwh), 0) as total_kwh,
               AVG(temp) as avg_temp,
               AVG(humi) as avg_humi,
               AVG(smoke) as avg_smoke,
               COUNT(*) as record_count
        FROM energy
        WHERE DATE(timestamp) LIKE ?
        GROUP BY DATE(timestamp)
         ORDER BY day ASC
        """,
        (like_pattern,),
    ).fetchall()
    db.close()

    result = [dict(row) for row in rows]

    return jsonify({
        "success": True,
        "year": year,
        "month": month,
        "count": len(result),
        "data": result,
    }), 200
