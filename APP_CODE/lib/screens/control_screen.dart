import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../providers/auth_provider.dart';
import '../providers/control_provider.dart';

/// 设备控制页面
class ControlScreen extends StatelessWidget {
  const ControlScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final auth = context.watch<AuthProvider>();
    final control = context.watch<ControlProvider>();
    final canControl = auth.user?.canControl ?? false;

    return Padding(
      padding: const EdgeInsets.all(16),
      child: Column(
        children: [
          if (!canControl)
            const Card(
              color: Color(0xFFFFF3E0),
              child: ListTile(
                leading: Icon(Icons.warning, color: Colors.orange),
                title: Text('您的角色无权控制设备'),
              ),
            ),
          const SizedBox(height: 16),
          // 风扇控制卡片
          Card(
            child: ListTile(
              leading: Icon(
                Icons.air,
                size: 40,
                color: control.fanOn ? Colors.green : Colors.grey,
              ),
              title: const Text('风扇', style: TextStyle(fontSize: 18)),
              subtitle: Text(control.fanOn ? '当前状态: 运行中' : '当前状态: 已关闭'),
              trailing: Switch(
                value: control.fanOn,
                onChanged: canControl
                    ? (_) => control.toggleFan()
                    : null,
                activeTrackColor: Colors.green.shade200,
                activeThumbColor: Colors.green,
              ),
            ),
          ),
          const SizedBox(height: 12),
          // 蜂鸣器控制卡片
          Card(
            child: ListTile(
              leading: Icon(
                Icons.notifications_active,
                size: 40,
                color: control.buzzerOn ? Colors.blue : Colors.grey,
              ),
              title: const Text('蜂鸣器', style: TextStyle(fontSize: 18)),
              subtitle: Text(control.buzzerOn ? '当前状态: 响铃中' : '当前状态: 静音'),
              trailing: Switch(
                value: control.buzzerOn,
                onChanged: canControl
                    ? (_) => control.toggleBuzzer()
                    : null,
                activeTrackColor: Colors.blue.shade200,
                activeThumbColor: Colors.blue,
              ),
            ),
          ),
        ],
      ),
    );
  }
}
