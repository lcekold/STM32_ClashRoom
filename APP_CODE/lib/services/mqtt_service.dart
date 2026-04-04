import 'dart:convert';
import 'package:flutter/foundation.dart';
import 'package:mqtt_client/mqtt_client.dart';
import 'package:mqtt_client/mqtt_server_client.dart';
import '../models/sensor_data.dart';

/// MQTT服务 —— 连接EMQX Broker，接收传感器数据和发送控制指令
class MqttService {
  static const String broker = 'broker.emqx.io';
  static const int port = 1883;
  static const String sensorTopic = 'classroom/sensor';
  static const String controlTopic = 'classroom/control';
  static const String statusTopic = 'classroom/status';

  MqttServerClient? _client;
  bool _isConnected = false;

  /// 数据回调
  Function(SensorData)? onSensorData;

  bool get isConnected => _isConnected;

  /// 连接MQTT Broker
  Future<bool> connect() async {
    _client = MqttServerClient(broker, 'ClashRoom_Flutter_${DateTime.now().millisecondsSinceEpoch}');
    _client!.port = port;
    _client!.keepAlivePeriod = 60;
    _client!.autoReconnect = true;
    _client!.logging(on: false);

    _client!.onConnected = () {
      _isConnected = true;
      debugPrint('MQTT 已连接');
      _subscribe();
    };

    _client!.onDisconnected = () {
      _isConnected = false;
      debugPrint('MQTT 已断开');
    };

    try {
      await _client!.connect();
      return true;
    } catch (e) {
      debugPrint('MQTT 连接失败: $e');
      _client!.disconnect();
      return false;
    }
  }

  /// 订阅传感器数据主题
  void _subscribe() {
    _client!.subscribe(sensorTopic, MqttQos.atMostOnce);
    _client!.subscribe(statusTopic, MqttQos.atMostOnce);

    _client!.updates!.listen((List<MqttReceivedMessage<MqttMessage>> messages) {
      for (var msg in messages) {
        final MqttPublishMessage payload = msg.payload as MqttPublishMessage;
        final String message = MqttPublishPayload.bytesToStringAsString(
            payload.payload.message);

        if (msg.topic == sensorTopic) {
          try {
            final json = jsonDecode(message);
            final data = SensorData.fromJson(json);
            onSensorData?.call(data);
          } catch (e) {
            debugPrint('传感器数据解析错误: $e');
          }
        }
      }
    });
  }

  /// 发送控制指令
  void sendControl(String cmd, int val) {
    if (_client == null || !_isConnected) return;

    final payload = jsonEncode({'cmd': cmd, 'val': val});
    final builder = MqttClientPayloadBuilder();
    builder.addString(payload);
    _client!.publishMessage(controlTopic, MqttQos.atMostOnce, builder.payload!);
    debugPrint('发送控制指令: $payload');
  }

  /// 断开连接
  void disconnect() {
    _client?.disconnect();
    _isConnected = false;
  }
}
