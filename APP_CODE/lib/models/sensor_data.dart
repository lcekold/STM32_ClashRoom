/// 传感器数据模型
class SensorData {
  final double temp;     // 温度
  final double humi;     // 湿度
  final double smoke;    // 烟雾浓度
  final double vrms;     // 电压
  final double irms;     // 电流
  final double power;    // 功率
  final double pf;       // 功率因数
  final double freq;     // 频率
  final double kwh;      // 累计电能
  final int fan;         // 风扇状态
  final int buzzer;      // 蜂鸣器状态
  final DateTime timestamp;

  SensorData({
    this.temp = 0,
    this.humi = 0,
    this.smoke = 0,
    this.vrms = 0,
    this.irms = 0,
    this.power = 0,
    this.pf = 0,
    this.freq = 0,
    this.kwh = 0,
    this.fan = 0,
    this.buzzer = 0,
    DateTime? timestamp,
  }) : timestamp = timestamp ?? DateTime.now();

  /// 从JSON解析
  factory SensorData.fromJson(Map<String, dynamic> json) {
    return SensorData(
      temp: (json['temp'] ?? 0).toDouble(),
      humi: (json['humi'] ?? 0).toDouble(),
      smoke: (json['smoke'] ?? 0).toDouble(),
      vrms: (json['vrms'] ?? 0).toDouble(),
      irms: (json['irms'] ?? 0).toDouble(),
      power: (json['power'] ?? 0).toDouble(),
      pf: (json['pf'] ?? 0).toDouble(),
      freq: (json['freq'] ?? 0).toDouble(),
      kwh: (json['kwh'] ?? 0).toDouble(),
      fan: (json['fan'] ?? 0).toInt(),
      buzzer: (json['buzzer'] ?? 0).toInt(),
    );
  }
}
