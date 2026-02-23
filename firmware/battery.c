/**
 * 电池管理模块
 * 负责电量检测、充电管理、低电量告警
 */

#include "battery.h"
#include "bracelet.h"
#include <math.h>

// 电池上下文
static BatteryContext g_battery_context;

/**
 * 电池模块初始化
 */
int battery_init(void) {
    memset(&g_battery_context, 0, sizeof(BatteryContext));

    // 读取电池信息
    update_battery_info();

    LOG_INFO("Battery module initialized, level: %d%%", g_battery_context.percentage);

    return 0;
}

/**
 * 电池任务
 */
void battery_task(void *param) {
    uint32_t last_update = 0;

    while (1) {
        uint32_t current_time = get_timestamp();

        // 每分钟更新一次电池信息
        if (current_time - last_update >= 60) {
            update_battery_info();
            check_battery_level();
            last_update = current_time;
        }

        task_delay(10000); // 10秒
    }
}

/**
 * 更新电池信息
 */
void update_battery_info(void) {
    // 读取电压
    uint16_t voltage = read_battery_voltage();

    // 计算电量百分比
    g_battery_context.percentage = calculate_percentage(voltage);

    // 读取充电状态
    g_battery_context.is_charging = read_charging_status();

    // 计算电量等级
    g_battery_context.level = get_battery_level();

    // 估算剩余使用时间
    g_battery_context.estimated_time = estimate_remaining_time();

    // 保存到Flash
    flash_save_battery_info(&g_battery_context);

    LOG_DEBUG("Battery updated: %d%%, charging: %d",
              g_battery_context.percentage,
              g_battery_context.is_charging);
}

/**
 * 计算电量百分比
 */
uint8_t calculate_percentage(uint16_t voltage) {
    // 锂电池电压范围: 3.0V - 4.2V
    // ADC读取范围需要根据实际硬件调整

    const uint16_t MIN_VOLTAGE = 3000;  // 3.0V
    const uint16_t MAX_VOLTAGE = 4200;  // 4.2V

    if (voltage <= MIN_VOLTAGE) {
        return 0;
    } else if (voltage >= MAX_VOLTAGE) {
        return 100;
    } else {
        // 线性映射
        return (uint8_t)((voltage - MIN_VOLTAGE) * 100 / (MAX_VOLTAGE - MIN_VOLTAGE));
    }
}

/**
 * 获取电池电量等级
 */
BatteryLevel get_battery_level(void) {
    uint8_t percentage = g_battery_context.percentage;

    if (percentage < 10) {
        return BATTERY_LEVEL_CRITICAL;
    } else if (percentage < 20) {
        return BATTERY_LEVEL_LOW;
    } else if (percentage < 80) {
        return BATTERY_LEVEL_NORMAL;
    } else {
        return BATTERY_LEVEL_HIGH;
    }
}

/**
 * 检查电池电量
 */
void check_battery_level(void) {
    BatteryLevel level = get_battery_level();

    // 低电量告警
    if (level == BATTERY_LEVEL_LOW && !g_battery_context.low_warned) {
        event_queue_push(EVENT_LOW_BATTERY, &level, sizeof(BatteryLevel));
        g_battery_context.low_warned = true;
    } else if (level > BATTERY_LEVEL_LOW) {
        g_battery_context.low_warned = false;
    }

    // 极低电量告警
    if (level == BATTERY_LEVEL_CRITICAL && !g_battery_context.critical_warned) {
        event_queue_push(EVENT_LOW_BATTERY, &level, sizeof(BatteryLevel));
        g_battery_context.critical_warned = true;
        // 进入低功耗模式
        enter_battery_save_mode();
    }
}

/**
 * 估算剩余使用时间
 */
uint32_t estimate_remaining_time(void) {
    // 根据当前使用情况估算
    // 简化实现：每消耗1%约需10分钟
    if (g_battery_context.is_charging) {
        return 0;  // 充电中
    }

    return g_battery_context.percentage * 10 * 60;  // 秒
}

/**
 * 读取电池电压
 */
uint16_t read_battery_voltage(void) {
    // 通过ADC读取电池电压
    // 实际实现需要根据硬件调整
    uint16_t adc_value = adc_read(ADC_CHANNEL_BATTERY);

    // 转换为电压值（假设分压比为2:1，ADC参考电压3.3V，12位ADC）
    float voltage = (float)adc_value * 3.3f / 4095.0f * 2.0f * 1000.0f;
    return (uint16_t)voltage;
}

/**
 * 读取充电状态
 */
bool read_charging_status(void) {
    // 读取充电检测引脚
    // 实际实现需要根据硬件调整
    return gpio_read(GPIO_CHARGING_STATUS) == 0;  // 假设低电平为充电中
}

/**
 * 进入省电模式
 */
void enter_battery_save_mode(void) {
    LOG_WARN("Entering battery save mode");

    // 降低屏幕亮度
    display_set_brightness(DISPLAY_BRIGHTNESS_LOW);

    // 降低传感器采样频率
    reduce_sensor_sampling_rate();

    // 减少数据上传频率
    increase_upload_interval();

    // 关闭非必要功能
    // disable_gps();
}

/**
 * 退出省电模式
 */
void exit_battery_save_mode(void) {
    LOG_INFO("Exiting battery save mode");

    // 恢复屏幕亮度
    display_set_brightness(DISPLAY_BRIGHTNESS_NORMAL);

    // 恢复传感器采样频率
    restore_sensor_sampling_rate();

    // 恢复数据上传频率
    restore_upload_interval();
}

/**
 * 降低传感器采样频率
 */
void reduce_sensor_sampling_rate(void) {
    // 将心率采样间隔从5分钟改为10分钟
    g_sensor_config.heartbeat_interval = 10;

    // 将血压采样间隔从30分钟改为60分钟
    g_sensor_config.blood_pressure_interval = 60;

    // 将体温采样间隔从10分钟改为20分钟
    g_sensor_config.temperature_interval = 20;
}

/**
 * 恢复传感器采样频率
 */
void restore_sensor_sampling_rate(void) {
    sensor_config_set_defaults(&g_sensor_config);
}

/**
 * 增加数据上传间隔
 */
void increase_upload_interval(void) {
    // 从5分钟改为15分钟
    // 实际实现需要修改全局变量
}

/**
 * 恢复数据上传间隔
 */
void restore_upload_interval(void) {
    // 恢复为5分钟
}

/**
 * 获取当前电量百分比
 */
uint8_t battery_get_percentage(void) {
    return g_battery_context.percentage;
}

/**
 * 获取当前电量等级
 */
BatteryLevel battery_get_level(void) {
    return g_battery_context.level;
}

/**
 * 是否在充电
 */
bool battery_is_charging(void) {
    return g_battery_context.is_charging;
}

/**
 * 获取剩余使用时间（分钟）
 */
uint32_t battery_get_remaining_time(void) {
    return g_battery_context.estimated_time / 60;
}

/**
 * 电池校准（可选）
 */
void battery_calibrate(void) {
    LOG_INFO("Battery calibration started");

    // 从100%放电到0%，记录电压-电量对应关系
    // 实际实现需要用户配合

    LOG_INFO("Battery calibration completed");
}

/**
 * 电池健康度检测（可选）
 */
uint8_t battery_get_health(void) {
    // 通过充放电循环次数和容量衰减计算健康度
    // 简化实现：返回100
    return 100;
}
