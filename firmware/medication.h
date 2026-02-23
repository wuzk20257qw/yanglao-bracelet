/**
 * 用药提醒模块头文件
 */

#ifndef MEDICATION_H
#define MEDICATION_H

#include "bracelet.h"
#include <stdint.h>
#include <stdbool.h>

// API端点
#define API_MEDICATION_PLAN     "/api/device/medication-plan"
#define API_MEDICATION_CONFIRM  "/api/device/medication-confirm"
#define API_MEDICATION_TIMEOUT  "/api/device/medication-timeout"

// 用药计划最大数量
#define MAX_MEDICATION_PLAN  16

// 用药记录
typedef struct {
    uint32_t reminder_id;
    char drug_name[64];
    char dose[32];
    uint32_t scheduled_time;
    uint32_t taken_time;
    char status[16];              // TAKEN/MISSED/TIMEOUT
} MedicationRecord;

// 用药上下文
typedef struct {
    MedicationReminder plan[MAX_MEDICATION_PLAN];
    uint8_t plan_count;
} MedicationContext;

// 函数声明

// 初始化
int medication_init(void);

// 任务
void medication_task(void *param);

// 计划同步
int medication_sync_plan(void);
void parse_medication_plan(const char *json);

// 提醒检查
void check_medication_reminders(void);

// 用药确认
int medication_confirm_taken(uint32_t reminder_id);

// 数据发送
int medication_send_confirmation(MedicationReminder *reminder);
void medication_send_timeout_alarm(MedicationReminder *reminder);

// JSON构造
char *build_medication_confirmation_json(MedicationReminder *reminder);
char *build_medication_timeout_json(MedicationReminder *reminder);

// 记录管理
void save_medication_record(MedicationReminder *reminder);
void load_medication_records(void);
int get_today_medication_records(MedicationRecord *records, uint8_t *count);

// 数据缓存
void cache_medication_data(const char *json_data);

// 工具函数
uint32_t get_today_start_time(void);

#endif // MEDICATION_H
