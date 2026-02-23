/**
 * 告警模块
 * 负责SOS求助、跌倒告警、生命体征异常告警等功能
 */

#include "alarm.h"
#include "bracelet.h"
#include "network.h"
#include "ui.h"
#include "vibration.h"

// 告警上下文
static AlarmContext g_alarm_context;

/**
 * 告警模块初始化
 */
int alarm_init(void) {
    memset(&g_alarm_context, 0, sizeof(AlarmContext));

    // 从Flash读取告警配置
    g_alarm_context.config = flash_read_alarm_config();

    LOG_INFO("Alarm module initialized");
    return 0;
}

/**
 * 启动SOS倒计时
 */
void sos_start_countdown(void) {
    g_alarm_context.sos_countdown = SOS_COUNTDOWN_TIME;

    // 显示SOS倒计时界面
    ui_show_sos_countdown(g_alarm_context.sos_countdown);

    // 持续振动
    vibration_pattern(VIBRATION_PATTERN_SOS);

    LOG_INFO("SOS countdown started: %d seconds", SOS_COUNTDOWN_TIME);
}

/**
 * 取消SOS
 */
void sos_cancel(void) {
    g_alarm_context.sos_countdown = 0;

    // 恢复正常界面
    ui_show_main_screen();

    // 停止振动
    vibration_stop();

    LOG_INFO("SOS cancelled by user");

    // 记录取消事件
    record_alarm_event(ALARM_SOS, "Cancelled by user");
}

/**
 * 确认SOS（倒计时结束）
 */
void sos_confirm(void) {
    // 设置SOS激活状态
    g_alarm_context.sos_active = true;

    // 显示SOS已激活界面
    ui_show_sos_active();

    // 持续振动
    vibration_pattern(VIBRATION_PATTERN_SOS);

    // 发送SOS告警到服务器
    alarm_send_sos();

    LOG_INFO("SOS confirmed and activated");

    // 记录SOS事件
    record_alarm_event(ALARM_SOS, "SOS activated");
}

/**
 * SOS任务（每秒执行）
 */
void alarm_task(void *param) {
    while (1) {
        // SOS倒计时处理
        if (g_alarm_context.sos_countdown > 0) {
            g_alarm_context.sos_countdown--;

            // 更新倒计时显示
            ui_update_sos_countdown(g_alarm_context.sos_countdown);

            // 倒计时结束，确认SOS
            if (g_alarm_context.sos_countdown == 0) {
                sos_confirm();
            }
        }

        // 跌倒确认倒计时处理
        if (g_alarm_context.fall_confirm_countdown > 0) {
            g_alarm_context.fall_confirm_countdown--;

            // 更新倒计时显示
            ui_update_fall_confirm_countdown(g_alarm_context.fall_confirm_countdown);

            // 倒计时结束，发送跌倒告警
            if (g_alarm_context.fall_confirm_countdown == 0) {
                fall_send_alarm();
            }
        }

        task_delay(1000); // 1秒
    }
}

/**
 * 启动跌倒确认倒计时
 */
void fall_start_confirmation(FallData *fall_data) {
    // 保存跌倒数据
    g_alarm_context.current_fall = *fall_data;
    g_alarm_context.fall_confirm_countdown = FALL_CONFIRM_TIME;

    // 显示跌倒确认界面
    ui_show_fall_confirm(gall_confirm_countdown);

    // 振动提醒
    vibration_pattern(VIBRATION_PATTERN_ALARM);

    LOG_INFO("Fall confirmation countdown started: %d seconds", FALL_CONFIRM_TIME);
}

/**
 * 取消跌倒告警
 */
void fall_cancel(void) {
    g_alarm_context.fall_confirm_countdown = 0;

    // 恢复正常界面
    ui_show_main_screen();

    // 停止振动
    vibration_stop();

    // 增加取消计数
    g_alarm_context.fall_cancel_count++;

    LOG_INFO("Fall alarm cancelled, cancel count: %d",
             g_alarm_context.fall_cancel_count);

    // 记录取消事件
    record_alarm_event(ALARM_FALL, "Cancelled by user");
}

/**
 * 确认跌倒（发送告警）
 */
void fall_send_alarm(void) {
    // 获取当前位置
    LocationData location;
    int ret = read_location(&location);

    // 构造告警数据
    char *json_data = build_fall_alarm_json(&g_alarm_context.current_fall,
                                            ret == 0 ? &location : NULL);

    // 发送告警到服务器
    int result = network_post_json(API_FALL_ALARM, json_data);

    if (result == 0) {
        LOG_INFO("Fall alarm sent successfully");
    } else {
        LOG_ERROR("Failed to send fall alarm: %d", result);
        // 失败则缓存，稍后重试
        cache_alarm_data(json_data);
    }

    free(json_data);

    // 显示告警已发送
    ui_show_alarm_sent(ALARM_FALL);

    // 持续振动直到响应
    vibration_pattern(VIBRATION_PATTERN_SOS);

    // 记录跌倒事件
    record_alarm_event(ALARM_FALL, "Fall alarm sent");
}

/**
 * 发送SOS告警
 */
int alarm_send_sos(void) {
    // 获取当前位置
    LocationData location;
    int ret = read_location(&location);

    // 构造SOS告警数据
    char *json_data = build_sos_alarm_json(ret == 0 ? &location : NULL);

    // 发送告警到服务器
    int result = network_post_json(API_SOS, json_data);

    if (result == 0) {
        LOG_INFO("SOS alarm sent successfully");
    } else {
        LOG_ERROR("Failed to send SOS alarm: %d", result);
        // 失败则缓存，稍后重试
        cache_alarm_data(json_data);
    }

    free(json_data);

    return result;
}

/**
 * 发送生命体征异常告警
 */
int alarm_send_vital_abnormal(AlarmType type, SensorData *data) {
    // 构造告警数据
    char *json_data = build_vital_abnormal_json(type, data);

    // 发送告警到服务器
    int result = network_post_json(API_VITAL_ABNORMAL, json_data);

    if (result == 0) {
        LOG_INFO("Vital abnormal alarm sent successfully, type=%d", type);
    } else {
        LOG_ERROR("Failed to send vital abnormal alarm: %d", result);
        cache_alarm_data(json_data);
    }

    free(json_data);

    return result;
}

/**
 * 发送低电量告警
 */
int alarm_send_battery_warning(BatteryLevel level) {
    // 构造告警数据
    char *json_data = build_battery_warning_json(level);

    // 发送告警到服务器
    int result = network_post_json(API_BATTERY_WARNING, json_data);

    if (result == 0) {
        LOG_INFO("Battery warning sent successfully, level=%d", level);
    }

    free(json_data);

    return result;
}

/**
 * 构造SOS告警JSON
 */
char *build_sos_alarm_json(LocationData *location) {
    char *json = (char *)malloc(512);
    if (location) {
        snprintf(json, 512,
                 "{"
                 "\"elderId\":%lu,"
                 "\"deviceId\":\"%s\","
                 "\"alarmType\":\"SOS\","
                 "\"latitude\":%.6f,"
                 "\"longitude\":%.6f"
                 "}",
                 g_context.elder_id,
                 g_context.device_id,
                 location->latitude,
                 location->longitude);
    } else {
        snprintf(json, 512,
                 "{"
                 "\"elderId\":%lu,"
                 "\"deviceId\":\"%s\","
                 "\"alarmType\":\"SOS\""
                 "}",
                 g_context.elder_id,
                 g_context.device_id);
    }
    return json;
}

/**
 * 构造跌倒告警JSON
 */
char *build_fall_alarm_json(FallData *fall_data, LocationData *location) {
    char *json = (char *)malloc(512);
    if (location) {
        snprintf(json, 512,
                 "{"
                 "\"elderId\":%lu,"
                 "\"deviceId\":\"%s\","
                 "\"alarmType\":\"FALL\","
                 "\"latitude\":%.6f,"
                 "\"longitude\":%.6f,"
                 "\"notes\":\"严重程度:%d，置信度:%d\""
                 "}",
                 g_context.elder_id,
                 g_context.device_id,
                 location->latitude,
                 location->longitude,
                 fall_data->severity,
                 fall_data->confidence);
    } else {
        snprintf(json, 512,
                 "{"
                 "\"elderId\":%lu,"
                 "\"deviceId\":\"%s\","
                 "\"alarmType\":\"FALL\","
                 "\"notes\":\"严重程度:%d，置信度:%d\""
                 "}",
                 g_context.elder_id,
                 g_context.device_id,
                 fall_data->severity,
                 fall_data->confidence);
    }
    return json;
}

/**
 * 构造生命体征异常告警JSON
 */
char *build_vital_abnormal_json(AlarmType type, SensorData *data) {
    char *json = (char *)malloc(512);
    const char *type_str = alarm_type_to_string(type);
    const char *content = vital_abnormal_content(type, data);

    snprintf(json, 512,
             "{"
             "\"deviceId\":\"%s\","
             "\"elderId\":%d,"
             "\"alarmType\":\"VITAL_ABNORMAL\","
             "\"level\":2,"
             "\"content\":\"%s\","
             "\"vitalData\":{"
             "\"heartRate\":%d,"
             "\"bloodOxygen\":%d,"
             "\"systolicBP\":%d,"
             "\"diastolicBP\":%d,"
             "\"temperature\":%.1f"
             "},"
             "\"alarmTime\":%ld"
             "}",
             g_context.device_id,
             g_context.elder_id,
             content,
             data->heart_rate,
             data->blood_oxygen,
             data->systolic_bp,
             data->diastolic_bp,
             data->temperature,
             get_timestamp());

    return json;
}

/**
 * 构造低电量告警JSON
 */
char *build_battery_warning_json(BatteryLevel level) {
    char *json = (char *)malloc(512);
    const char *level_str = battery_level_to_string(level);

    snprintf(json, 512,
             "{"
             "\"deviceId\":\"%s\","
             "\"elderId\":%d,"
             "\"alarmType\":\"BATTERY_LOW\","
             "\"level\":1,"
             "\"content\":\"电量过低:%s\","
             "\"batteryLevel\":\"%s\","
             "\"alarmTime\":%ld"
             "}",
             g_context.device_id,
             g_context.elder_id,
             level_str,
             level_str,
             get_timestamp());

    return json;
}

/**
 * 告警类型转字符串
 */
const char *alarm_type_to_string(AlarmType type) {
    switch (type) {
        case ALARM_SOS: return "SOS";
        case ALARM_FALL: return "FALL";
        case ALARM_HEART_RATE_ABNORMAL: return "HEART_RATE";
        case ALARM_BLOOD_OXYGEN_LOW: return "BLOOD_OXYGEN";
        case ALARM_BLOOD_PRESSURE_ABNORMAL: return "BLOOD_PRESSURE";
        case ALARM_TEMPERATURE_ABNORMAL: return "TEMPERATURE";
        case ALARM_LOW_BATTERY: return "BATTERY";
        default: return "UNKNOWN";
    }
}

/**
 * 生命体征异常内容
 */
const char *vital_abnormal_content(AlarmType type, SensorData *data) {
    static char content[64];

    switch (type) {
        case ALARM_HEART_RATE_ABNORMAL:
            snprintf(content, 64, "心率异常:%dbpm", data->heart_rate);
            break;
        case ALARM_BLOOD_OXYGEN_LOW:
            snprintf(content, 64, "血氧过低:%d%%", data->blood_oxygen);
            break;
        case ALARM_BLOOD_PRESSURE_ABNORMAL:
            snprintf(content, 64, "血压异常:%d/%d", data->systolic_bp, data->diastolic_bp);
            break;
        case ALARM_TEMPERATURE_ABNORMAL:
            snprintf(content, 64, "体温异常:%.1f°C", data->temperature);
            break;
        default:
            snprintf(content, 64, "生命体征异常");
            break;
    }

    return content;
}

/**
 * 电池电量转字符串
 */
const char *battery_level_to_string(BatteryLevel level) {
    switch (level) {
        case BATTERY_LEVEL_CRITICAL: return "CRITICAL";
        case BATTERY_LEVEL_LOW: return "LOW";
        case BATTERY_LEVEL_NORMAL: return "NORMAL";
        case BATTERY_LEVEL_HIGH: return "HIGH";
        default: return "UNKNOWN";
    }
}

/**
 * 缓存告警数据
 */
void cache_alarm_data(const char *json_data) {
    // 将告警数据保存到Flash，待网络恢复后重试
    flash_save_alarm_cache(json_data);
}

/**
 * 记录告警事件
 */
void record_alarm_event(AlarmType type, const char *remark) {
    // 记录到Flash或发送到服务器
    AlarmEvent event;
    event.type = type;
    event.timestamp = get_timestamp();
    strncpy(event.remark, remark, sizeof(event.remark) - 1);

    flash_save_alarm_event(&event);
}

/**
 * 处理告警响应（来自服务器）
 */
void handle_alarm_response(const char *response) {
    // 解析响应
    // 停止振动
    vibration_stop();

    // 显示处理结果
    ui_show_alarm_response(response);

    // 清除SOS激活状态
    g_alarm_context.sos_active = false;

    LOG_INFO("Alarm response received: %s", response);
}
