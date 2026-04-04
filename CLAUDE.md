# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

ClashRoom is an STM32-based IoT smart classroom management system. It collects environment data (temperature, humidity, smoke) and AC electrical parameters (voltage, current, power, power factor, frequency, energy), controls devices (fan, buzzer), and communicates with a Flutter mobile APP (via MQTT) and a Qt desktop client (via serial port). A Flask backend provides user authentication and energy data persistence.

## Hardware

- **MCU:** STM32F103C8T6 (Cortex-M3, 72MHz HSE+PLL)
- **Sensors:** DHT11 (temp/humidity, GPIO PA5 bit-bang), MQ2 (smoke, ADC1 PA1)
- **Power meter:** SUI-101A module (USART1 PA9/PA10, 9600bps, custom binary protocol)
- **Connectivity:** ESP8266 Wi-Fi module (USART3 PB10/PB11, 115200bps, RST=PB1)
- **QT serial link:** USART2 PA2/PA3 (115200bps) via USB-TTL adapter
- **Actuators:** Buzzer (PA7, active high), Fan relay (PB7, active high)

## Build

- **IDE/Toolchain:** Keil MDK-ARM (uVision)
- **Project file:** `STM32_CODE/MDK-ARM/STM32_CODE.uvprojx`
- **CubeMX config:** `STM32_CODE/STM32_CODE.ioc`
- Build via Keil GUI or command line: `"C:/Keil_v5/UV4/UV4.exe" -b STM32_CODE/MDK-ARM/STM32_CODE.uvprojx -o build.log`
- No RTOS — bare-metal super-loop architecture

## Multi-Project Structure

```
STM32_CODE/    — STM32 firmware (Keil MDK-ARM)
QT_CODE/       — Qt 5.15.2 desktop client (Windows, serial port)
APP_CODE/      — Flutter mobile app (Android, MQTT)
SERVER_CODE/   — Flask backend (Python, REST API + MQTT listener)
```

## STM32 Code Structure

All firmware lives under `STM32_CODE/`:

- `Core/Src/main.c` — Super-loop entry: 1-second periodic sensor read → JSON pack → MQTT publish + serial send to QT. Also handles MQTT/serial control commands and schedule bell checking. `HAL_UART_RxCpltCallback` dispatches USART1→SUI-101A, USART2→SerialCmd, USART3→ESP8266.
- `Core/Src/` — CubeMX-generated peripheral init files (gpio.c, adc.c, usart.c, dma.c)
- `HardWare/` — Custom external module drivers:
  - `SUI_101A/` — AC power meter (USART1 interrupt RX, binary protocol, 200ms blocking query)
  - `DHT11/` — Temperature/humidity sensor (DWT bit-bang)
  - `MQ2/` — Smoke sensor (ADC1 → percentage)
  - `ESP8266/` — WiFi AT command driver (USART3 interrupt RX + ring buffer, NTP time sync)
  - `MQTT/` — MQTT 3.1.1 protocol (manual packet construction, QoS0, CONNECT/PUBLISH/SUBSCRIBE/PINGREQ)
  - `Buzzer/` — Buzzer GPIO control (PA7)
  - `Fan/` — Fan relay GPIO control (PB7)
  - `Schedule/` — Class bell scheduler (time-based buzzer trigger, NTP-synced)
  - `SerialCmd/` — USART2 JSON command processing (line-buffered, cJSON parse)
- `BSP/` — Board support (DWT delay, printf redirect)
- `ThirdParty/cJSON/` — Lightweight JSON parser library
- `Drivers/` — STM32 HAL library and CMSIS (vendor-provided, do not modify)

## Communication Protocol

- **Data format:** JSON over both MQTT and serial
- **MQTT topics:** `classroom/sensor` (STM32→APP), `classroom/control` (APP→STM32), `classroom/status`
- **Serial (USART2):** newline-delimited JSON, same format as MQTT
- **Sensor JSON:** `{"temp":25,"humi":60,"smoke":1.2,"vrms":220.1,"irms":0.5,"power":110,"pf":0.99,"freq":50,"kwh":1.23,"fan":0,"buzzer":0}`
- **Control JSON:** `{"cmd":"fan","val":1}` or `{"cmd":"buzzer","val":1}`

## Key Conventions

- CubeMX-generated code uses `/* USER CODE BEGIN/END */` markers. Only edit within these markers in CubeMX-managed files, or regeneration will overwrite changes.
- Custom drivers in `HardWare/`, `BSP/`, and `ThirdParty/` are fully user-owned and safe to edit freely.
- UART RX uses interrupt mode (`HAL_UART_Receive_IT`) with single-byte reception, re-armed in each callback.
- Global sensor data is exposed via `extern volatile` variables (Vrms, Irms, etc. in sui101a.h; DHT11_Data in dht11.h; MQ2_Quality in mq2.h).
- NTP time is maintained in `ntp_hour`/`ntp_minute`/`ntp_second` globals (esp8266.h), ticked every second in the main loop via `NTP_TimeTick()`.
- MQTT control messages are handled via `__weak` callback `MQTT_OnControlMessage()`, overridden in main.c.
- WiFi credentials are defined as macros in main.c (`WIFI_SSID`, `WIFI_PASSWORD`).

## Keil Project Setup for New Files

New source files must be manually added to the Keil project:
- Add `.c` files to a Source Group
- Add parent directories to Include Paths (Options → C/C++ → Include Paths)
- Required paths: `HardWare/Buzzer`, `HardWare/Fan`, `HardWare/MQTT`, `HardWare/Schedule`, `HardWare/SerialCmd`, `ThirdParty/cJSON`
