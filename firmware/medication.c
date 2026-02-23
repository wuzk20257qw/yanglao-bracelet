/**
 * 用药提醒模块
 * 负责用药提醒、用药记录、用药计划同步等功能
 */

#include "medication.h"
#include "bracelet.h"
#include "network.h"
#include "ui.h"
#include "vibration.h"
#include <string.h>

// 用药上下文
static MedicationContext g_med_context;

/**
 * 用药模块初始化
 */
int medication_init(void) {
    memset(&g_med_context, 0, sizeof(MedicationContext));

    // 初始化用药计划列表
    g_med_context.plan_count = 0;

    // 从Flash读取用药记录
    load_medication_records();

    LOG_INFO("Medication module initialized");
    return 0;
}

/**
 * 用药提醒任务
 */
void medication_task(void *param) {
    uint32_t current_time;
    uint32_t last_sync_time = 0;

    while (1) {
        current_time = get_timestamp();

        // 每小时同步一次用药计划
        if (current_time - last_sync_time >= 3600) {
            medication_sync_plan();
            last_sync_time = current_time;
        }

        // 检查待提醒的用药
        check_medication_reminders();

        task_delay(60000); // 1分钟检查一次
    }
}

/**
 * 同步用药计划
 */
int medication_sync_plan(void) {
    // 构造请求
    char request[256];
    snprintf(request, 256,
             "{\"deviceId\":\"%s\",\"elderId\":%d}",
             g_context.device_id,
             g_context.elder_id);

    // 发送请求到服务器
    char *response = network_post_json_sync(API_MEDICATION_PLAN, request);

    if (response != NULL) {
        // 解析响应
        parse_medication_plan(response);
        free(response);

        LOG_INFO("Medication plan synced successfully");
        return 0;
    } else {
        LOG_ERROR("Failed to sync medication plan");
        return -1;
    }
}

/**
 * 解析用药计划
 */
void parse_medication_plan(const char *json) {
    // 解析JSON格式的用药计划
    // 实际实现需要JSON解析库

    // 示例数据
    g_med_context.plan_count = 3;

    // 用药计划1
    g_med_context.plan[0].reminder_id = 1;
    strncpy(g_med_context.plan[0].drug_name, "阿司匹林", 63);
    strncpy(g_med_context.plan[0].dose, "100mg", 31);
    g_med_context.plan[0].scheduled_time = get_timestamp() + 300; // 5分钟后
    g_med_context.plan[0].taken = 0;
    g_med_context.plan[0].taken_time = 0;

    // 用药计划2
    g_med_context.plan[1].reminder_id = 2;
    strncpy(g_med_context.plan[1].drug_name, "降压药", 63);
    strncpy(g_med_context.plan[1].dose, "1片", 31);
    g_med_context.plan[1].scheduled_time = get_timestamp() + 5400; // 1.5小时后
    g_med_context.plan[1].taken = 0;
    g_med_context.plan[1].taken_time = 0;

    LOG_INFO("Parsed %d medication reminders", g_med_context.plan_count);
}

/**
 * 检查用药提醒
 */
void check_medication_reminders(void) {
    uint32_t current_time = get_timestamp();

    for (uint8_t i = 0; i < g_med_context.plan_count; i++) {
        MedicationReminder *reminder = &g_med_context.plan[i];

        // 跳过已服用的
        if (reminder->taken) {
            continue;
        }

        // 检查是否到达提醒时间
        if (current_time >= reminder->scheduled_time &&
            !reminder->notified) {
            // 发送提醒事件
            event_queue_push(EVENT_MEDICATION_REMINDER,
                            reminder,
                            sizeof(MedicationReminder));

            // 标记为已通知
            reminder->notified = true;

            LOG_INFO("Medication reminder triggered: %s", reminder->drug_name);
        }

        // 检查超时（超过30分钟未服用）
        if (current_time >= reminder->scheduled_time + 1800 &&
            !reminder->taken) {
            // 发送超时告警
            medication_send_timeout_alarm(reminder);
        }
    }
}

/**
 * 确认用药
 */
int medication_confirm_taken(uint32_t reminder_id) {
    // 查找对应的提醒
    MedicationReminder *reminder = NULL;
    for (uint8_t i = 0; i < g_med_context.plan_count; i++) {
        if (g_med_context.plan[i].reminder_id == reminder_id) {
            reminder = &g_med_context.plan[i];
            break;
        }
    }

    if (reminder == NULL) {
        LOG_ERROR("Medication reminder not found: %d", reminder_id);
        return -1;
    }

    // 标记为已服用
    reminder->taken = 1;
    reminder->taken_time = get_timestamp();

    // 发送确认到服务器
    medication_send_confirmation(reminder);

    // 保存记录
    save_medication_record(reminder);

    // 停止振动
    vibration_stop();

    // 显示确认界面
    ui_show_medication_confirmed(reminder);

    LOG_INFO("Medication confirmed: %s", reminder->drug_name);
    return 0;
}

/**
 * 发送用药确认到服务器
 */
int medication_send_confirmation(MedicationReminder *reminder) {
    // 构造确认数据
    char *json_data = build_medication_confirmation_json(reminder);

    // 发送到服务器
    int result = network_post_json(API_MEDICATION_CONFIRM, json_data);

    if (result == 0) {
        LOG_INFO("Medication confirmation sent successfully");
    } else {
        LOG_ERROR("Failed to send medication confirmation: %d", result);
        // 缓存，稍后重试
        cache_medication_data(json_data);
    }

    free(json_data);
    return result;
}

/**
 * 发送用药超时告警
 */
void medication_send_timeout_alarm(MedicationReminder *reminder) {
    // 构造告警数据
    char *json_data = build_medication_timeout_json(reminder);

    // 发送到服务器
    int result = network_post_json(API_MEDICATION_TIMEOUT, json_data);

    if (result == 0) {
        LOG_INFO("Medication timeout alarm sent: %s", reminder->drug_name);
    }

    free(json_data);
}

/**
 * 构造用药确认JSON
 */
char *build_medication_confirmation_json(MedicationReminder *reminder) {
    char *json = (char *)malloc(512);
    snprintf(json, 512,
             "{"
             "\"deviceId\":\"%s\","
             "\"elderId\":%d,"
             "\"reminderId\":%d,"
             "\"drugName\":\"%s\","
             "\"dose\":\"%s\","
             "\"confirmTime\":%ld,"
             "\"status\":\"TAKEN\""
             "}",
             g_context.device_id,
             g_context.elder_id,
             reminder->reminder_id,
             reminder->drug_name,
             reminder->dose,
             reminder->taken_time);
    return json;
}

/**
 * 构造用药超时JSON
 */
char *build_medication_timeout_json(MedicationReminder *reminder) {
    char *json = (char *)malloc(512);
    snprintf(json, 512,
             "{"
             "\"deviceId\":\"%s\","
             "\"elderId\":%d,"
             "\"reminderId\":%d,"
             "\"drugName\":\"%s\","
             "\"dose\":\"%s\","
             "\"scheduledTime\":%ld,"
             "\"timeoutTime\":%ld,"
             "\"status\":\"TIMEOUT\""
             "}",
             g_context.device_id,
             g_context.elder_id,
             reminder->reminder_id,
             reminder->drug_name,
             reminder->dose,
             reminder->scheduled_time,
             get_timestamp());
    return json;
}

/**
 * 保存用药记录
 */
void save_medication_record(MedicationReminder *reminder) {
    MedicationRecord record;
    record.reminder_id = reminder->reminder_id;
    strncpy(record.drug_name, reminder->drug_name, 63);
    strncpy(record.dose, reminder->dose, 31);
    record.scheduled_time = reminder->scheduled_time;
    record.taken_time = reminder->taken_time;
    record.status = reminder->taken ? "TAKEN" : "MISSED";

    // 保存到Flash
    flash_save_medication_record(&record);
}

/**
 * 加载用药记录
 */
void load_medication_records(void) {
    // 从Flash加载用药记录
    // 实际实现需要遍历Flash中的记录
    LOG_INFO("Loaded medication records");
}

/**
 * 获取今日用药记录
 */
int get_today_medication_records(MedicationRecord *records, uint8_t *count) {
    // 获取今日的用药记录
    uint8_t index = 0;
    uint32_t today_start = get_today_start_time();

    // 从Flash读取记录并筛选
    MedicationRecord temp;
    while (flash_read_next_record(&temp) == 0 && index < *count) {
        if (temp.taken_time >= today_start) {
            records[index++] = temp;
        }
    }

    *count = index;
    return 0;
}

/**
 * 缓存用药数据
 */
void cache_medication_data(const char *json_data) {
    // 保存到Flash，待网络恢复后重试
    flash_save_medication_cache(json_data);
}

/**
 * 获取今日开始时间（0点）
 */
uint32_t get_today_start_time(void) {
    uint32_t current_time = get_timestamp();
    return (current_time / 86400) * 86400;
}
