import 'package:flutter/material.dart';
import '../services/mqtt_service.dart';

/// 设备控制状态管理
class ControlProvider extends ChangeNotifier {
  bool _fanOn = false;
  bool _buzzerOn = false;
  MqttService? _mqtt;

  bool get fanOn => _fanOn;
  bool get buzzerOn => _buzzerOn;

  void setMqtt(MqttService mqtt) {
    _mqtt = mqtt;
  }

  /// 从传感器数据更新状态
  void updateFromSensor(int fan, int buzzer) {
    _fanOn = fan != 0;
    _buzzerOn = buzzer != 0;
    notifyListeners();
  }

  /// 切换风扇
  void toggleFan() {
    _fanOn = !_fanOn;
    _mqtt?.sendControl('fan', _fanOn ? 1 : 0);
    notifyListeners();
  }

  /// 切换蜂鸣器
  void toggleBuzzer() {
    _buzzerOn = !_buzzerOn;
    _mqtt?.sendControl('buzzer', _buzzerOn ? 1 : 0);
    notifyListeners();
  }
}
