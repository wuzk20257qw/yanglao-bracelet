# 老人智能手环固件代码

## 项目简介

老人智能手环固件，基于嵌入式系统开发，提供健康监测、SOS求助、用药提醒等功能。

## 功能特性

### 核心功能
- **生命体征监测**：心率、血氧、血压、体温自动采集
- **SOS紧急求助**：一键求助，15秒倒计时确认
- **跌倒检测**：基于加速度传感器的自动跌倒检测
- **用药提醒**：定时提醒，确认机制
- **定位功能**：GPS定位，电子围栏
- **运动监测**：步数、卡路里统计
- **睡眠监测**：睡眠时长、深睡浅睡分析

### 辅助功能
- **消息通知**：接收家属和机构消息
- **低电量告警**：电量不足自动提醒
- **数据上传**：自动同步健康数据到服务器
- **离线缓存**：网络断开时数据本地缓存

## 目录结构

```
firmware/
├── main.c           # 主程序入口
├── bracelet.h       # 主头文件
├── sensors.c/h      # 传感器模块
├── alarm.c/h        # 告警模块
├── medication.c/h   # 用药提醒模块
├── network.c/h      # 网络模块
├── ui.c/h           # UI界面模块
├── battery.c/h      # 电池管理模块
└── README.md        # 本文件
```

## 编译说明

### 开发环境
- IDE：Keil MDK 或 STM32CubeIDE
- 编译器：ARM GCC 或 Keil C Compiler
- 目标平台：ARM Cortex-M4

### 编译步骤

1. 安装开发环境和必要的工具链
2. 克隆代码仓库
3. 打开项目文件（.uvprojx 或 .cproject）
4. 选择目标设备和编译配置
5. 编译项目

```bash
# 使用命令行编译
make clean
make all
```

## 烧录说明

### 使用ST-Link烧录

1. 连接ST-Link到开发板
2. 打开STM32CubeProgrammer
3. 选择连接设备
4. 加载编译生成的.hex或.bin文件
5. 点击"Start Programming"

### 使用串口烧录

1. 连接串口到开发板
2. 进入Bootloader模式
3. 使用STMFlashLoader或其他工具烧录

## 配置说明

### 服务器配置

修改 `network.c` 中的服务器地址：

```c
static ServerConfig g_server_config = {
    .host = "your-server.com",    // 修改为实际服务器地址
    .port = 8080,                  // 修改为实际端口
    .use_ssl = true                // 是否使用HTTPS
};
```

### WiFi配置

在首次启动时通过配套小程序配置WiFi网络。

### 老人ID配置

在首次配对时由后端分配，存储在Flash中。

## API接口

### 健康数据上传

```
POST /api/device/health-data
Content-Type: application/json

{
  "deviceId": "BR001",
  "elderId": 1,
  "data": {
    "heartRate": 75,
    "bloodOxygen": 98,
    "systolicBP": 120,
    "diastolicBP": 80,
    "temperature": 36.5
  },
  "recordTime": "2026-02-23T12:30:00"
}
```

### SOS告警

```
POST /api/device/sos
Content-Type: application/json

{
  "deviceId": "BR001",
  "elderId": 1,
  "alarmType": "SOS",
  "level": 3,
  "content": "紧急求助",
  "location": {
    "latitude": 39.908823,
    "longitude": 116.397470
  },
  "alarmTime": "2026-02-23T12:30:00"
}
```

### 跌倒告警

```
POST /api/device/fall
Content-Type: application/json

{
  "deviceId": "BR001",
  "elderId": 1,
  "alarmType": "FALL",
  "level": 3,
  "content": "跌倒告警",
  "fallData": {
    "severity": 5,
    "confidence": 85,
    "impactForce": 3200.0,
    "fallAngle": 75.0
  },
  "location": {
    "latitude": 39.908823,
    "longitude": 116.397470
  },
  "alarmTime": "2026-02-23T12:30:00"
}
```

### 用药确认

```
POST /api/device/medication-confirm
Content-Type: application/json

{
  "deviceId": "BR001",
  "elderId": 1,
  "reminderId": 1,
  "drugName": "阿司匹林",
  "dose": "100mg",
  "confirmTime": "2026-02-23T08:00:00",
  "status": "TAKEN"
}
```

## 硬件规格

### 必选硬件
- MCU：ARM Cortex-M4 (STM32F405/F411系列)
- 显示屏：1.3寸 OLED (128x128)
- 传感器：
  - MAX30102 心率血氧传感器
  - MPU6050 加速度计+陀螺仪
  - DS18B20 温度传感器
- 电池：500mAh 锂电池
- 按键：SOS按键 x1, 模式按键 x1
- 蓝牙：Nordic nRF52832 或 ESP32

### 可选硬件
- GPS模块：GPS-NEO6M
- 充电芯片：TP4056
- 震动马达

## 开发注意事项

1. **内存管理**：嵌入式系统内存有限，注意堆栈大小和内存分配
2. **功耗优化**：手环电池续航很重要，合理使用低功耗模式
3. **异常处理**：传感器读取失败、网络连接失败等情况需要妥善处理
4. **数据缓存**：网络不可用时数据需要本地缓存，待恢复后重传
5. **OTA升级**：预留OTA升级接口，方便固件更新

## 调试说明

### 串口调试

通过UART1（115200波特率）输出调试信息。

### 日志级别

```c
LOG_INFO(fmt, ...)   // 信息日志
LOG_WARN(fmt, ...)   // 警告日志
LOG_ERROR(fmt, ...)  // 错误日志
```

## 测试说明

### 功能测试

1. **传感器测试**：验证各传感器数据读取是否正常
2. **网络测试**：验证与服务器通信是否正常
3. **SOS测试**：验证SOS功能是否正常触发和发送
4. **跌倒测试**：模拟跌倒场景，验证检测准确性
5. **用药提醒测试**：验证提醒和确认功能

### 压力测试

1. **续航测试**：满电连续使用时间测试
2. **网络波动测试**：模拟网络不稳定场景
3. **传感器故障测试**：模拟传感器故障场景

## 许可证

本项目为养老系统项目的一部分，遵循项目整体许可证。

## 联系方式

如有问题或建议，请联系开发团队。
