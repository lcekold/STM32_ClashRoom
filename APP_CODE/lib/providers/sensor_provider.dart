import 'package:flutter/material.dart';
import '../models/sensor_data.dart';
import '../services/mqtt_service.dart';

/// 传感器数据状态管理
class SensorProvider extends ChangeNotifier {
  final MqttService _mqtt = MqttService();
  SensorData _currentData = SensorData();
  final List<SensorData> _history = [];
  bool _isConnected = false;

  SensorData get currentData => _currentData;
  List<SensorData> get history => _history;
  bool get isConnected => _isConnected;
  MqttService get mqtt => _mqtt;

  /// 连接MQTT并开始接收数据
  Future<void> connect() async {
    _mqtt.onSensorData = (data) {
      _currentData = data;
      _history.add(data);
      // 只保留最近100条记录用于实时图表
      if (_history.length > 100) {
        _history.removeAt(0);
      }
      notifyListeners();
    };

    _isConnected = await _mqtt.connect();
    notifyListeners();
  }

  /// 断开MQTT
  void disconnect() {
    _mqtt.disconnect();
    _isConnected = false;
    notifyListeners();
  }

  @override
  void dispose() {
    _mqtt.disconnect();
    super.dispose();
  }
}
