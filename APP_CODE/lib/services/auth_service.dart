import 'package:flutter/foundation.dart';
import '../models/user.dart';
import 'api_service.dart';

/// 认证服务 —— 登录注册
class AuthService {
  final ApiService _api = ApiService();

  /// 登录
  Future<User?> login(String username, String password) async {
    try {
      final result = await _api.login(username, password);
      if (result['token'] != null) {
        _api.setToken(result['token']);
        return User(
          username: username,
          role: result['role'] ?? 'logistics',
          token: result['token'],
        );
      }
    } catch (e) {
      debugPrint('[AuthService] 登录异常: $e');
      rethrow;
    }
    return null;
  }

  /// 注册
  Future<bool> register(
      String username, String password, String role) async {
    try {
      final result = await _api.register(username, password, role);
      return result['message'] == '注册成功';
    } catch (e) {
      debugPrint('[AuthService] 注册异常: $e');
      rethrow;
    }
  }

  ApiService get api => _api;
}
