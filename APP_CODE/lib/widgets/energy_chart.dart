import 'package:flutter/material.dart';
import 'package:fl_chart/fl_chart.dart';

/// 能耗图表组件
class EnergyChart extends StatelessWidget {
  final List<dynamic> data;
  final bool isDaily;

  const EnergyChart({
    super.key,
    required this.data,
    required this.isDaily,
  });

  @override
  Widget build(BuildContext context) {
    if (isDaily) {
      return _buildDailyChart();
    } else {
      return _buildMonthlyChart();
    }
  }

  /// 日视图 —— 折线图显示功率随时间变化
  Widget _buildDailyChart() {
    final spots = <FlSpot>[];
    for (int i = 0; i < data.length; i++) {
      final item = data[i];
      final power = (item['power'] ?? 0).toDouble();
      spots.add(FlSpot(i.toDouble(), power));
    }

    if (spots.isEmpty) {
      return const Center(child: Text('暂无数据'));
    }

    return LineChart(
      LineChartData(
        gridData: const FlGridData(show: true),
        titlesData: FlTitlesData(
          leftTitles: AxisTitles(
            sideTitles: SideTitles(
              showTitles: true,
              reservedSize: 50,
              getTitlesWidget: (value, meta) =>
                  Text('${value.toInt()}W', style: const TextStyle(fontSize: 10)),
            ),
          ),
          bottomTitles: AxisTitles(
            sideTitles: SideTitles(
              showTitles: true,
              interval: (data.length / 6).ceilToDouble().clamp(1, double.infinity),
              getTitlesWidget: (value, meta) {
                final idx = value.toInt();
                if (idx >= 0 && idx < data.length) {
                  final ts = data[idx]['timestamp'] ?? '';
                  // 提取时间部分 HH:MM
                  if (ts is String && ts.length >= 16) {
                    return Text(ts.substring(11, 16),
                        style: const TextStyle(fontSize: 10));
                  }
                }
                return const Text('');
              },
            ),
          ),
          topTitles: const AxisTitles(sideTitles: SideTitles(showTitles: false)),
          rightTitles: const AxisTitles(sideTitles: SideTitles(showTitles: false)),
        ),
        lineBarsData: [
          LineChartBarData(
            spots: spots,
            isCurved: true,
            color: Colors.blue,
            barWidth: 2,
            dotData: const FlDotData(show: false),
            belowBarData: BarAreaData(
              show: true,
              color: Colors.blue.withValues(alpha: 0.1),
            ),
          ),
        ],
      ),
    );
  }

  /// 月视图 —— 柱状图显示每日用电量
  Widget _buildMonthlyChart() {
    final barGroups = <BarChartGroupData>[];

    double toDouble(dynamic value) {
      if (value is num) {
        return value.toDouble();
      }
      return double.tryParse(value?.toString() ?? '') ?? 0;
    }

    for (int i = 0; i < data.length; i++) {
      final item = data[i];
      final kwh = toDouble(item['daily_kwh'] ?? item['total_kwh'] ?? 0);
      barGroups.add(
        BarChartGroupData(
          x: i,
          barRods: [
            BarChartRodData(
              toY: kwh,
              color: Colors.blue,
              width: 12,
              borderRadius: const BorderRadius.vertical(top: Radius.circular(4)),
            ),
          ],
        ),
      );
    }

    if (barGroups.isEmpty) {
      return const Center(child: Text('暂无数据'));
    }

    return BarChart(
      BarChartData(
        barGroups: barGroups,
        gridData: const FlGridData(show: true),
        titlesData: FlTitlesData(
          leftTitles: AxisTitles(
            sideTitles: SideTitles(
              showTitles: true,
              reservedSize: 50,
              getTitlesWidget: (value, meta) =>
                  Text('${value.toStringAsFixed(1)}', style: const TextStyle(fontSize: 10)),
            ),
          ),
          bottomTitles: AxisTitles(
            sideTitles: SideTitles(
              showTitles: true,
              getTitlesWidget: (value, meta) {
                final idx = value.toInt();
                if (idx >= 0 && idx < data.length) {
                  final day = data[idx]['day'] ?? data[idx]['date'] ?? '';
                  if (day is String && day.length >= 10) {
                    return Text(day.substring(8, 10),
                        style: const TextStyle(fontSize: 10));
                  }
                }
                return const Text('');
              },
            ),
          ),
          topTitles: const AxisTitles(sideTitles: SideTitles(showTitles: false)),
          rightTitles: const AxisTitles(sideTitles: SideTitles(showTitles: false)),
        ),
      ),
    );
  }
}
