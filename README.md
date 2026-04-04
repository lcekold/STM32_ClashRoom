# 智慧教室管理系统 (ClashRoom)

校园教室智能管理系统，集成环境监测、交流电能计量、设备控制、自动铃声与远程管理功能。

## 系统架构

```
┌─────────────┐     MQTT      ┌──────────────┐     HTTP     ┌──────────────┐
│  Flutter APP │◄────────────►│  EMQX Broker  │              │  Flask 后端  │
│  (Android)   │              │broker.emqx.io │◄────────────►│  (SERVER)    │
└─────────────┘              └───────┬───────┘              └──────────────┘
                                     │ MQTT
                              ┌──────┴───────┐
                              │   ESP8266     │
                              │   Wi-Fi模块   │
                              └──────┬───────┘
                                     │ USART3
                              ┌──────┴───────┐     USART2    ┌──────────────┐
                              │   STM32      │◄─────────────►│  QT 客户端   │
                              │  F103C8T6    │  (USB转TTL)   │  (Windows)   │
                              └──────┬───────┘              └──────────────┘
                                     │
                    ┌────────┬───────┼────────┬────────┐
                    │        │       │        │        │
                  DHT11    MQ2   SUI-101A  蜂鸣器    风扇
                 温湿度   烟雾    电能计量   PA7     PB7继电器
                  PA5     PA1    USART1
```

## 通信链路

- **通信链A (远端):** STM32 ↔ ESP8266 ↔ MQTT Broker ↔ Flutter APP
- **通信链B (近端):** STM32 ↔ USB转TTL ↔ QT客户端 (Windows)
- **数据格式:** 统一JSON字符串

## 硬件接线

| 模块 | STM32引脚 | 外设 |
|------|-----------|------|
| DHT11 DATA | PA5 | GPIO |
| MQ2 AO | PA1 | ADC1 |
| SUI-101A RX/TX | PA9/PA10 | USART1 (9600bps) |
| ESP8266 RX/TX/RST | PB10/PB11/PB1 | USART3 (115200bps) |
| USB转TTL TXD/RXD | PA3/PA2 | USART2 (115200bps) |
| 蜂鸣器 I/O | PA7 | GPIO |
| 风扇继电器 | PB7 | GPIO |

## 项目目录

```
STM32_ClashRoom/
├── STM32_CODE/          # STM32单片机工程 (Keil MDK-ARM)
│   ├── Core/            # CubeMX生成的初始化代码
│   ├── HardWare/        # 自定义外设驱动
│   │   ├── Buzzer/      # 蜂鸣器驱动
│   │   ├── Fan/         # 风扇继电器驱动
│   │   ├── DHT11/       # 温湿度传感器驱动
│   │   ├── MQ2/         # 烟雾传感器驱动
│   │   ├── SUI_101A/    # 交流电能计量模块驱动
│   │   ├── ESP8266/     # WiFi模块AT指令驱动 + NTP时间同步
│   │   ├── MQTT/        # MQTT协议实现 (QoS0)
│   │   ├── Schedule/    # 课表铃声自动控制
│   │   └── SerialCmd/   # 串口JSON命令处理 (与QT通信)
│   ├── BSP/             # 板级支持 (DWT延时、printf重定向)
│   ├── ThirdParty/cJSON/# cJSON轻量JSON解析库
│   └── Drivers/         # STM32 HAL库 (勿修改)
├── QT_CODE/             # QT客户端工程 (Qt 5.15.2)
├── APP_CODE/            # Flutter手机APP工程 (Android)
├── SERVER_CODE/         # Flask后端服务 (Python)
└── README.md            # 本文件
```

## 环境要求

### STM32固件
- **IDE:** Keil MDK-ARM (uVision 5)
- **MCU:** STM32F103C8T6
- **CubeMX配置文件:** `STM32_CODE/STM32_CODE.ioc`
- **编译:** 打开 `STM32_CODE/MDK-ARM/STM32_CODE.uvprojx`，编译后烧录

**注意：** 新增的源文件需要手动添加到Keil工程中：
1. 在Keil中将以下文件添加到Source Group:
   - `HardWare/Buzzer/buzzer.c`
   - `HardWare/Fan/fan.c`
   - `HardWare/ESP8266/esp8266.c`
   - `HardWare/MQTT/mqtt.c`
   - `HardWare/Schedule/schedule.c`
   - `HardWare/SerialCmd/serial_cmd.c`
   - `ThirdParty/cJSON/cJSON.c`
2. 在 Options → C/C++ → Include Paths 中添加:
   - `HardWare/Buzzer`、`HardWare/Fan`、`HardWare/MQTT`、`HardWare/Schedule`、`HardWare/SerialCmd`、`ThirdParty/cJSON`

### QT客户端
- **Qt版本:** 5.15.2
- **所需模块:** `serialport`, `charts`, `sql`
- **编译:** 用Qt Creator打开 `QT_CODE/ClashRoom.pro`，构建运行

### Flutter APP
- **Flutter SDK:** 3.0+
- **目标平台:** Android (minSdkVersion 21)
- **编译运行:**
```bash
cd APP_CODE
flutter pub get
flutter run
```
4144


### Flask后端
- **Python:** 3.8+
- **启动:**
```bash
cd SERVER_CODE
pip install -r requirements.txt
python app.py
```
- 服务运行在 `http://localhost:5000`

## MQTT配置

| 参数 | 值 |
|------|-----|
| Broker | broker.emqx.io |
| 端口 | 1883 |
| 传感器数据主题 | classroom/sensor |
| 控制指令主题 | classroom/control |
| 设备状态主题 | classroom/status |

### JSON数据格式

**传感器上报 (STM32 → APP/QT):**
```json
{"temp":25,"humi":60,"smoke":1.2,"vrms":220.1,"irms":0.5,"power":110,"pf":0.99,"freq":50,"kwh":1.23,"fan":0,"buzzer":0}
```

**控制指令 (APP/QT → STM32):**
```json
{"cmd":"fan","val":1}
{"cmd":"buzzer","val":1}
```

## WiFi配置

修改 `STM32_CODE/Core/Src/main.c` 中的WiFi参数:
```c
#define WIFI_SSID       "your_wifi_ssid"
#define WIFI_PASSWORD   "your_wifi_password"
```

## 课表铃声时间

系统内置默认课表，上课/下课时蜂鸣器自动响5秒：

| 时段 | 节次 | 上课时间 | 下课时间 |
|------|------|----------|----------|
| 上午 | 1 | 08:00 | 08:45 |
| 上午 | 2 | 08:55 | 09:40 |
| 上午 | 3 | 09:50 | 10:35 |
| 上午 | 4 | 10:45 | 11:30 |
| 上午 | 5 | 11:40 | 12:00 |
| 下午 | 6 | 14:00 | 14:45 |
| 下午 | 7 | 14:55 | 15:40 |
| 下午 | 8 | 15:50 | 16:35 |
| 下午 | 9 | 16:45 | 17:30 |
| 晚上 | 10 | 17:40 | 18:25 |
| 晚上 | 11 | 18:35 | 19:20 |
| 晚上 | 12 | 19:30 | 20:15 |
| 晚上 | 13 | 20:25 | 21:10 |
| 晚上 | 14 | 21:20 | 22:00 |

## 用户角色权限

| 功能 | 管理员 | 教师 | 后勤 |
|------|--------|------|------|
| 查看传感器数据 | ✓ | ✓ | ✓ |
| 控制风扇/蜂鸣器 | ✓ | ✓ | ✗ |
| 能耗报表 | ✓ | ✓ | ✓ |
| 管理课表 | ✓ | ✓ | ✗ |
| 用户管理 | ✓ | ✗ | ✗ |

## Flask后端API

| 接口 | 方法 | 说明 |
|------|------|------|
| `/api/register` | POST | 用户注册 |
| `/api/login` | POST | 用户登录（返回JWT token） |
| `/api/energy/daily` | GET | 查询某日能耗数据 |
| `/api/energy/monthly` | GET | 查询某月能耗汇总 |
| `/api/schedule` | GET/POST | 课表查询/导入 |
