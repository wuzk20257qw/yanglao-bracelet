/**
 * 老人智能手环主程序
 * 平台：基于ARM Cortex-M的嵌入式系统
 * 功能：健康监测、SOS求助、用药提醒、数据上传
 */

#include "bracelet.h"
#include "sensors.h"
#include "network.h"
#include "ui.h"
#include "alarm.h"
#include "medication.h"
#include "battery.h"

// 全局变量
BraceletContext g_context;
TaskQueue g_task_queue;

/**
 * 主函数
 */
int main(void) {
    // 硬件初始化
    hardware_init();

    // 初始化各个模块
    sensors_init();
    network_init();
    ui_init();
    alarm_init();
    medication_init();
    battery_init();

    // 初始化上下文
    context_init(&g_context);

    // 启动任务调度器
    task_scheduler_start();

    // 主循环
    while (1) {
        task_scheduler_run();
        process_events();
        enter_low_power_mode();
    }

    return 0;
}

/**
 * 硬件初始化
 */
void hardware_init(void) {
    // 时钟初始化
    system_clock_config();

    // GPIO初始化
    gpio_init();

    // 定时器初始化
    timer_init();

    // UART初始化（调试用）
    uart_init(UART_DEBUG, 115200);

    // I2C初始化（传感器）
    i2c_init(I2C_SENSORS, 400000);

    // SPI初始化（显示屏）
    spi_init(SPI_DISPLAY, SPI_MODE_0, 1000000);

    // ADC初始化（电池检测）
    adc_init();

    LOG_INFO("Hardware initialized successfully");
}

/**
 * 上下文初始化
 */
void context_init(BraceletContext *ctx) {
    memset(ctx, 0, sizeof(BraceletContext));

    // 从Flash读取老人ID
    ctx->elder_id = flash_read_elder_id();

    // 读取设备ID
    ctx->device_id = flash_read_device_id();

    // 读取配置
    ctx->config = flash_read_config();

    // 初始化状态
    ctx->state = STATE_NORMAL;
    ctx->last_heartbeat_time = get_timestamp();
    ctx->last_upload_time = get_timestamp();

    LOG_INFO("Context initialized: elder_id=%d, device_id=%s",
             ctx->elder_id, ctx->device_id);
}

/**
 * 事件处理
 */
void process_events(void) {
    Event event;

    while (event_queue_pop(&g_task_queue.event_queue, &event) == 0) {
        switch (event.type) {
            case EVENT_SOS_PRESSED:
                handle_sos_event(&event);
                break;

            case EVENT_FALL_DETECTED:
                handle_fall_event(&event);
                break;

            case EVENT_MEDICATION_REMINDER:
                handle_medication_reminder(&event);
                break;

            case EVENT_LOW_BATTERY:
                handle_low_battery(&event);
                break;

            case EVENT_SENSOR_DATA_READY:
                handle_sensor_data(&event);
                break;

            case EVENT_NETWORK_CONNECTED:
                handle_network_connected();
                break;

            default:
                LOG_WARN("Unknown event type: %d", event.type);
                break;
        }
    }
}

/**
 * 处理SOS事件
 */
void handle_sos_event(Event *event) {
    LOG_INFO("SOS event triggered");

    // 检查是否在倒计时中
    if (g_context.sos_cancel_countdown > 0) {
        // 取消SOS
        sos_cancel();
        return;
    }

    // 启动SOS倒计时
    sos_start_countdown();
}

/**
 * 处理跌倒事件
 */
void handle_fall_event(Event *event) {
    FallData *fall_data = (FallData *)event.data;

    LOG_INFO("Fall detected: severity=%d, confidence=%d",
             fall_data->severity, fall_data->confidence);

    // 启动跌倒确认倒计时
    fall_start_confirmation(fall_data);
}

/**
 * 处理用药提醒
 */
void handle_medication_reminder(Event *event) {
    MedicationReminder *reminder = (MedicationReminder *)event.data;

    LOG_INFO("Medication reminder: drug=%s, dose=%s",
             reminder->drug_name, reminder->dose);

    // 显示提醒
    ui_show_medication_reminder(reminder);

    // 振动提醒
    vibration_pattern(VIBRATION_PATTERN_MEDICATION);

    // 等待用户确认
    g_context.current_medication = reminder;
}

/**
 * 处理低电量事件
 */
void handle_low_battery(Event *event) {
    BatteryLevel level = *(BatteryLevel *)event.data;

    LOG_WARN("Low battery: %d%%", level);

    // 显示电量警告
    ui_show_battery_warning(level);

    // 振动提醒
    vibration_pattern(VIBRATION_PATTERN_LOW_BATTERY);

    // 发送低电量告警到服务器
    alarm_send_battery_warning(level);
}

/**
 * 处理传感器数据
 */
void handle_sensor_data(Event *event) {
    SensorData *sensor_data = (SensorData *)event.data;

    // 保存到缓存
    health_cache_add(&g_context.health_cache, sensor_data);

    // 检查异常值
    check_abnormal_values(sensor_data);

    // 定时上传数据
    if (should_upload_data()) {
        health_data_upload();
    }
}

/**
 * 检查异常值
 */
void check_abnormal_values(SensorData *data) {
    bool abnormal = false;
    AlarmType alarm_type = ALARM_NONE;

    // 检查心率
    if (data->heart_rate > 120 || data->heart_rate < 50) {
        abnormal = true;
        alarm_type = ALARM_HEART_RATE_ABNORMAL;
        LOG_WARN("Abnormal heart rate: %d", data->heart_rate);
    }

    // 检查血氧
    if (data->blood_oxygen < 90) {
        abnormal = true;
        alarm_type = ALARM_BLOOD_OXYGEN_LOW;
        LOG_WARN("Low blood oxygen: %d%%", data->blood_oxygen);
    }

    // 检查血压
    if (data->systolic_bp >= 180 || data->systolic_bp <= 90) {
        abnormal = true;
        alarm_type = ALARM_BLOOD_PRESSURE_ABNORMAL;
        LOG_WARN("Abnormal blood pressure: %d/%d",
                 data->systolic_bp, data->diastolic_bp);
    }

    // 检查体温
    if (data->temperature >= 38.0 || data->temperature <= 35.0) {
        abnormal = true;
        alarm_type = ALARM_TEMPERATURE_ABNORMAL;
        LOG_WARN("Abnormal temperature: %.1f°C", data->temperature);
    }

    // 发送告警
    if (abnormal) {
        alarm_send_vital_abnormal(alarm_type, data);
        vibration_pattern(VIBRATION_PATTERN_ALARM);
    }
}

/**
 * 判断是否应该上传数据
 */
bool should_upload_data(void) {
    uint32_t current_time = get_timestamp();

    // 每隔5分钟上传一次
    if (current_time - g_context.last_upload_time >= UPLOAD_INTERVAL) {
        g_context.last_upload_time = current_time;
        return true;
    }

    return false;
}

/**
 * 健康数据上传
 */
void health_data_upload(void) {
    // 获取缓存数据
    SensorDataArray data_array;
    health_cache_get_all(&g_context.health_cache, &data_array);

    // 序列化数据
    char *json_data = serialize_health_data(&data_array);

    // 发送到服务器
    int result = network_post_json(API_HEALTH_DATA_UPLOAD, json_data);

    if (result == 0) {
        LOG_INFO("Health data uploaded successfully");
        // 清空缓存
        health_cache_clear(&g_context.health_cache);
    } else {
        LOG_ERROR("Failed to upload health data: %d", result);
    }

    free(json_data);
}

/**
 * 处理网络连接成功
 */
void handle_network_connected(void) {
    LOG_INFO("Network connected");

    // 同步时间
    time_sync();

    // 上传积压数据
    upload_pending_data();

    // 下载用药计划
    medication_sync_plan();
}

/**
 * 进入低功耗模式
 */
void enter_low_power_mode(void) {
    // 检查是否有待处理任务
    if (task_queue_has_pending(&g_task_queue)) {
        return;
    }

    // 进入低功耗模式
    low_power_enter();

    // 等待中断唤醒
    low_power_wait_for_wakeup();

    // 退出低功耗模式
    low_power_exit();
}

/**
 * 系统时钟配置
 */
void system_clock_config(void) {
    // 配置系统时钟为80MHz
    // 具体实现取决于硬件平台
}

/**
 * 任务调度器启动
 */
void task_scheduler_start(void) {
    // 启动各个任务
    task_create("sensor_task", sensor_task, TASK_PRIORITY_HIGH, 2048);
    task_create("network_task", network_task, TASK_PRIORITY_NORMAL, 4096);
    task_create("ui_task", ui_task, TASK_PRIORITY_NORMAL, 4096);
    task_create("alarm_task", alarm_task, TASK_PRIORITY_CRITICAL, 2048);
    task_create("medication_task", medication_task, TASK_PRIORITY_LOW, 2048);
    task_create("battery_task", battery_task, TASK_PRIORITY_LOW, 1024);

    LOG_INFO("Task scheduler started");
}

/**
 * 任务调度器运行
 */
void task_scheduler_run(void) {
    // 运行任务调度器
    task_scheduler_yield();
}
