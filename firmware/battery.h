/**
 * 电池管理模块头文件
 */

#ifndef BATTERY_H
#define BATTERY_H

#include "bracelet.h"
#include "sensors.h"
#include <stdint.h>
#include <stdbool.h>

// ADC通道
#define ADC_CHANNEL_BATTERY  0

// GPIO引脚
#define GPIO_CHARGING_STATUS  10

// 显示亮度
#define DISPLAY_BRIGHTNESS_LOW     30
#define DISPLAY_BRIGHTNESS_NORMAL  100

// 电池上下文
typedef struct {
    uint8_t percentage;           // 电量百分比
    BatteryLevel level;           // 电量等级
    bool is_charging;             // 是否充电中
    uint32_t estimated_time;      // 预计剩余使用时间（秒）
    bool low_warned;              // 低电量已警告
    bool critical_warned;         // 极低电量已警告
    uint16_t voltage;             // 当前电压
    uint32_t cycle_count;         // 充放电循环次数
} BatteryContext;

// 函数声明

// 初始化
int battery_init(void);
void battery_task(void *param);

// 信息更新
void update_battery_info(void);

// 电量计算
uint8_t calculate_percentage(uint16_t voltage);
BatteryLevel get_battery_level(void);

// 电量检查
void check_battery_level(void);

// 时间估算
uint32_t estimate_remaining_time(void);

// 硬件读取
uint16_t read_battery_voltage(void);
bool read_charging_status(void);

// 省电模式
void enter_battery_save_mode(void);
void exit_battery_save_mode(void);
void reduce_sensor_sampling_rate(void);
void restore_sensor_sampling_rate(void);
void increase_upload_interval(void);
void restore_upload_interval(void);

// 查询接口
uint8_t battery_get_percentage(void);
BatteryLevel battery_get_level(void);
bool battery_is_charging(void);
uint32_t battery_get_remaining_time(void);

// 电池维护
void battery_calibrate(void);
uint8_t battery_get_health(void);

#endif // BATTERY_H
