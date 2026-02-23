# 老人手环与后端服务API对接文档

## 概述

本文档描述老人手环固件与后端服务的API接口对接方案。

---

## 后端服务地址配置

### 配置文件位置
- **固件**: `e:/shiliulizi/test/yanglao/elder-bracelet/firmware/network.c`
- **小程序**: `e:/shiliulizi/test/yanglao/elder-bracelet/miniprogram/utils/request.js`

### 默认配置
```
Host: localhost
Port: 8080
Protocol: HTTP (生产环境建议HTTPS)
```

### 修改后端地址

#### 固件修改
编辑 `firmware/network.c` 第14-18行：
```c
static ServerConfig g_server_config = {
    .host = "api.eldercare.com",  // 修改为实际后端地址
    .port = 8080,                 // 修改为实际端口
    .use_ssl = true               // HTTPS改为true
};
```

#### 小程序修改
编辑 `miniprogram/utils/request.js` 第9行：
```javascript
const BASE_URL = 'http://localhost:8080/api'  // 修改为实际后端地址
```

---

## API接口列表

### 1. SOS紧急求助

**接口路径**: `POST /api/device/sos`

**请求参数**:
```json
{
  "elderId": 123,
  "deviceId": "BRACELET_001",
  "alarmType": "SOS",
  "latitude": 39.9042,
  "longitude": 116.4074,
  "notes": "老人感到不适"
}
```

**响应**:
```json
{
  "code": 200,
  "message": "SOS告警已发送"
}
```

**固件调用**: `alarm_send_sos()` in `firmware/alarm.c`

---

### 2. 跌倒告警

**接口路径**: `POST /api/device/fall`

**请求参数**:
```json
{
  "elderId": 123,
  "deviceId": "BRACELET_001",
  "alarmType": "FALL",
  "latitude": 39.9042,
  "longitude": 116.4074,
  "notes": "严重程度:8，置信度:95"
}
```

**响应**:
```json
{
  "code": 200,
  "message": "跌倒告警已发送"
}
```

**固件调用**: `fall_send_alarm()` in `firmware/alarm.c`

---

### 3. 上传健康数据

**接口路径**: `POST /api/device/health-data`

**请求参数**:
```json
{
  "elderId": 123,
  "deviceId": "BRACELET_001",
  "systolicBP": 120,
  "diastolicBP": 80,
  "heartRate": 75,
  "bloodOxygen": 98,
  "bloodSugar": 5.5,
  "temperature": 36.5,
  "steps": 3500,
  "calories": 150.5,
  "sleepDuration": 480,
  "deepSleep": 120,
  "recordTime": "2026-02-23T12:00:00",
  "dataSource": "DEVICE"
}
```

**响应**:
```json
{
  "code": 200,
  "message": "健康数据已保存"
}
```

**固件调用**: `upload_health_data()` in `firmware/sensors.c`

---

### 4. 批量上传健康数据

**接口路径**: `POST /api/device/health-data/batch`

**请求参数**:
```json
[
  {
    "elderId": 123,
    "deviceId": "BRACELET_001",
    "heartRate": 75,
    "bloodOxygen": 98,
    "dataSource": "DEVICE"
  },
  {
    "elderId": 123,
    "deviceId": "BRACELET_001",
    "heartRate": 76,
    "bloodOxygen": 97,
    "dataSource": "DEVICE"
  }
]
```

**响应**:
```json
{
  "code": 200,
  "message": "批量健康数据已保存"
}
```

---

### 5. 用药确认

**接口路径**: `POST /api/device/medication-confirm`

**请求参数**:
```json
{
  "elderId": 123,
  "deviceId": "BRACELET_001",
  "medicationRecordId": 456,
  "confirmStatus": "TAKEN",
  "notes": "老人主动确认已服用"
}
```

**confirmStatus取值**:
- `TAKEN`: 已服用
- `REFUSED`: 拒服
- `MISSED`: 漏服

**响应**:
```json
{
  "code": 200,
  "message": "用药已确认"
}
```

**固件调用**: `confirm_medication()` in `firmware/medication.c`

---

### 6. 上传设备位置

**接口路径**: `POST /api/device/location`

**请求参数**:
```json
{
  "elderId": 123,
  "deviceId": "BRACELET_001",
  "latitude": 39.9042,
  "longitude": 116.4074,
  "altitude": 50.5,
  "address": "北京市朝阳区",
  "locationType": "GPS"
}
```

**locationType取值**:
- `GPS`: GPS定位
- `BEACON`: 蓝牙Beacon室内定位
- `WIFI`: WiFi定位

**响应**:
```json
{
  "code": 200,
  "message": "位置已更新"
}
```

**固件调用**: `save_location_data()` in `firmware/sensors.c`

---

### 7. 设备心跳

**接口路径**: `POST /api/device/heartbeat`

**请求参数**:
```
?deviceId=BRACELET_001&batteryLevel=85
```

**响应**:
```json
{
  "code": 200,
  "message": "心跳已更新"
}
```

**固件调用**: `network_task()` in `firmware/network.c`

**心跳频率**: 建议每5分钟一次

---

### 8. 获取设备配置

**接口路径**: `GET /api/device/config/{elderId}`

**请求参数**:
- `elderId`: 老人ID（路径参数）

**响应**:
```json
{
  "code": 200,
  "data": {
    "elderId": 123,
    "elderName": "张三",
    "deviceId": "BRACELET_001",
    "sosEnabled": true,
    "fallDetectionEnabled": true,
    "vitalAbnormalEnabled": true,
    "heartRateInterval": 300,
    "bloodOxygenInterval": 600,
    "bloodPressureInterval": 1800,
    "alarmThreshold": {
      "heartRateHigh": 120,
      "heartRateLow": 50,
      "bloodOxygenLow": 90,
      "systolicBPHigh": 140,
      "diastolicBPHigh": 90
    },
    "medicationPlans": [
      {
        "id": 1,
        "medicationName": "阿司匹林",
        "dosage": "1片",
        "scheduleTime": "08:00",
        "frequency": "每日一次"
      }
    ]
  }
}
```

**固件调用**: `fetch_device_config()` in `firmware/network.c`

**获取频率**: 启动时获取，之后每24小时获取一次

---

### 9. 生命体征异常告警

**接口路径**: `POST /api/device/vital-abnormal`

**请求参数**:
```json
{
  "elderId": 123,
  "deviceId": "BRACELET_001",
  "abnormalType": "HEART_RATE_HIGH",
  "abnormalValue": "130 bpm",
  "normalRange": "50-120 bpm",
  "notes": "心率过高"
}
```

**abnormalType取值**:
- `HEART_RATE_HIGH`: 心率过高
- `HEART_RATE_LOW`: 心率过低
- `BLOOD_OXYGEN_LOW`: 血氧过低
- `BLOOD_PRESSURE_HIGH`: 血压过高

**响应**:
```json
{
  "code": 200,
  "message": "异常告警已发送"
}
```

**固件调用**: `alarm_send_vital_abnormal()` in `firmware/alarm.c`

---

## 后端数据库表

### devices - 设备表
```sql
CREATE TABLE IF NOT EXISTS devices (
    id BIGINT AUTO_INCREMENT PRIMARY KEY,
    device_id VARCHAR(100) NOT NULL UNIQUE,
    elder_id BIGINT,
    device_type VARCHAR(50),
    device_model VARCHAR(100),
    firmware_version VARCHAR(50),
    battery_level INT,
    last_heartbeat DATETIME,
    status VARCHAR(50),
    notes TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
);
```

### device_locations - 位置记录表
```sql
CREATE TABLE IF NOT EXISTS device_locations (
    id BIGINT AUTO_INCREMENT PRIMARY KEY,
    elder_id BIGINT NOT NULL,
    device_id VARCHAR(100) NOT NULL,
    latitude DECIMAL(10, 7),
    longitude DECIMAL(10, 7),
    altitude DECIMAL(10, 2),
    address VARCHAR(500),
    location_type VARCHAR(50),
    record_time DATETIME DEFAULT CURRENT_TIMESTAMP
);
```

### medication_records - 用药记录表
```sql
CREATE TABLE IF NOT EXISTS medication_records (
    id BIGINT AUTO_INCREMENT PRIMARY KEY,
    elder_id BIGINT NOT NULL,
    medication_name VARCHAR(200) NOT NULL,
    dosage VARCHAR(100),
    schedule_time DATETIME,
    status VARCHAR(50),
    confirm_time DATETIME,
    confirm_source VARCHAR(50),
    administered_by VARCHAR(100),
    notes TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
);
```

---

## 固件与后端对接流程

### 1. 设备初始化流程
```
1. 启动固件
2. 连接网络（WiFi/4G）
3. 发送设备心跳（注册设备）
4. 获取设备配置
5. 开始正常工作
```

### 2. 数据上传流程
```
1. 传感器采集数据
2. 检查网络连接
3. 构造JSON数据
4. 发送HTTP POST请求
5. 处理响应
   - 成功：记录日志
   - 失败：缓存到Flash，后续重试
```

### 3. 告警发送流程
```
1. 检测到异常（SOS/跌倒/生命体征异常）
2. 获取当前位置
3. 构造告警JSON
4. 发送HTTP POST请求
5. 处理响应
   - 成功：停止振动，显示已发送
   - 失败：缓存，持续振动
```

### 4. 心跳保活流程
```
1. 定时任务（每5分钟）
2. 构造心跳请求
3. 发送心跳
4. 更新设备状态
```

---

## 数据缓存机制

### 缓存场景
- 网络断开时的数据暂存
- 告警发送失败后的重试
- 健康数据批量上传

### 缓存策略
1. **Flash缓存告警数据**: 最多缓存10条告警
2. **Flash缓存健康数据**: 最多缓存50条健康数据
3. **重试机制**: 网络恢复后自动重试
4. **过期策略**: 缓存数据超过7天自动删除

---

## 错误处理

### 网络错误处理
```
HTTP状态码处理：
- 200: 成功
- 400: 请求参数错误
- 401: 未授权（设备未注册）
- 404: 接口不存在
- 500: 服务器内部错误
- 超时: 网络超时，重试3次
```

### 本地错误处理
```
1. 传感器读取失败：记录日志，不影响其他功能
2. 网络断开：启用离线模式，数据缓存
3. 电量过低：降低采集频率，发送低电量告警
```

---

## 安全机制

### 数据传输安全
- 生产环境使用HTTPS
- 请求头添加设备认证Token
- 敏感数据加密传输

### 数据存储安全
- 本地数据加密存储
- 定期清除缓存数据
- 防止数据泄露

---

## 测试建议

### 1. 单元测试
- 测试各传感器数据采集
- 测试JSON构造正确性
- 测试网络请求发送

### 2. 集成测试
- 测试完整的数据上传流程
- 测试告警发送和接收
- 测试设备注册和配置获取

### 3. 压力测试
- 测试并发请求处理
- 测试大量数据上传
- 测试断网重连场景

---

## 部署说明

### 后端部署
1. 创建数据库表（执行 `sql/device_tables.sql`）
2. 启动后端服务
3. 配置CORS允许手环和小程序访问

### 固件部署
1. 编译固件代码
2. 烧录到手环设备
3. 配置后端服务器地址
4. 测试网络连接

### 小程序部署
1. 修改 `utils/request.js` 中的 `BASE_URL`
2. 上传小程序到微信平台
3. 提交审核
4. 发布上线

---

## 后续优化

1. **OTA升级**: 支持固件远程升级
2. **数据压缩**: 压缩传输数据，节省流量
3. **MQTT协议**: 使用MQTT替代HTTP，降低功耗
4. **边缘计算**: 在设备端进行部分数据处理
5. **多设备协同**: 支持多个设备协同工作
