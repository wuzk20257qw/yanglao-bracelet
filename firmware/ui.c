/**
 * UI模块
 * 负责手环界面显示和用户交互
 */

#include "ui.h"
#include "bracelet.h"
#include "display.h"
#include "touch.h"
#include "button.h"

// UI上下文
static UIContext g_ui_context;

/**
 * UI模块初始化
 */
int ui_init(void) {
    memset(&g_ui_context, 0, sizeof(UIContext));

    // 初始化显示屏
    display_init();

    // 初始化触摸屏
    touch_init();

    // 初始化按钮
    button_init();

    // 设置当前界面
    g_ui_context.current_screen = SCREEN_MAIN;

    // 显示主界面
    ui_show_main_screen();

    LOG_INFO("UI module initialized");
    return 0;
}

/**
 * UI任务
 */
void ui_task(void *param) {
    TouchEvent touch_event;
    ButtonEvent button_event;

    while (1) {
        // 处理触摸事件
        if (touch_read(&touch_event) == 0) {
            handle_touch_event(&touch_event);
        }

        // 处理按钮事件
        if (button_read(&button_event) == 0) {
            handle_button_event(&button_event);
        }

        // 更新界面
        if (g_ui_context.needs_refresh) {
            refresh_current_screen();
            g_ui_context.needs_refresh = false;
        }

        task_delay(50); // 50ms
    }
}

/**
 * 显示主界面
 */
void ui_show_main_screen(void) {
    g_ui_context.current_screen = SCREEN_MAIN;

    display_clear();
    display_set_color(COLOR_WHITE);
    display_set_background(COLOR_BLACK);

    // 显示时间
    char time_str[32];
    get_current_time_str(time_str, sizeof(time_str));
    display_draw_text(0, 0, time_str, FONT_SIZE_MEDIUM);

    // 显示电量
    char battery_str[16];
    BatteryLevel level = battery_get_level();
    snprintf(battery_str, 16, "🔋%d%%", battery_get_percentage());
    display_draw_text_right(0, battery_str, FONT_SIZE_SMALL);

    // 显示健康数据
    SensorData latest_data;
    if (get_latest_health_data(&latest_data) == 0) {
        char vital_str[64];
        snprintf(vital_str, 64, "心率:%d 血氧:%d\n血压:%d/%d 体温:%.1f",
                 latest_data.heart_rate,
                 latest_data.blood_oxygen,
                 latest_data.systolic_bp,
                 latest_data.diastolic_bp,
                 latest_data.temperature);
        display_draw_text(1, 40, vital_str, FONT_SIZE_MEDIUM);
    }

    // 显示步数
    char steps_str[32];
    snprintf(steps_str, 32, "步数:%u", get_step_count());
    display_draw_text(1, 120, steps_str, FONT_SIZE_MEDIUM);

    display_update();
}

/**
 * 显示SOS倒计时
 */
void ui_show_sos_countdown(uint32_t countdown) {
    g_ui_context.current_screen = SCREEN_SOS_COUNTDOWN;

    display_clear();
    display_set_color(COLOR_RED);
    display_set_background(COLOR_BLACK);

    // 显示SOS图标
    display_draw_icon(64, 20, ICON_SOS, 64, 64);

    // 显示倒计时
    char countdown_str[32];
    snprintf(countdown_str, 32, "%d秒后发送", countdown);
    display_draw_text_centered(100, countdown_str, FONT_SIZE_LARGE);

    // 显示取消提示
    display_draw_text_centered(140, "再次按下取消", FONT_SIZE_SMALL);

    display_update();
}

/**
 * 更新SOS倒计时
 */
void ui_update_sos_countdown(uint32_t countdown) {
    if (g_ui_context.current_screen != SCREEN_SOS_COUNTDOWN) {
        return;
    }

    // 只更新倒计时数字
    char countdown_str[32];
    snprintf(countdown_str, 32, "%d秒后发送", countdown);
    display_draw_text_centered(100, countdown_str, FONT_SIZE_LARGE);
    display_update();
}

/**
 * 显示SOS已激活
 */
void ui_show_sos_active(void) {
    g_ui_context.current_screen = SCREEN_SOS_ACTIVE;

    display_clear();
    display_set_color(COLOR_RED);
    display_set_background(COLOR_BLACK);

    // 显示SOS图标
    display_draw_icon(64, 20, ICON_SOS, 64, 64);

    // 显示已激活
    display_draw_text_centered(100, "SOS已发送", FONT_SIZE_LARGE);
    display_draw_text_centered(130, "等待响应...", FONT_SIZE_MEDIUM);

    display_update();
}

/**
 * 显示跌倒确认界面
 */
void ui_show_fall_confirm(uint32_t countdown) {
    g_ui_context.current_screen = SCREEN_FALL_CONFIRM;

    display_clear();
    display_set_color(COLOR_ORANGE);
    display_set_background(COLOR_BLACK);

    // 显示跌倒图标
    display_draw_icon(64, 20, ICON_FALL, 64, 64);

    // 显示倒计时
    char countdown_str[32];
    snprintf(countdown_str, 32, "%d秒后告警", countdown);
    display_draw_text_centered(100, countdown_str, FONT_SIZE_LARGE);

    // 显示取消提示
    display_draw_text_centered(140, "触摸屏幕取消", FONT_SIZE_SMALL);

    display_update();
}

/**
 * 更新跌倒确认倒计时
 */
void ui_update_fall_confirm_countdown(uint32_t countdown) {
    if (g_ui_context.current_screen != SCREEN_FALL_CONFIRM) {
        return;
    }

    char countdown_str[32];
    snprintf(countdown_str, 32, "%d秒后告警", countdown);
    display_draw_text_centered(100, countdown_str, FONT_SIZE_LARGE);
    display_update();
}

/**
 * 显示用药提醒
 */
void ui_show_medication_reminder(MedicationReminder *reminder) {
    g_ui_context.current_screen = SCREEN_MEDICATION;

    display_clear();
    display_set_color(COLOR_GREEN);
    display_set_background(COLOR_BLACK);

    // 显示药丸图标
    display_draw_icon(64, 10, ICON_PILL, 64, 64);

    // 显示药品名称
    display_draw_text_centered(80, reminder->drug_name, FONT_SIZE_MEDIUM);

    // 显示剂量
    char dose_str[32];
    snprintf(dose_str, 32, "剂量: %s", reminder->dose);
    display_draw_text_centered(110, dose_str, FONT_SIZE_MEDIUM);

    // 显示确认提示
    display_draw_text_centered(140, "触摸确认已服用", FONT_SIZE_SMALL);

    display_update();
}

/**
 * 显示用药确认
 */
void ui_show_medication_confirmed(MedicationReminder *reminder) {
    display_clear();
    display_set_color(COLOR_GREEN);
    display_set_background(COLOR_BLACK);

    display_draw_text_centered(80, "已服用", FONT_SIZE_LARGE);
    display_draw_text_centered(110, reminder->drug_name, FONT_SIZE_MEDIUM);

    // 2秒后返回主界面
    task_delay(2000);
    ui_show_main_screen();
}

/**
 * 显示电量警告
 */
void ui_show_battery_warning(BatteryLevel level) {
    display_clear();
    display_set_color(COLOR_RED);
    display_set_background(COLOR_BLACK);

    display_draw_text_centered(60, "电量低", FONT_SIZE_LARGE);

    char battery_str[32];
    snprintf(battery_str, 32, "剩余: %d%%", battery_get_percentage());
    display_draw_text_centered(100, battery_str, FONT_SIZE_MEDIUM);

    display_draw_text_centered(130, "请及时充电", FONT_SIZE_SMALL);

    // 3秒后返回主界面
    task_delay(3000);
    ui_show_main_screen();
}

/**
 * 显示告警已发送
 */
void ui_show_alarm_sent(AlarmType type) {
    display_clear();
    display_set_color(COLOR_GREEN);
    display_set_background(COLOR_BLACK);

    display_draw_text_centered(80, "告警已发送", FONT_SIZE_LARGE);

    const char *type_str = alarm_type_to_string(type);
    display_draw_text_centered(110, type_str, FONT_SIZE_MEDIUM);

    // 2秒后返回主界面
    task_delay(2000);
    ui_show_main_screen();
}

/**
 * 显示告警响应
 */
void ui_show_alarm_response(const char *response) {
    display_clear();
    display_set_color(COLOR_GREEN);
    display_set_background(COLOR_BLACK);

    display_draw_text_centered(60, "已收到响应", FONT_SIZE_LARGE);
    display_draw_text_centered(100, response, FONT_SIZE_SMALL);

    // 3秒后返回主界面
    task_delay(3000);
    ui_show_main_screen();
}

/**
 * 处理触摸事件
 */
void handle_touch_event(TouchEvent *event) {
    switch (g_ui_context.current_screen) {
        case SCREEN_SOS_COUNTDOWN:
            // 再次触摸取消SOS
            sos_cancel();
            break;

        case SCREEN_FALL_CONFIRM:
            // 触摸取消跌倒告警
            fall_cancel();
            break;

        case SCREEN_MEDICATION:
            // 触摸确认用药
            if (g_context.current_medication != NULL) {
                medication_confirm_taken(g_context.current_medication->reminder_id);
            }
            break;

        default:
            break;
    }
}

/**
 * 处理按钮事件
 */
void handle_button_event(ButtonEvent *event) {
    if (event->button == BUTTON_SOS && event->pressed) {
        if (g_ui_context.current_screen == SCREEN_SOS_COUNTDOWN) {
            // 取消SOS
            sos_cancel();
        } else {
            // 启动SOS倒计时
            event_queue_push(EVENT_SOS_PRESSED, NULL, 0);
        }
    } else if (event->button == BUTTON_MODE && event->pressed) {
        // 切换界面
        switch_to_next_screen();
    }
}

/**
 * 切换到下一个界面
 */
void switch_to_next_screen(void) {
    switch (g_ui_context.current_screen) {
        case SCREEN_MAIN:
            g_ui_context.current_screen = SCREEN_HEALTH_DETAIL;
            ui_show_health_detail();
            break;
        case SCREEN_HEALTH_DETAIL:
            g_ui_context.current_screen = SCREEN_SLEEP;
            ui_show_sleep_info();
            break;
        case SCREEN_SLEEP:
            g_ui_context.current_screen = SCREEN_MAIN;
            ui_show_main_screen();
            break;
        default:
            g_ui_context.current_screen = SCREEN_MAIN;
            ui_show_main_screen();
            break;
    }
}

/**
 * 显示健康详情
 */
void ui_show_health_detail(void) {
    display_clear();
    display_set_color(COLOR_WHITE);
    display_set_background(COLOR_BLACK);

    SensorData latest_data;
    if (get_latest_health_data(&latest_data) == 0) {
        char vital_str[128];
        snprintf(vital_str, 128,
                 "心率: %d bpm\n"
                 "血氧: %d %%\n"
                 "血压: %d/%d\n"
                 "体温: %.1f°C",
                 latest_data.heart_rate,
                 latest_data.blood_oxygen,
                 latest_data.systolic_bp,
                 latest_data.diastolic_bp,
                 latest_data.temperature);
        display_draw_text(0, 20, vital_str, FONT_SIZE_MEDIUM);
    }

    display_update();
}

/**
 * 显示睡眠信息
 */
void ui_show_sleep_info(void) {
    display_clear();
    display_set_color(COLOR_WHITE);
    display_set_background(COLOR_BLACK);

    SleepData sleep_data;
    if (get_last_sleep_data(&sleep_data) == 0) {
        char sleep_str[128];
        snprintf(sleep_str, 128,
                 "睡眠时长: %d小时%d分\n"
                 "深睡: %d小时\n"
                 "浅睡: %d小时\n"
                 "评分: %s",
                 sleep_data.duration / 60,
                 sleep_data.duration % 60,
                 sleep_data.deep_sleep / 60,
                 sleep_data.light_sleep / 60,
                 sleep_data.quality_str);
        display_draw_text(0, 20, sleep_str, FONT_SIZE_MEDIUM);
    }

    display_update();
}

/**
 * 刷新当前界面
 */
void refresh_current_screen(void) {
    switch (g_ui_context.current_screen) {
        case SCREEN_MAIN:
            ui_show_main_screen();
            break;
        default:
            break;
    }
}

/**
 * 获取当前时间字符串
 */
void get_current_time_str(char *buffer, size_t size) {
    uint32_t current_time = get_timestamp();
    struct tm tm = localtime(&current_time);
    snprintf(buffer, size, "%02d:%02d",
             tm.tm_hour, tm.tm_min);
}
