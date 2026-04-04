import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../providers/auth_provider.dart';
import '../providers/sensor_provider.dart';

/// 设置页面
class SettingsScreen extends StatelessWidget {
  const SettingsScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final auth = context.watch<AuthProvider>();
    final sensor = context.watch<SensorProvider>();

    return ListView(
      padding: const EdgeInsets.all(16),
      children: [
        // 用户信息
        Card(
          child: ListTile(
            leading: const CircleAvatar(child: Icon(Icons.person)),
            title: Text(auth.user?.username ?? '未登录'),
            subtitle: Text(_roleText(auth.user?.role ?? '')),
          ),
        ),
        const SizedBox(height: 16),
        // MQTT状态
        Card(
          child: ListTile(
            leading: Icon(
              sensor.isConnected ? Icons.cloud_done : Icons.cloud_off,
              color: sensor.isConnected ? Colors.green : Colors.red,
            ),
            title: const Text('MQTT连接'),
            subtitle:
                Text(sensor.isConnected ? '已连接 broker.emqx.io' : '未连接'),
            trailing: TextButton(
              onPressed: () {
                if (sensor.isConnected) {
                  sensor.disconnect();
                } else {
                  sensor.connect();
                }
              },
              child: Text(sensor.isConnected ? '断开' : '连接'),
            ),
          ),
        ),
        const SizedBox(height: 16),
        // 关于
        const Card(
          child: ListTile(
            leading: Icon(Icons.info_outline),
            title: Text('关于'),
            subtitle: Text('智慧教室管理系统 v1.0.0'),
          ),
        ),
        const SizedBox(height: 24),
        // 退出登录
        ElevatedButton(
          onPressed: () {
            sensor.disconnect();
            auth.logout();
          },
          style: ElevatedButton.styleFrom(
            backgroundColor: Colors.red,
            foregroundColor: Colors.white,
            minimumSize: const Size(double.infinity, 48),
          ),
          child: const Text('退出登录', style: TextStyle(fontSize: 16)),
        ),
      ],
    );
  }

  String _roleText(String role) {
    switch (role) {
      case 'admin':
        return '管理员';
      case 'teacher':
        return '教师';
      case 'logistics':
        return '后勤';
      default:
        return role;
    }
  }
}
