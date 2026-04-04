/// 课表模型
class Schedule {
  final int? id;
  final String name;
  final String data; // JSON格式课表内容
  final String? createdBy;
  final DateTime? createdAt;

  Schedule({
    this.id,
    required this.name,
    required this.data,
    this.createdBy,
    this.createdAt,
  });

  factory Schedule.fromJson(Map<String, dynamic> json) {
    return Schedule(
      id: json['id'],
      name: json['name'] ?? '',
      data: json['data'] ?? '',
      createdBy: json['created_by'],
      createdAt: json['created_at'] != null
          ? DateTime.tryParse(json['created_at'])
          : null,
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'name': name,
      'data': data,
    };
  }
}
