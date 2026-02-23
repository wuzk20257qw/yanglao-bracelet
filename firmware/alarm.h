/**
 * 告警模块头文件
 */

#ifndef ALARM_H
#define ALARM_H

#include "bracelet.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

// API端点
#define API_SOS_ALARM           "/api/device/sos"
#define API_FALL_ALARM          "/api/device/fall"
#define API_VITAL_ABNORMAL      "/api/device/vital-abnormal"
#define API_BATTERY_WARNING     "/api/device/battery-warning"

// 告警配置
typedef struct {
    bool sos_enabled;             // SOS功能开关
    bool fall_detection_enabled;  // 跌倒检测开关
    bool vital_alarm_enabled;     // 生命体征告警开关
    uint8_t vital_alarm_threshold; // 告警阈值
} AlarmConfig;

// 告警事件
typedef struct {
    AlarmType type;
    uint32_t timestamp;
    char remark[128];
} AlarmEvent;

// 告警上下文
typedef struct {
    AlarmConfig config;
    uint32_t sos_countdown;
    bool sos_active;
    FallData current_fall;
    uint32_t fall_confirm_countdown;
    uint8_t fall_cancel_count;
} AlarmContext;

// 函数声明

// 初始化
int alarm_init(void);

// SOS相关
void sos_start_countdown(void);
void sos_cancel(void);
void sos_confirm(void);
int alarm_send_sos(void);

// 跌倒相关
void fall_start_confirmation(FallData *fall_data);
void fall_cancel(void);
void fall_send_alarm(void);

// 生命体征异常告警
int alarm_send_vital_abnormal(AlarmType type, SensorData *data);

// 低电量告警
int alarm_send_battery_warning(BatteryLevel level);

// 任务
void alarm_task(void *param);

// JSON构造
char *build_sos_alarm_json(LocationData *location);
char *build_fall_alarm_json(FallData *fall_data, LocationData *location);
char *build_vital_abnormal_json(AlarmType type, SensorData *data);
char *build_battery_warning_json(BatteryLevel level);

// 工具函数
const char *alarm_type_to_string(AlarmType type);
const char *vital_abnormal_content(AlarmType type, SensorData *data);
const char *battery_level_to_string(BatteryLevel level);

// 数据缓存
void cache_alarm_data(const char *json_data);
void record_alarm_event(AlarmType type, const char *remark);

// 响应处理
void handle_alarm_response(const char *response);

#endif // ALARM_H
