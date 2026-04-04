import 'package:flutter/material.dart';
import '../models/user.dart';
import '../services/auth_service.dart';

/// 认证状态管理
class AuthProvider extends ChangeNotifier {
  final AuthService _authService = AuthService();
  User? _user;
  bool _isLoading = false;
  String? _error;

  User? get user => _user;
  bool get isLoggedIn => _user != null;
  bool get isLoading => _isLoading;
  String? get error => _error;
  AuthService get authService => _authService;

  /// 登录
  Future<bool> login(String username, String password) async {
    _isLoading = true;
    _error = null;
    notifyListeners();

    try {
      _user = await _authService.login(username, password);
      if (_user == null) {
        _error = '用户名或密码错误';
      }
    } catch (e) {
      _error = '连接失败: $e';
    }

    _isLoading = false;
    notifyListeners();
    return _user != null;
  }

  /// 注册
  Future<bool> register(
      String username, String password, String role) async {
    _isLoading = true;
    _error = null;
    notifyListeners();

    bool success = false;
    try {
      success = await _authService.register(username, password, role);
      if (!success) {
        _error = '注册失败，用户名可能已存在';
      }
    } catch (e) {
      _error = '连接失败: $e';
    }

    _isLoading = false;
    notifyListeners();
    return success;
  }

  /// 退出登录
  void logout() {
    _user = null;
    notifyListeners();
  }
}
