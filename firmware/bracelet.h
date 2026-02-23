/**
 * 老人智能手环 - 主头文件
 */

#ifndef BRACELET_H
#define BRACELET_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

// 系统日志宏
#define LOG_INFO(fmt, ...)   printf("[INFO] " fmt "\n", ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)   printf("[WARN] " fmt "\n", ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...)  printf("[ERROR] " fmt "\n", ##__VA_ARGS__)

// 常量定义
#define DEVICE_ID_LENGTH        32
#define ELDER_ID_LENGTH         16
#define MAX_ELDER_NAME          32
#define UPLOAD_INTERVAL         300  // 5分钟
#define SOS_COUNTDOWN_TIME      15   // 15秒
#define FALL_CONFIRM_TIME       30   // 30秒
#define LOW_BATTERY_THRESHOLD   20   // 20%

// 系统状态
typedef enum {
    STATE_NORMAL,
    STATE_SOS_COUNTDOWN,
    STATE_SOS_ACTIVE,
    STATE_FALL_CONFIRM,
    STATE_CHARGING,
    STATE_LOW_POWER
} SystemState;

// 电池电量
typedef enum {
    BATTERY_LEVEL_CRITICAL = 0,   // < 10%
    BATTERY_LEVEL_LOW = 1,        // 10-20%
    BATTERY_LEVEL_NORMAL = 2,     // 20-80%
    BATTERY_LEVEL_HIGH = 3,       // > 80%
} BatteryLevel;

// 告警类型
typedef enum {
    ALARM_NONE = 0,
    ALARM_SOS,
    ALARM_FALL,
    ALARM_HEART_RATE_ABNORMAL,
    ALARM_BLOOD_OXYGEN_LOW,
    ALARM_BLOOD_PRESSURE_ABNORMAL,
    ALARM_TEMPERATURE_ABNORMAL,
    ALARM_LOW_BATTERY,
    ALARM_DEVICE_OFFLINE
} AlarmType;

// 振动模式
typedef enum {
    VIBRATION_PATTERN_NONE = 0,
    VIBRATION_PATTERN_SOS,
    VIBRATION_PATTERN_MEDICATION,
    VIBRATION_PATTERN_ALARM,
    VIBRATION_PATTERN_LOW_BATTERY,
    VIBRATION_PATTERN_NOTIFICATION
} VibrationPattern;

// 传感器数据结构
typedef struct {
    uint32_t timestamp;
    uint16_t heart_rate;          // 心率 bpm
    uint8_t blood_oxygen;         // 血氧 %
    uint16_t systolic_bp;         // 收缩压 mmHg
    uint16_t diastolic_bp;        // 舒张压 mmHg
    float temperature;            // 体温 °C
    uint32_t steps;               // 步数
    float calories;               // 卡路里
} SensorData;

// 跌倒数据结构
typedef struct {
    uint32_t timestamp;
    uint8_t severity;             // 严重程度 0-10
    uint8_t confidence;           // 置信度 0-100
    float impact_force;           // 冲击力
    float fall_angle;             // 跌倒角度
} FallData;

// 用药提醒结构
typedef struct {
    uint32_t reminder_id;
    char drug_name[64];
    char dose[32];
    uint32_t scheduled_time;
    uint8_t taken;                // 0-未服用 1-已服用
    uint32_t taken_time;          // 服用时间
} MedicationReminder;

// 位置数据结构
typedef struct {
    double latitude;
    double longitude;
    uint8_t accuracy;             // 精度 (米)
    uint32_t timestamp;
} LocationData;

// 配置结构
typedef struct {
    bool sos_enabled;             // SOS功能开关
    bool fall_detection_enabled;  // 跌倒检测开关
    bool location_enabled;        // 定位开关
    bool auto_upload_enabled;     // 自动上传开关
    uint8_t heartbeat_interval;   // 心率采集间隔(分钟)
    uint8_t blood_pressure_interval; // 血压采集间隔(分钟)
} BraceletConfig;

// 手环上下文
typedef struct {
    // 设备信息
    char device_id[DEVICE_ID_LENGTH];
    uint32_t elder_id;

    // 系统状态
    SystemState state;
    BraceletConfig config;

    // SOS相关
    uint32_t sos_cancel_countdown;
    bool sos_active;

    // 跌倒相关
    FallData current_fall;
    uint32_t fall_confirm_countdown;
    uint8_t fall_cancel_count;

    // 用药相关
    MedicationReminder *current_medication;

    // 健康数据缓存
    void *health_cache;

    // 时间戳
    uint32_t last_heartbeat_time;
    uint32_t last_upload_time;

    // 网络状态
    bool network_connected;

} BraceletContext;

// 事件类型
typedef enum {
    EVENT_NONE = 0,
    EVENT_SOS_PRESSED,
    EVENT_SOS_CANCELLED,
    EVENT_FALL_DETECTED,
    EVENT_FALL_CONFIRMED,
    EVENT_FALL_CANCELLED,
    EVENT_MEDICATION_REMINDER,
    EVENT_MEDICATION_TAKEN,
    EVENT_LOW_BATTERY,
    EVENT_SENSOR_DATA_READY,
    EVENT_NETWORK_CONNECTED,
    EVENT_NETWORK_DISCONNECTED,
    EVENT_BUTTON_PRESSED,
    EVENT_TOUCH_EVENT
} EventType;

// 事件结构
typedef struct {
    EventType type;
    uint32_t timestamp;
    void *data;
    uint16_t data_size;
} Event;

// 任务队列
typedef struct {
    Event event_queue[32];
    uint8_t head;
    uint8_t tail;
} TaskQueue;

// 任务优先级
typedef enum {
    TASK_PRIORITY_LOW = 0,
    TASK_PRIORITY_NORMAL,
    TASK_PRIORITY_HIGH,
    TASK_PRIORITY_CRITICAL
} TaskPriority;

// 函数声明

// 硬件初始化
void hardware_init(void);
void system_clock_config(void);
void gpio_init(void);
void timer_init(void);
void uart_init(uint8_t uart, uint32_t baudrate);
void i2c_init(uint8_t i2c, uint32_t frequency);
void spi_init(uint8_t spi, uint8_t mode, uint32_t baudrate);
void adc_init(void);

// 上下文管理
void context_init(BraceletContext *ctx);
void context_save(BraceletContext *ctx);

// 事件处理
void process_events(void);
void handle_sos_event(Event *event);
void handle_fall_event(Event *event);
void handle_medication_reminder(Event *event);
void handle_low_battery(Event *event);
void handle_sensor_data(Event *event);
void handle_network_connected(void);

// 数据处理
void check_abnormal_values(SensorData *data);
bool should_upload_data(void);
void health_data_upload(void);

// 任务调度
void task_scheduler_start(void);
void task_scheduler_run(void);

// 低功耗
void enter_low_power_mode(void);
void low_power_enter(void);
void low_power_exit(void);
void low_power_wait_for_wakeup(void);

// 工具函数
uint32_t get_timestamp(void);
char *serialize_health_data(void *data);
void *deserialize_health_data(const char *json);

// Flash读写
uint32_t flash_read_elder_id(void);
char *flash_read_device_id(void);
BraceletConfig flash_read_config(void);

#endif // BRACELET_H
