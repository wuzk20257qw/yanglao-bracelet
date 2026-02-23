/**
 * UI模块头文件
 */

#ifndef UI_H
#define UI_H

#include "bracelet.h"
#include "display.h"
#include <stdint.h>
#include <stdbool.h>

// 界面类型
typedef enum {
    SCREEN_MAIN,
    SCREEN_SOS_COUNTDOWN,
    SCREEN_SOS_ACTIVE,
    SCREEN_FALL_CONFIRM,
    SCREEN_MEDICATION,
    SCREEN_HEALTH_DETAIL,
    SCREEN_SLEEP,
    SCREEN_SETTINGS
} ScreenType;

// 图标类型
typedef enum {
    ICON_SOS,
    ICON_FALL,
    ICON_PILL,
    ICON_HEART,
    ICON_BATTERY,
    ICON_STEPS
} IconType;

// 触摸事件
typedef struct {
    uint16_t x;
    uint16_t y;
    bool pressed;
} TouchEvent;

// 按钮事件
typedef struct {
    uint8_t button;               // BUTTON_SOS, BUTTON_MODE
    bool pressed;
} ButtonEvent;

// 颜色
typedef enum {
    COLOR_BLACK,
    COLOR_WHITE,
    COLOR_RED,
    COLOR_GREEN,
    COLOR_BLUE,
    COLOR_ORANGE,
    COLOR_YELLOW
} Color;

// 字体大小
typedef enum {
    FONT_SIZE_SMALL,
    FONT_SIZE_MEDIUM,
    FONT_SIZE_LARGE
} FontSize;

// 睡眠数据
typedef struct {
    uint32_t start_time;
    uint32_t end_time;
    uint16_t duration;            // 分钟
    uint16_t deep_sleep;          // 分钟
    uint16_t light_sleep;         // 分钟
    uint8_t wake_count;           // 醒来次数
    char quality_str[16];         // 优/良/一般/差
} SleepData;

// UI上下文
typedef struct {
    ScreenType current_screen;
    bool needs_refresh;
} UIContext;

// 按钮定义
#define BUTTON_SOS   0
#define BUTTON_MODE  1

// 函数声明

// 初始化
int ui_init(void);
void ui_task(void *param);

// 界面显示
void ui_show_main_screen(void);
void ui_show_sos_countdown(uint32_t countdown);
void ui_update_sos_countdown(uint32_t countdown);
void ui_show_sos_active(void);
void ui_show_fall_confirm(uint32_t countdown);
void ui_update_fall_confirm_countdown(uint32_t countdown);
void ui_show_medication_reminder(MedicationReminder *reminder);
void ui_show_medication_confirmed(MedicationReminder *reminder);
void ui_show_battery_warning(BatteryLevel level);
void ui_show_alarm_sent(AlarmType type);
void ui_show_alarm_response(const char *response);
void ui_show_health_detail(void);
void ui_show_sleep_info(void);

// 事件处理
void handle_touch_event(TouchEvent *event);
void handle_button_event(ButtonEvent *event);
void switch_to_next_screen(void);

// 界面刷新
void refresh_current_screen(void);

// 工具函数
void get_current_time_str(char *buffer, size_t size);

#endif // UI_H
