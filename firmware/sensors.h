/**
 * 传感器模块头文件
 */

#ifndef SENSORS_H
#define SENSORS_H

#include "bracelet.h"
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

// 传感器配置
typedef struct {
    uint8_t heartbeat_interval;      // 心率采集间隔(分钟)
    uint8_t blood_pressure_interval; // 血压采集间隔(分钟)
    uint8_t temperature_interval;    // 体温采集间隔(分钟)
    uint8_t accelerometer_interval;  // 加速度采集间隔(秒)
    uint8_t location_interval;       // 位置采集间隔(分钟)
} SensorConfig;

// 加速度数据
typedef struct {
    uint32_t timestamp;
    int16_t accel_x;                // X轴加速度
    int16_t accel_y;                // Y轴加速度
    int16_t accel_z;                // Z轴加速度
    float accel_magnitude;          // 加速度模值
    float gyro_x;                   // X轴角速度 (deg/s)
    float gyro_y;                   // Y轴角速度 (deg/s)
    float gyro_z;                   // Z轴角速度 (deg/s)
} AccelerometerData;

// 函数声明

// 传感器初始化
int sensors_init(void);
void sensor_config_set_defaults(SensorConfig *config);

// 传感器任务
void sensor_task(void *param);

// 数据读取
int read_heart_rate(SensorData *data);
int read_blood_pressure(SensorData *data);
int read_temperature(SensorData *data);
int read_accelerometer(AccelerometerData *data);
int read_location(LocationData *data);

// 跌倒检测
void detect_fall(AccelerometerData *data);
float calculate_post_fall_angle(AccelerometerData *data);
uint8_t calculate_fall_severity(float impact_force, float angle);
uint8_t calculate_fall_confidence(uint32_t duration, float angle);

// 传感器底层驱动
int max30102_init(void);
int max30102_read(uint32_t *heart_rate, uint8_t *blood_oxygen);
int mpu6050_init(void);
int mpu6050_read(int16_t *ax, int16_t *ay, int16_t *az,
                float *gx, float *gy, float *gz);
int ds18b20_init(void);
int ds18b20_read(float *temperature);
int gps_init(void);
int gps_read(LocationData *data);
int bp_sensor_init(void);
int bp_sensor_read(uint16_t *systolic, uint16_t *diastolic);

// 数据存储
void save_location_data(LocationData *data);
int upload_health_data(SensorData *data);

// JSON构造
char *build_location_json(LocationData *data);
char *build_health_data_json(SensorData *data);

#endif // SENSORS_H
