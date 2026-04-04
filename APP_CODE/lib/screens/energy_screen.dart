import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../providers/auth_provider.dart';
import '../widgets/energy_chart.dart';

/// 能耗统计页面
class EnergyScreen extends StatefulWidget {
  const EnergyScreen({super.key});

  @override
  State<EnergyScreen> createState() => _EnergyScreenState();
}

class _EnergyScreenState extends State<EnergyScreen> {
  bool _isDaily = true;
  DateTime _selectedDate = DateTime.now();
  List<dynamic> _data = [];
  bool _isLoading = false;

  @override
  void initState() {
    super.initState();
    _loadData();
  }

  Future<void> _loadData() async {
    setState(() => _isLoading = true);

    try {
      final auth = context.read<AuthProvider>();
      final api = auth.authService.api;

      if (_isDaily) {
        final dateStr =
            '${_selectedDate.year}-${_selectedDate.month.toString().padLeft(2, '0')}-${_selectedDate.day.toString().padLeft(2, '0')}';
        _data = await api.getDailyEnergy(dateStr);
      } else {
        _data = await api.getMonthlyEnergy(
            _selectedDate.year, _selectedDate.month);
      }
    } catch (e) {
      // 后端未连接时使用空数据
      _data = [];
    }

    setState(() => _isLoading = false);
  }

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.all(16),
      child: Column(
        children: [
          // 工具栏
          Row(
            children: [
              ChoiceChip(
                label: const Text('日视图'),
                selected: _isDaily,
                onSelected: (v) {
                  setState(() => _isDaily = true);
                  _loadData();
                },
              ),
              const SizedBox(width: 8),
              ChoiceChip(
                label: const Text('月视图'),
                selected: !_isDaily,
                onSelected: (v) {
                  setState(() => _isDaily = false);
                  _loadData();
                },
              ),
              const Spacer(),
              TextButton.icon(
                icon: const Icon(Icons.calendar_today),
                label: Text(
                    '${_selectedDate.year}/${_selectedDate.month}/${_selectedDate.day}'),
                onPressed: () async {
                  final date = await showDatePicker(
                    context: context,
                    initialDate: _selectedDate,
                    firstDate: DateTime(2024),
                    lastDate: DateTime.now(),
                  );
                  if (date != null) {
                    _selectedDate = date;
                    _loadData();
                  }
                },
              ),
            ],
          ),
          const SizedBox(height: 16),
          // 图表
          Expanded(
            child: _isLoading
                ? const Center(child: CircularProgressIndicator())
                : _data.isEmpty
                    ? const Center(child: Text('暂无数据'))
                    : EnergyChart(data: _data, isDaily: _isDaily),
          ),
        ],
      ),
    );
  }
}
