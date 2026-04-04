import 'package:flutter/material.dart';
import 'package:file_picker/file_picker.dart';
import 'dart:io';

/// 课表管理页面
class ScheduleScreen extends StatefulWidget {
  const ScheduleScreen({super.key});

  @override
  State<ScheduleScreen> createState() => _ScheduleScreenState();
}

class _ScheduleScreenState extends State<ScheduleScreen> {
  List<List<String>> _scheduleData = [];
  List<String> _headers = [];

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.all(16),
      child: Column(
        children: [
          // 导入按钮
          Row(
            children: [
              ElevatedButton.icon(
                icon: const Icon(Icons.upload_file),
                label: const Text('导入课表 (CSV)'),
                onPressed: _importCSV,
              ),
              const Spacer(),
              if (_scheduleData.isNotEmpty)
                Text('共 ${_scheduleData.length} 行',
                    style: const TextStyle(color: Colors.grey)),
            ],
          ),
          const SizedBox(height: 16),
          // 课表显示
          Expanded(
            child: _scheduleData.isEmpty
                ? const Center(
                    child: Column(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        Icon(Icons.calendar_month, size: 64, color: Colors.grey),
                        SizedBox(height: 16),
                        Text('请导入CSV格式的课表文件',
                            style: TextStyle(color: Colors.grey, fontSize: 16)),
                      ],
                    ),
                  )
                : SingleChildScrollView(
                    scrollDirection: Axis.horizontal,
                    child: SingleChildScrollView(
                      child: DataTable(
                        columns: _headers
                            .map((h) => DataColumn(label: Text(h,
                                style: const TextStyle(fontWeight: FontWeight.bold))))
                            .toList(),
                        rows: _scheduleData.map((row) {
                          return DataRow(
                            cells: row
                                .map((cell) => DataCell(Text(cell)))
                                .toList(),
                          );
                        }).toList(),
                      ),
                    ),
                  ),
          ),
        ],
      ),
    );
  }

  Future<void> _importCSV() async {
    final result = await FilePicker.platform.pickFiles(
      type: FileType.custom,
      allowedExtensions: ['csv'],
    );

    if (result == null || result.files.single.path == null) return;

    final file = File(result.files.single.path!);
    final lines = await file.readAsLines();

    if (lines.isEmpty) return;

    setState(() {
      _headers = lines.first.split(',').map((s) => s.trim()).toList();
      _scheduleData = lines
          .skip(1)
          .where((line) => line.trim().isNotEmpty)
          .map((line) => line.split(',').map((s) => s.trim()).toList())
          .toList();
    });

    if (mounted) {
      ScaffoldMessenger.of(context)
          .showSnackBar(SnackBar(content: Text('已导入 ${_scheduleData.length} 行课表数据')));
    }
  }
}
