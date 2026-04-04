/// 用户模型
class User {
  final String username;
  final String role; // admin, teacher, logistics
  final String token;

  User({
    required this.username,
    required this.role,
    required this.token,
  });

  /// 权限检查
  bool get isAdmin => role == 'admin';
  bool get isTeacher => role == 'teacher';
  bool get isLogistics => role == 'logistics';

  /// 是否可以控制设备
  bool get canControl => isAdmin || isTeacher;

  /// 是否可以管理课表
  bool get canManageSchedule => isAdmin || isTeacher;
}
