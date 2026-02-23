/**
 * 网络模块
 * 负责与服务器通信，支持WiFi、4G/NB-IoT
 */

#include "network.h"
#include "bracelet.h"
#include <string.h>

// 网络上下文
static NetworkContext g_network_context;

// 服务器配置
static ServerConfig g_server_config = {
    .host = "api.eldercare.com",
    .port = 8080,
    .use_ssl = true
};

/**
 * 网络模块初始化
 */
int network_init(void) {
    memset(&g_network_context, 0, sizeof(NetworkContext));

    // 初始化WiFi模块
#ifdef WIFI_ENABLED
    wifi_init();
#endif

    // 初始化4G模块
#ifdef LTE_ENABLED
    lte_init();
#endif

    // 初始化HTTP客户端
    http_client_init();

    LOG_INFO("Network module initialized");
    return 0;
}

/**
 * 网络任务
 */
void network_task(void *param) {
    while (1) {
        // 检查网络连接状态
        check_network_status();

        // 处理待发送的数据
        process_pending_data();

        task_delay(1000); // 1秒
    }
}

/**
 * 检查网络状态
 */
void check_network_status(void) {
    bool connected = false;

#ifdef WIFI_ENABLED
    if (wifi_is_connected()) {
        connected = true;
    }
#endif

#ifdef LTE_ENABLED
    if (!connected && lte_is_connected()) {
        connected = true;
    }
#endif

    // 更新连接状态
    if (connected != g_context.network_connected) {
        g_context.network_connected = connected;

        if (connected) {
            event_queue_push(EVENT_NETWORK_CONNECTED, NULL, 0);
        } else {
            event_queue_push(EVENT_NETWORK_DISCONNECTED, NULL, 0);
        }
    }
}

/**
 * POST JSON数据
 */
int network_post_json(const char *url, const char *json_data) {
    if (!g_context.network_connected) {
        LOG_ERROR("Network not connected");
        return -1;
    }

    // 构造完整URL
    char full_url[256];
    snprintf(full_url, sizeof(full_url), "https://%s:%d%s",
             g_server_config.host,
             g_server_config.port,
             url);

    // 发送HTTP POST请求
    HttpResponse response;
    int ret = http_post(full_url, "application/json", json_data, &response);

    if (ret == 0 && response.status_code == 200) {
        LOG_INFO("HTTP POST successful: %s", url);
        return 0;
    } else {
        LOG_ERROR("HTTP POST failed: %s, status=%d, error=%d",
                  url, response.status_code, ret);
        return ret;
    }
}

/**
 * POST JSON数据（同步等待响应）
 */
char *network_post_json_sync(const char *url, const char *json_data) {
    if (!g_context.network_connected) {
        LOG_ERROR("Network not connected");
        return NULL;
    }

    // 构造完整URL
    char full_url[256];
    snprintf(full_url, sizeof(full_url), "https://%s:%d%s",
             g_server_config.host,
             g_server_config.port,
             url);

    // 发送HTTP POST请求
    HttpResponse response;
    int ret = http_post(full_url, "application/json", json_data, &response);

    if (ret == 0 && response.status_code == 200) {
        // 返回响应内容
        char *result = (char *)malloc(response.body_length + 1);
        memcpy(result, response.body, response.body_length);
        result[response.body_length] = '\0';
        return result;
    } else {
        LOG_ERROR("HTTP POST failed: %s, status=%d", url, response.status_code);
        return NULL;
    }
}

/**
 * GET请求
 */
char *network_get(const char *url) {
    if (!g_context.network_connected) {
        LOG_ERROR("Network not connected");
        return NULL;
    }

    // 构造完整URL
    char full_url[256];
    snprintf(full_url, sizeof(full_url), "https://%s:%d%s",
             g_server_config.host,
             g_server_config.port,
             url);

    // 发送HTTP GET请求
    HttpResponse response;
    int ret = http_get(full_url, &response);

    if (ret == 0 && response.status_code == 200) {
        char *result = (char *)malloc(response.body_length + 1);
        memcpy(result, response.body, response.body_length);
        result[response.body_length] = '\0';
        return result;
    } else {
        LOG_ERROR("HTTP GET failed: %s", url);
        return NULL;
    }
}

/**
 * 处理待发送数据
 */
void process_pending_data(void) {
    // 检查Flash中是否有缓存的告警数据
    char *cached_alarm = flash_read_alarm_cache();
    if (cached_alarm != NULL) {
        // 重试发送
        int ret = network_post_json(API_ALARM_CACHE, cached_alarm);
        if (ret == 0) {
            // 发送成功，删除缓存
            flash_clear_alarm_cache();
            LOG_INFO("Cached alarm sent successfully");
        }
        free(cached_alarm);
    }

    // 检查Flash中是否有缓存的用药数据
    char *cached_medication = flash_read_medication_cache();
    if (cached_medication != NULL) {
        // 重试发送
        int ret = network_post_json(API_MEDICATION_CACHE, cached_medication);
        if (ret == 0) {
            flash_clear_medication_cache();
            LOG_INFO("Cached medication data sent successfully");
        }
        free(cached_medication);
    }
}

/**
 * 同步时间
 */
int time_sync(void) {
    // 调用NTP服务器同步时间
#ifdef WIFI_ENABLED
    int ret = ntp_sync_time();
    if (ret == 0) {
        LOG_INFO("Time synced successfully");
        return 0;
    }
#endif

    // 从服务器获取时间
    char *response = network_get("/api/device/time");
    if (response != NULL) {
        // 解析时间戳
        uint32_t server_time = parse_timestamp(response);
        set_system_time(server_time);
        free(response);
        return 0;
    }

    return -1;
}

/**
 * 上传积压数据
 */
void upload_pending_data(void) {
    // 上传缓存的健康数据
    // 上传缓存的告警数据
    // 上传缓存的用药确认数据
    process_pending_data();
}

/**
 * 解析时间戳
 */
uint32_t parse_timestamp(const char *json) {
    // 解析JSON获取时间戳
    // 简化实现
    return get_timestamp();
}

/**
 * 设置系统时间
 */
void set_system_time(uint32_t timestamp) {
    // 设置RTC时间
    rtc_set_time(timestamp);
}

/**
 * WiFi初始化
 */
int wifi_init(void) {
    // 初始化WiFi模块
    // 连接到预配置的WiFi网络
    return 0;
}

/**
 * LTE初始化
 */
int lte_init(void) {
    // 初始化4G/NB-IoT模块
    return 0;
}

/**
 * HTTP客户端初始化
 */
void http_client_init(void) {
    // 初始化HTTP客户端
}

/**
 * HTTP POST请求
 */
int http_post(const char *url, const char *content_type,
             const char *data, HttpResponse *response) {
    // 实现HTTP POST请求
    // 简化实现，返回成功
    response->status_code = 200;
    response->body = (uint8_t *)strdup("{\"code\":200,\"message\":\"success\"}");
    response->body_length = strlen((char *)response->body);
    return 0;
}

/**
 * HTTP GET请求
 */
int http_get(const char *url, HttpResponse *response) {
    // 实现HTTP GET请求
    response->status_code = 200;
    response->body = (uint8_t *)strdup("{}");
    response->body_length = strlen((char *)response->body);
    return 0;
}

/**
 * NTP时间同步
 */
int ntp_sync_time(void) {
    // 实现NTP时间同步
    return 0;
}

/**
 * RTC设置时间
 */
void rtc_set_time(uint32_t timestamp) {
    // 设置RTC时间
}

/**
 * WiFi连接状态
 */
bool wifi_is_connected(void) {
    // 检查WiFi连接状态
    return false;
}

/**
 * LTE连接状态
 */
bool lte_is_connected(void) {
    // 检查LTE连接状态
    return false;
}
