# -*- coding: utf-8 -*-
"""
用户认证路由 - 注册与登录
"""

import sqlite3
from datetime import timedelta

from flask import Blueprint, request, jsonify
from flask_jwt_extended import create_access_token
from werkzeug.security import generate_password_hash, check_password_hash

from config import Config

auth_bp = Blueprint("auth", __name__)

# 允许的角色列表
VALID_ROLES = ["admin", "teacher", "logistics"]


@auth_bp.route("/api/register", methods=["POST"])
def register():
    """用户注册接口"""
    data = request.get_json()

    # 参数校验
    username = data.get("username", "").strip()
    password = data.get("password", "").strip()
    role = data.get("role", "teacher").strip()

    if not username or not password:
        return jsonify({"success": False, "message": "用户名和密码不能为空"}), 400

    if role not in VALID_ROLES:
        return jsonify({"success": False, "message": f"角色无效，可选: {VALID_ROLES}"}), 400

    # 密码哈希
    password_hash = generate_password_hash(password)

    # 写入数据库
    try:
        db = sqlite3.connect(Config.DATABASE)
        db.execute(
            "INSERT INTO users (username, password_hash, role) VALUES (?, ?, ?)",
            (username, password_hash, role),
        )
        db.commit()
        db.close()
    except sqlite3.IntegrityError:
        return jsonify({"success": False, "message": "用户名已存在"}), 409

    return jsonify({"success": True, "message": "注册成功"}), 201


@auth_bp.route("/api/login", methods=["POST"])
def login():
    """用户登录接口，返回 JWT Token"""
    data = request.get_json()

    username = data.get("username", "").strip()
    password = data.get("password", "").strip()

    if not username or not password:
        return jsonify({"success": False, "message": "用户名和密码不能为空"}), 400

    # 查询用户
    db = sqlite3.connect(Config.DATABASE)
    db.row_factory = sqlite3.Row
    user = db.execute(
        "SELECT * FROM users WHERE username = ?", (username,)
    ).fetchone()
    db.close()

    if user is None or not check_password_hash(user["password_hash"], password):
        return jsonify({"success": False, "message": "用户名或密码错误"}), 401

    # 生成 JWT，将 username 和 role 放入 claims
    additional_claims = {"username": user["username"], "role": user["role"]}
    access_token = create_access_token(
        identity=user["username"],
        additional_claims=additional_claims,
        expires_delta=timedelta(hours=24),
    )

    return jsonify({
        "success": True,
        "message": "登录成功",
        "token": access_token,
        "username": user["username"],
        "role": user["role"],
    }), 200
