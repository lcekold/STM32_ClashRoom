import 'dart:convert';
import 'package:flutter/foundation.dart';
import 'package:http/http.dart' as http;

/// 后端API服务 —— 与Flask后端通信
class ApiService {
  // 真机调试时使用电脑的WLAN IP地址，确保手机和电脑在同一局域网
  // 如果IP变化了，需要修改这里
  static const String baseUrl = 'http://192.168.179.46:5000';

  // HTTP请求超时时间
  static const Duration _timeout = Duration(seconds: 5);

  String? _token;

  void setToken(String token) {
    _token = token;
  }

  Map<String, String> get _headers => {
        'Content-Type': 'application/json',
        if (_token != null) 'Authorization': 'Bearer $_token',
      };

  /// 用户注册
  Future<Map<String, dynamic>> register(
      String username, String password, String role) async {
    debugPrint('[API] 注册请求 -> $baseUrl/api/register');
    final response = await http.post(
      Uri.parse('$baseUrl/api/register'),
      headers: {'Content-Type': 'application/json'},
      body: jsonEncode({
        'username': username,
        'password': password,
        'role': role,
      }),
    ).timeout(_timeout);
    debugPrint('[API] 注册响应: ${response.statusCode} ${response.body}');
    return jsonDecode(response.body);
  }

  /// 用户登录
  Future<Map<String, dynamic>> login(
      String username, String password) async {
    debugPrint('[API] 登录请求 -> $baseUrl/api/login');
    final response = await http.post(
      Uri.parse('$baseUrl/api/login'),
      headers: {'Content-Type': 'application/json'},
      body: jsonEncode({
        'username': username,
        'password': password,
      }),
    ).timeout(_timeout);
    debugPrint('[API] 登录响应: ${response.statusCode} ${response.body}');
    return jsonDecode(response.body);
  }

  /// 查询某日能耗数据
  Future<List<dynamic>> getDailyEnergy(String date) async {
    final response = await http.get(
      Uri.parse('$baseUrl/api/energy/daily?date=$date'),
      headers: _headers,
    );
    final data = jsonDecode(response.body);
    return data['data'] ?? [];
  }

  /// 查询某月能耗汇总
  Future<List<dynamic>> getMonthlyEnergy(int year, int month) async {
    final response = await http.get(
      Uri.parse('$baseUrl/api/energy/monthly?year=$year&month=$month'),
      headers: _headers,
    );
    final data = jsonDecode(response.body);
    return data['data'] ?? [];
  }

  /// 获取课表列表
  Future<List<dynamic>> getSchedules() async {
    final response = await http.get(
      Uri.parse('$baseUrl/api/schedule'),
      headers: _headers,
    );
    final data = jsonDecode(response.body);
    return data['data'] ?? [];
  }

  /// 创建课表
  Future<Map<String, dynamic>> createSchedule(
      String name, String scheduleData) async {
    final response = await http.post(
      Uri.parse('$baseUrl/api/schedule'),
      headers: _headers,
      body: jsonEncode({'name': name, 'data': scheduleData}),
    );
    return jsonDecode(response.body);
  }
}
