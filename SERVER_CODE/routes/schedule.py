# -*- coding: utf-8 -*-
"""
课表/排程路由 - 查询与创建排程
"""

import sqlite3

from flask import Blueprint, request, jsonify
from flask_jwt_extended import jwt_required, get_jwt

from config import Config

schedule_bp = Blueprint("schedule", __name__)


@schedule_bp.route("/api/schedule", methods=["GET"])
@jwt_required()
def get_schedules():
    """获取所有排程"""
    db = sqlite3.connect(Config.DATABASE)
    db.row_factory = sqlite3.Row
    rows = db.execute(
        "SELECT id, name, data, created_by, created_at FROM schedules ORDER BY created_at DESC"
    ).fetchall()
    db.close()

    result = [dict(row) for row in rows]

    return jsonify({"success": True, "count": len(result), "data": result}), 200


@schedule_bp.route("/api/schedule", methods=["POST"])
@jwt_required()
def create_schedule():
    """
    创建排程
    仅 admin 和 teacher 角色可操作
    """
    # 从 JWT claims 中获取角色信息
    claims = get_jwt()
    role = claims.get("role", "")
    username = claims.get("username", "")

    if role not in ["admin", "teacher"]:
        return jsonify({"success": False, "message": "权限不足，仅管理员和教师可创建排程"}), 403

    data = request.get_json()
    name = data.get("name", "").strip()
    schedule_data = data.get("data", "")

    if not name:
        return jsonify({"success": False, "message": "排程名称不能为空"}), 400

    # data 字段存为 JSON 文本
    if isinstance(schedule_data, dict) or isinstance(schedule_data, list):
        import json
        schedule_data = json.dumps(schedule_data, ensure_ascii=False)

    db = sqlite3.connect(Config.DATABASE)
    db.execute(
        "INSERT INTO schedules (name, data, created_by) VALUES (?, ?, ?)",
        (name, schedule_data, username),
    )
    db.commit()
    db.close()

    return jsonify({"success": True, "message": "排程创建成功"}), 201
