import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../providers/auth_provider.dart';
import '../providers/sensor_provider.dart';
import '../providers/control_provider.dart';
import '../widgets/sensor_card.dart';
import 'control_screen.dart';
import 'energy_screen.dart';
import 'schedule_screen.dart';
import 'settings_screen.dart';

/// 仪表盘主页
class DashboardScreen extends StatefulWidget {
  const DashboardScreen({super.key});

  @override
  State<DashboardScreen> createState() => _DashboardScreenState();
}

class _DashboardScreenState extends State<DashboardScreen> {
  int _currentIndex = 0;

  @override
  void initState() {
    super.initState();
    // 连接MQTT
    final sensor = context.read<SensorProvider>();
    sensor.connect().then((_) {
      // 设置控制Provider的MQTT引用
      if (mounted) {
        context.read<ControlProvider>().setMqtt(sensor.mqtt);
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    final auth = context.watch<AuthProvider>();
    final pages = [
      _buildDashboard(),
      const ControlScreen(),
      const EnergyScreen(),
      const ScheduleScreen(),
      const SettingsScreen(),
    ];

    return Scaffold(
      appBar: AppBar(
        title: const Text('智慧教室管理系统'),
        actions: [
          Chip(
            label: Text(auth.user?.role ?? ''),
            backgroundColor: Colors.blue.shade100,
          ),
          const SizedBox(width: 8),
        ],
      ),
      body: pages[_currentIndex],
      bottomNavigationBar: BottomNavigationBar(
        currentIndex: _currentIndex,
        type: BottomNavigationBarType.fixed,
        onTap: (i) => setState(() => _currentIndex = i),
        items: const [
          BottomNavigationBarItem(icon: Icon(Icons.dashboard), label: '数据'),
          BottomNavigationBarItem(icon: Icon(Icons.settings_remote), label: '控制'),
          BottomNavigationBarItem(icon: Icon(Icons.bar_chart), label: '能耗'),
          BottomNavigationBarItem(icon: Icon(Icons.calendar_month), label: '课表'),
          BottomNavigationBarItem(icon: Icon(Icons.settings), label: '设置'),
        ],
      ),
    );
  }

  Widget _buildDashboard() {
    final sensor = context.watch<SensorProvider>();
    final data = sensor.currentData;

    return SingleChildScrollView(
      padding: const EdgeInsets.all(12),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          // MQTT连接状态
          Card(
            color: sensor.isConnected ? Colors.green.shade50 : Colors.red.shade50,
            child: ListTile(
              leading: Icon(
                sensor.isConnected ? Icons.cloud_done : Icons.cloud_off,
                color: sensor.isConnected ? Colors.green : Colors.red,
              ),
              title: Text(sensor.isConnected ? 'MQTT 已连接' : 'MQTT 未连接'),
              trailing: sensor.isConnected
                  ? null
                  : TextButton(
                      onPressed: () => sensor.connect(),
                      child: const Text('重连'),
                    ),
            ),
          ),
          const SizedBox(height: 12),
          // 环境数据
          const Text('环境数据', style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold)),
          const SizedBox(height: 8),
          GridView.count(
            crossAxisCount: 2,
            shrinkWrap: true,
            physics: const NeverScrollableScrollPhysics(),
            mainAxisSpacing: 8,
            crossAxisSpacing: 8,
            childAspectRatio: 1.6,
            children: [
              SensorCard(title: '温度', value: '${data.temp.toStringAsFixed(1)}°C',
                  icon: Icons.thermostat, color: Colors.red.shade100),
              SensorCard(title: '湿度', value: '${data.humi.toStringAsFixed(1)}%',
                  icon: Icons.water_drop, color: Colors.blue.shade100),
              SensorCard(title: '烟雾', value: '${data.smoke.toStringAsFixed(3)}%',
                  icon: Icons.cloud, color: Colors.orange.shade100),
            ],
          ),
          const SizedBox(height: 16),
          // 用电数据
          const Text('用电数据', style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold)),
          const SizedBox(height: 8),
          GridView.count(
            crossAxisCount: 2,
            shrinkWrap: true,
            physics: const NeverScrollableScrollPhysics(),
            mainAxisSpacing: 8,
            crossAxisSpacing: 8,
            childAspectRatio: 1.6,
            children: [
              SensorCard(title: '电压', value: '${data.vrms.toStringAsFixed(1)}V',
                  icon: Icons.electric_bolt, color: Colors.green.shade100),
              SensorCard(title: '电流', value: '${data.irms.toStringAsFixed(3)}A',
                  icon: Icons.electric_meter, color: Colors.yellow.shade100),
              SensorCard(title: '功率', value: '${data.power.toStringAsFixed(1)}W',
                  icon: Icons.power, color: Colors.purple.shade100),
              SensorCard(title: '电能', value: '${data.kwh.toStringAsFixed(3)}kWh',
                  icon: Icons.energy_savings_leaf, color: Colors.teal.shade100),
            ],
          ),
        ],
      ),
    );
  }
}
