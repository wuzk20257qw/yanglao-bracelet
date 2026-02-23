/**
 * 网络模块头文件
 */

#ifndef NETWORK_H
#define NETWORK_H

#include "bracelet.h"
#include <stdint.h>
#include <stdbool.h>

// API端点 - 后端服务对接
#define API_SOS                    "/api/device/sos"
#define API_FALL                   "/api/device/fall"
#define API_HEALTH_DATA            "/api/device/health-data"
#define API_HEALTH_DATA_BATCH      "/api/device/health-data/batch"
#define API_MEDICATION_CONFIRM     "/api/device/medication-confirm"
#define API_LOCATION               "/api/device/location"
#define API_HEARTBEAT              "/api/device/heartbeat"
#define API_CONFIG                 "/api/device/config/%lu"
#define API_VITAL_ABNORMAL         "/api/device/vital-abnormal"

// HTTP响应
typedef struct {
    uint16_t status_code;
    uint8_t *body;
    uint16_t body_length;
} HttpResponse;

// 服务器配置
typedef struct {
    char host[128];
    uint16_t port;
    bool use_ssl;
} ServerConfig;

// 网络上下文
typedef struct {
    bool wifi_connected;
    bool lte_connected;
    uint8_t signal_strength;
} NetworkContext;

// 函数声明

// 初始化
int network_init(void);

// 任务
void network_task(void *param);

// 网络请求
int network_post_json(const char *url, const char *json_data);
char *network_post_json_sync(const char *url, const char *json_data);
char *network_get(const char *url);

// 数据处理
void check_network_status(void);
void process_pending_data(void);

// 时间同步
int time_sync(void);
void upload_pending_data(void);

// 工具函数
uint32_t parse_timestamp(const char *json);
void set_system_time(uint32_t timestamp);

// 底层驱动
int wifi_init(void);
int lte_init(void);
void http_client_init(void);
int http_post(const char *url, const char *content_type,
             const char *data, HttpResponse *response);
int http_get(const char *url, HttpResponse *response);
int ntp_sync_time(void);
void rtc_set_time(uint32_t timestamp);
bool wifi_is_connected(void);
bool lte_is_connected(void);

#endif // NETWORK_H
