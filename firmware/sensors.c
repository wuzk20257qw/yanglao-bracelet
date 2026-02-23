/**
 * 传感器模块
 * 负责采集心率、血氧、血压、体温、加速度等数据
 */

#include "sensors.h"
#include "bracelet.h"
#include "i2c.h"
#include "spi.h"
#include "adc.h"

// 传感器配置
static SensorConfig g_sensor_config;

// 传感器初始化
int sensors_init(void) {
    int ret = 0;

    // 初始化心率血氧传感器 (MAX30102)
    ret = max30102_init();
    if (ret != 0) {
        LOG_ERROR("MAX30102 init failed: %d", ret);
        return ret;
    }

    // 初始化加速度传感器 (MPU6050)
    ret = mpu6050_init();
    if (ret != 0) {
        LOG_ERROR("MPU6050 init failed: %d", ret);
        return ret;
    }

    // 初始化温度传感器 (DS18B20)
    ret = ds18b20_init();
    if (ret != 0) {
        LOG_ERROR("DS18B20 init failed: %d", ret);
        return ret;
    }

    // 初始化GPS模块（如果支持）
#ifdef GPS_ENABLED
    ret = gps_init();
    if (ret != 0) {
        LOG_WARN("GPS init failed: %d", ret);
    }
#endif

    // 初始化血压传感器（可选）
#ifdef BP_SENSOR_ENABLED
    ret = bp_sensor_init();
    if (ret != 0) {
        LOG_ERROR("BP sensor init failed: %d", ret);
    }
#endif

    // 配置传感器
    sensor_config_set_defaults(&g_sensor_config);

    LOG_INFO("Sensors initialized successfully");
    return 0;
}

/**
 * 配置传感器默认参数
 */
void sensor_config_set_defaults(SensorConfig *config) {
    config->heartbeat_interval = 5;      // 5分钟
    config->blood_pressure_interval = 30; // 30分钟
    config->temperature_interval = 10;   // 10分钟
    config->accelerometer_interval = 1;  // 1秒（用于跌倒检测）
    config->location_interval = 60;     // 60秒
}

/**
 * 传感器任务（定时执行）
 */
void sensor_task(void *param) {
    uint32_t last_heartbeat = 0;
    uint32_t last_bp = 0;
    uint32_t last_temp = 0;
    uint32_t last_accel = 0;
    uint32_t last_location = 0;
    uint32_t current_time;

    while (1) {
        current_time = get_timestamp();

        // 心率血氧采集
        if (current_time - last_heartbeat >= g_sensor_config.heartbeat_interval * 60) {
            SensorData data;
            if (read_heart_rate(&data) == 0) {
                event_queue_push(EVENT_SENSOR_DATA_READY, &data, sizeof(SensorData));
            }
            last_heartbeat = current_time;
        }

        // 血压采集
        if (current_time - last_bp >= g_sensor_config.blood_pressure_interval * 60) {
            SensorData data;
            if (read_blood_pressure(&data) == 0) {
                event_queue_push(EVENT_SENSOR_DATA_READY, &data, sizeof(SensorData));
            }
            last_bp = current_time;
        }

        // 体温采集
        if (current_time - last_temp >= g_sensor_config.temperature_interval * 60) {
            SensorData data;
            if (read_temperature(&data) == 0) {
                event_queue_push(EVENT_SENSOR_DATA_READY, &data, sizeof(SensorData));
            }
            last_temp = current_time;
        }

        // 加速度采集（用于跌倒检测）
        if (current_time - last_accel >= g_sensor_config.accelerometer_interval) {
            AccelerometerData accel_data;
            if (read_accelerometer(&accel_data) == 0) {
                detect_fall(&accel_data);
            }
            last_accel = current_time;
        }

        // 位置采集
#ifdef GPS_ENABLED
        if (current_time - last_location >= g_sensor_config.location_interval * 60) {
            LocationData loc_data;
            if (read_location(&loc_data) == 0) {
                // 保存位置数据
                save_location_data(&loc_data);
            }
            last_location = current_time;
        }
#endif

        task_delay(1000); // 1秒
    }
}

/**
 * 读取心率
 */
int read_heart_rate(SensorData *data) {
    uint32_t heart_rate;
    uint8_t blood_oxygen;

    int ret = max30102_read(&heart_rate, &blood_oxygen);

    if (ret == 0) {
        data->timestamp = get_timestamp();
        data->heart_rate = (uint16_t)heart_rate;
        data->blood_oxygen = blood_oxygen;
        LOG_INFO("Heart rate: %d bpm, Blood oxygen: %d%%", heart_rate, blood_oxygen);
    }

    return ret;
}

/**
 * 读取血压
 */
int read_blood_pressure(SensorData *data) {
#ifdef BP_SENSOR_ENABLED
    uint16_t systolic, diastolic;

    int ret = bp_sensor_read(&systolic, &diastolic);

    if (ret == 0) {
        data->timestamp = get_timestamp();
        data->systolic_bp = systolic;
        data->diastolic_bp = diastolic;
        LOG_INFO("Blood pressure: %d/%d mmHg", systolic, diastolic);
    }

    return ret;
#else
    // 模拟数据（用于测试）
    data->timestamp = get_timestamp();
    data->systolic_bp = 120 + (rand() % 20 - 10);
    data->diastolic_bp = 80 + (rand() % 10 - 5);
    LOG_INFO("Blood pressure (simulated): %d/%d mmHg",
             data->systolic_bp, data->diastolic_bp);
    return 0;
#endif
}

/**
 * 读取体温
 */
int read_temperature(SensorData *data) {
    float temperature;

    int ret = ds18b20_read(&temperature);

    if (ret == 0) {
        data->timestamp = get_timestamp();
        data->temperature = temperature;
        LOG_INFO("Temperature: %.1f°C", temperature);
    }

    return ret;
}

/**
 * 读取加速度数据
 */
int read_accelerometer(AccelerometerData *data) {
    int16_t ax, ay, az;
    float gx, gy, gz;

    int ret = mpu6050_read(&ax, &ay, &az, &gx, &gy, &gz);

    if (ret == 0) {
        data->timestamp = get_timestamp();
        data->accel_x = ax;
        data->accel_y = ay;
        data->accel_z = az;
        data->gyro_x = gx;
        data->gyro_y = gy;
        data->gyro_z = gz;

        // 计算加速度模值
        float accel_magnitude = sqrt((float)ax*ax + (float)ay*ay + (float)az*az);
        data->accel_magnitude = accel_magnitude;
    }

    return ret;
}

/**
 * 跌倒检测算法
 */
void detect_fall(AccelerometerData *data) {
    static uint32_t fall_start_time = 0;
    static bool fall_detected = false;

    // 跌倒检测阈值
    const float FREE_FALL_THRESHOLD = 200.0f;   // 自由落体阈值
    const float IMPACT_THRESHOLD = 3500.0f;     // 冲击阈值
    const float POST_FALL_ANGLE = 45.0f;      // 跌倒后角度阈值

    float accel_mag = data->accel_magnitude;

    // 检测自由落体
    if (accel_mag < FREE_FALL_THRESHOLD && !fall_detected) {
        fall_start_time = data->timestamp;
        fall_detected = true;
        LOG_WARN("Free fall detected");
    }

    // 检测冲击
    if (fall_detected && accel_mag > IMPACT_THRESHOLD) {
        uint32_t fall_duration = data->timestamp - fall_start_time;

        // 计算倾角
        float angle = calculate_post_fall_angle(data);

        // 判断是否为跌倒
        if (fall_duration < 1000 && angle > POST_FALL_ANGLE) {
            // 创建跌倒事件
            FallData fall_data;
            fall_data.timestamp = data->timestamp;
            fall_data.impact_force = accel_mag;
            fall_data.fall_angle = angle;
            fall_data.severity = calculate_fall_severity(accel_mag, angle);
            fall_data.confidence = calculate_fall_confidence(fall_duration, angle);

            LOG_WARN("Fall detected! Severity: %d, Confidence: %d%%",
                     fall_data.severity, fall_data.confidence);

            // 发送跌倒事件
            event_queue_push(EVENT_FALL_DETECTED, &fall_data, sizeof(FallData));
        }

        fall_detected = false;
    }

    // 超时重置
    if (fall_detected && (data->timestamp - fall_start_time > 2000)) {
        fall_detected = false;
    }
}

/**
 * 计算跌倒后角度
 */
float calculate_post_fall_angle(AccelerometerData *data) {
    // 计算相对于垂直方向的角度
    float angle = atan2(sqrt(data->accel_x * data->accel_x + data->accel_y * data->accel_y),
                        data->accel_z) * 180.0f / 3.14159f;
    return angle;
}

/**
 * 计算跌倒严重程度 (0-10)
 */
uint8_t calculate_fall_severity(float impact_force, float angle) {
    uint8_t severity = 0;

    // 基于冲击力评分
    if (impact_force > 4000) severity += 5;
    else if (impact_force > 3500) severity += 4;
    else if (impact_force > 3000) severity += 3;

    // 基于角度评分
    if (angle > 70) severity += 2;
    else if (angle > 60) severity += 1;

    return severity > 10 ? 10 : severity;
}

/**
 * 计算跌倒置信度 (0-100)
 */
uint8_t calculate_fall_confidence(uint32_t duration, float angle) {
    uint8_t confidence = 0;

    // 基于持续时间评分 (0-50分)
    if (duration < 300) confidence += 50;
    else if (duration < 600) confidence += 40;
    else if (duration < 1000) confidence += 30;

    // 基于角度评分 (0-50分)
    if (angle > 60) confidence += 50;
    else if (angle > 45) confidence += 40;
    else if (angle > 30) confidence += 30;

    return confidence > 100 ? 100 : confidence;
}

/**
 * 读取位置数据
 */
int read_location(LocationData *data) {
#ifdef GPS_ENABLED
    return gps_read(data);
#else
    // 返回不支持
    return -1;
#endif
}

/**
 * MAX30102初始化
 */
int max30102_init(void) {
    // 配置MAX30102心率血氧传感器
    // 设置采样率、LED电流等参数
    return 0;
}

/**
 * MAX30102读取
 */
int max30102_read(uint32_t *heart_rate, uint8_t *blood_oxygen) {
    // 读取心率血氧数据
    // 实际实现需要通过I2C读取传感器寄存器

    // 模拟数据
    *heart_rate = 70 + (rand() % 20 - 10);
    *blood_oxygen = 95 + (rand() % 5);

    return 0;
}

/**
 * MPU6050初始化
 */
int mpu6050_init(void) {
    // 配置MPU6050加速度计和陀螺仪
    // 设置采样率、量程等参数
    return 0;
}

/**
 * MPU6050读取
 */
int mpu6050_read(int16_t *ax, int16_t *ay, int16_t *az,
                float *gx, float *gy, float *gz) {
    // 读取加速度和角速度数据
    // 模拟数据（正常状态下，Z轴约为1000mg）
    *ax = (int16_t)(rand() % 200 - 100);
    *ay = (int16_t)(rand() % 200 - 100);
    *az = 1000 + (int16_t)(rand() % 100 - 50);

    *gx = (float)(rand() % 10 - 5);
    *gy = (float)(rand() % 10 - 5);
    *gz = (float)(rand() % 10 - 5);

    return 0;
}

/**
 * DS18B20初始化
 */
int ds18b20_init(void) {
    // 初始化DS18B20温度传感器
    return 0;
}

/**
 * DS18B20读取
 */
int ds18b20_read(float *temperature) {
    // 读取温度数据
    // 模拟数据
    *temperature = 36.0f + (float)(rand() % 50) / 10.0f;
    return 0;
}

/**
 * GPS初始化
 */
int gps_init(void) {
    // 初始化GPS模块
    return 0;
}

/**
 * GPS读取
 */
int gps_read(LocationData *data) {
    // 读取GPS位置数据
    return 0;
}

/**
 * 血压传感器初始化
 */
int bp_sensor_init(void) {
    // 初始化血压传感器
    return 0;
}

/**
 * 血压传感器读取
 */
int bp_sensor_read(uint16_t *systolic, uint16_t *diastolic) {
    // 读取血压数据
    return 0;
}

/**
 * 保存位置数据
 */
void save_location_data(LocationData *data) {
    // 构造位置JSON数据
    char *json_data = build_location_json(data);

    // 发送到服务器
    int result = network_post_json(API_LOCATION, json_data);

    if (result == 0) {
        LOG_INFO("Location data sent successfully");
    } else {
        LOG_ERROR("Failed to send location data: %d", result);
        // 失败则缓存
        flash_save_location_cache(json_data);
    }

    free(json_data);
}

/**
 * 构造位置JSON数据
 */
char *build_location_json(LocationData *data) {
    char *json = (char *)malloc(256);
    snprintf(json, 256,
             "{"
             "\"elderId\":%lu,"
             "\"deviceId\":\"%s\","
             "\"latitude\":%.6f,"
             "\"longitude\":%.6f,"
             "\"altitude\":%.2f,"
             "\"locationType\":\"GPS\""
             "}",
             g_context.elder_id,
             g_context.device_id,
             data->latitude,
             data->longitude,
             data->altitude != 0 ? data->altitude : 0.0f);
    return json;
}

/**
 * 上传健康数据到服务器
 */
int upload_health_data(SensorData *data) {
    // 构造健康数据JSON
    char *json_data = build_health_data_json(data);

    // 发送到服务器
    int result = network_post_json(API_HEALTH_DATA, json_data);

    if (result == 0) {
        LOG_INFO("Health data sent successfully");
    } else {
        LOG_ERROR("Failed to send health data: %d", result);
        // 失败则缓存
        flash_save_health_cache(json_data);
    }

    free(json_data);
    return result;
}

/**
 * 构造健康数据JSON
 */
char *build_health_data_json(SensorData *data) {
    char *json = (char *)malloc(512);
    int pos = 0;

    pos += snprintf(json + pos, 512 - pos,
                   "{"
                   "\"elderId\":%lu,"
                   "\"deviceId\":\"%s\","
                   "\"dataSource\":\"DEVICE\"",
                   g_context.elder_id,
                   g_context.device_id);

    if (data->systolic_bp > 0) {
        pos += snprintf(json + pos, 512 - pos,
                       ",\"systolicBP\":%d",
                       data->systolic_bp);
    }

    if (data->diastolic_bp > 0) {
        pos += snprintf(json + pos, 512 - pos,
                       ",\"diastolicBP\":%d",
                       data->diastolic_bp);
    }

    if (data->heart_rate > 0) {
        pos += snprintf(json + pos, 512 - pos,
                       ",\"heartRate\":%d",
                       data->heart_rate);
    }

    if (data->blood_oxygen > 0) {
        pos += snprintf(json + pos, 512 - pos,
                       ",\"bloodOxygen\":%d",
                       data->blood_oxygen);
    }

    if (data->temperature > 0) {
        pos += snprintf(json + pos, 512 - pos,
                       ",\"temperature\":%.1f",
                       data->temperature);
    }

    pos += snprintf(json + pos, 512 - pos, "}");

    return json;
}
