/*
* Copyright 2023 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/


/*********************
 *      INCLUDES
 *********************/
#include <stdio.h>
#include "lvgl.h"
#include "custom.h"
#include "confirm_dialog.h"
#include "usb_disk.h"

static screen_load *screen_load_method=NULL;
static screen_load lv_screen_param;
Page_Head  page_head;
// ================= 关键：模拟器兼容 =================
#if defined(_WIN32) || defined(__SIMULATOR__)
// 电脑模拟器运行时，给一个空实现，不报错
void connect_wifi(void){ }
void click_right_btn(void){ }
void click_left_btn(void){ }
void image_carousel(void){ }
void music_prev(void){ }
void music_next(void){ }
void music_play(void){ }
void music_random(void){ }
void music_sequence(void){ }
void main_sreen_unloaded(void){ }
void start_connect_wifi(){}
void music_list_open(void){}
#endif

void screen_load_test(SCREEN_LOAD_STAUS loadStatus){


}

/* 自动关闭定时器回调 */
 void toast_timer_cb(lv_timer_t *timer)
{
    lv_obj_t *toast = (lv_obj_t *)lv_timer_get_user_data(timer);
    lv_obj_del(toast);
    lv_timer_delete(timer);  /* 一次性定时器，用完自删 */
}

/**
 * @brief 显示一个 2 秒后自动消失的弹出提示
 * @param parent   父对象（通常为当前屏幕）
 * @param msg      提示文本
 */
void show_toast(lv_obj_t *parent, const char *msg)
{
    /* ---- 创建 Toast 容器 ---- */
    lv_obj_t *toast = lv_obj_create(parent);
    lv_obj_remove_style_all(toast);              /* 清除默认样式 */
    lv_obj_set_style_bg_color(toast, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(toast, LV_OPA_70, 0);
    lv_obj_set_style_radius(toast, 10,0);
    lv_obj_set_style_pad_left(toast, 5,0);
    lv_obj_set_style_pad_right(toast, 5,0);
    lv_obj_set_style_pad_top(toast, 5,0);
    lv_obj_set_style_pad_bottom(toast, 5,0);
    lv_obj_clear_flag(toast, LV_OBJ_FLAG_SCROLLABLE);

    /* 居中显示 */
    lv_obj_align(toast, LV_ALIGN_CENTER, 0, 0);

    /* ---- 添加文本标签 ---- */
    lv_obj_t *label = lv_label_create(toast);
    lv_obj_set_style_text_font(label, &font_puhui_16_4,  LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_label_set_text(label, msg);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_center(label);

    /* 根据文本自适应大小 */
    lv_obj_update_layout(toast);

    /* ---- 创建 2 秒一次性定时器 ---- */
    lv_timer_t *timer = lv_timer_create(toast_timer_cb, 1000, toast);
    lv_timer_set_repeat_count(timer, 1);         /* 仅触发一次 */
}

// 控制面板下滑/收起动画：展开 0,0，收起 y=-155（完全移出屏幕顶）
#define CONTROL_PANEL_Y_OPEN   0
#define CONTROL_PANEL_Y_CLOSE  (-155)   // 面板高 155
static bool s_control_panel_expanded = false;

// 收起动画完成回调：动画结束后隐藏面板、恢复顶部条
static void control_panel_anim_completed_cb(lv_anim_t *a) {
    (void)a;
    if (!s_control_panel_expanded) {
        lv_obj_add_flag(page_head.control_panel, LV_OBJ_FLAG_HIDDEN);
        if (page_head.pageHeadCont != NULL)
            lv_obj_clear_flag(page_head.pageHeadCont, LV_OBJ_FLAG_HIDDEN);
    }
}

// 通用 y 动画：从 cur 滑到 target，dur 毫秒，path 缓动
static void control_panel_animate_to(int32_t cur, int32_t target, uint32_t dur,
                                     lv_anim_path_cb_t path) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, page_head.control_panel);
    lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_y);
    lv_anim_set_values(&a, cur, target);
    lv_anim_set_time(&a, dur);
    lv_anim_set_path_cb(&a, path);
    lv_anim_set_completed_cb(&a, control_panel_anim_completed_cb);
    lv_anim_start(&a);
}

// 递归给对象子树开启事件冒泡，使点击能冒泡到 lv_layer_top() 触发面板切换。
// 交互控件（slider/switch/button）不开启：它们本身不冒泡，点它们调设置/开关时不会误收起面板。
static void enable_bubble_recursive(lv_obj_t *obj) {
    if (obj == NULL) return;
    if (!lv_obj_has_class(obj, &lv_slider_class) &&
        !lv_obj_has_class(obj, &lv_switch_class) &&
        !lv_obj_has_class(obj, &lv_button_class)) {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_EVENT_BUBBLE);
    }
    uint32_t n = lv_obj_get_child_count(obj);
    for (uint32_t i = 0; i < n; i++) {
        enable_bubble_recursive(lv_obj_get_child(obj, (int32_t)i));
    }
}

void page_head_click_handler(lv_event_t *e){
    if (page_head.control_panel == NULL) return;

    // 连点保护：清掉本对象正在进行的 y 动画，以当前实际位置为起点
    lv_anim_delete(page_head.control_panel, (lv_anim_exec_xcb_t)lv_obj_set_y);

    s_control_panel_expanded = !s_control_panel_expanded;
    if (s_control_panel_expanded) {
        // 第一次点击：隐藏顶部条，面板从屏幕上方滑出到 0,0
        if (page_head.pageHeadCont != NULL)
            lv_obj_add_flag(page_head.pageHeadCont, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(page_head.control_panel, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_y(page_head.control_panel, CONTROL_PANEL_Y_CLOSE);
        control_panel_animate_to(CONTROL_PANEL_Y_CLOSE, CONTROL_PANEL_Y_OPEN, 300,
                                 lv_anim_path_ease_out);
    } else {
        // 第二次点击：面板滑回屏幕上方，动画完成后恢复顶部条
        control_panel_animate_to(CONTROL_PANEL_Y_OPEN, CONTROL_PANEL_Y_CLOSE, 250,
                                 lv_anim_path_ease_in);
    }
}

void time_change_handler(lv_event_t *e){
    lv_obj_t *slider = lv_event_get_target_obj(e);
    int8_t value = (int8_t)lv_slider_get_value(slider);
    lv_label_set_text_fmt(page_head.expire_time_label,"%d",value);
    time_value_change(value);
}

void sun_change_handler(lv_event_t *e){
    lv_obj_t *slider = lv_event_get_target_obj(e);
    int8_t value = (int8_t)lv_slider_get_value(slider);
    lv_label_set_text_fmt(page_head.sun_label,"%d",value);
    sun_value_change(value);
}

void volume_change_handler(lv_event_t *e){
    lv_obj_t *slider = lv_event_get_target_obj(e);
    int8_t value = (int8_t)lv_slider_get_value(slider);
    lv_label_set_text_fmt(page_head.volume_label,"%d",value);
    volume_value_change(value);
}

void wifi_switch_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * sw = lv_event_get_target_obj(e);
    start_connect_wifi();
}

/* ==================== U盘模式 ==================== */
static lv_obj_t  *s_udisk_overlay = NULL;   /* 全屏遮罩，挡住所有页面入口 */
static lv_timer_t *s_udisk_timer  = NULL;   /* 轮询电脑端"安全弹出" */

static void udisk_overlay_destroy(void)
{
    if (s_udisk_timer) { lv_timer_delete(s_udisk_timer); s_udisk_timer = NULL; }
    if (s_udisk_overlay) { lv_obj_delete(s_udisk_overlay); s_udisk_overlay = NULL; }
}

static void udisk_exit_btn_cb(lv_event_t *e)
{
    (void)e;
    usb_disk_exit();
    udisk_overlay_destroy();
}

/* 每 300ms 查一次：电脑端弹出后自动退出 */
static void udisk_poll_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    if (usb_disk_take_eject_request()) {
        usb_disk_exit();
        udisk_overlay_destroy();
    }
}

static void udisk_overlay_create(void)
{
    if (s_udisk_overlay) return;
    s_udisk_overlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_udisk_overlay);
    lv_obj_set_size(s_udisk_overlay, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(s_udisk_overlay, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_udisk_overlay, LV_OPA_80, 0);
    lv_obj_clear_flag(s_udisk_overlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_udisk_overlay, LV_OBJ_FLAG_CLICKABLE);   /* 吃掉所有触摸，挡住下层 */

    lv_obj_t *title = lv_label_create(s_udisk_overlay);
    lv_label_set_text(title, "U盘模式已开启");
    lv_obj_set_style_text_font(title, &font_puhui_16_4, 0);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 70);

    lv_obj_t *hint = lv_label_create(s_udisk_overlay);
    lv_label_set_text(hint, "电脑可像U盘一样\n读写SD卡中的文件\n\n安全弹出后自动退出");
    lv_obj_set_style_text_font(hint, &font_puhui_16_4, 0);
    lv_obj_set_style_text_color(hint, lv_color_hex(0xB0B0B0), 0);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hint, 200);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, -10);

    lv_obj_t *btn = lv_btn_create(s_udisk_overlay);
    lv_obj_set_size(btn, 120, 40);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -40);
    lv_obj_add_event_cb(btn, udisk_exit_btn_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "退出U盘模式");
    lv_obj_set_style_text_font(btn_label, &font_puhui_16_4, 0);
    lv_obj_set_style_text_color(btn_label, lv_color_white(), 0);
    lv_obj_center(btn_label);

    s_udisk_timer = lv_timer_create(udisk_poll_timer_cb, 300, NULL);
}

static void udisk_confirm_cb(bool is_confirm, void *user_data)
{
    (void)user_data;
    if (!is_confirm) return;
    if (!usb_disk_enter()) {
        show_toast(lv_layer_top(), "启动失败：音乐播放中、SD未挂载或曾用摄像头(重启可恢复)");
        return;
    }
    udisk_overlay_create();
}

void udisk_entry_click_handler(lv_event_t *e)
{
    (void)e;
    if (usb_disk_active()) return;
    /* 只有主页允许进入：主页下无任何页面任务在访问 SD 卡 */
    if (lv_screen_active() != guider_ui.screen_home) {
        show_toast(lv_layer_top(), "请先回到主页");
        return;
    }
    confirm_dialog_create(lv_layer_top(), "进入U盘模式？", "进入", "取消", udisk_confirm_cb, NULL);
}

void page_head_value_load(int8_t volume,int8_t brightness_,int8_t expire_time){
     lv_slider_set_value(page_head.sun_silder, brightness_, LV_ANIM_OFF);
     lv_slider_set_value(page_head.time_silder, expire_time, LV_ANIM_OFF);
     lv_slider_set_value(page_head.volume_silder, volume, LV_ANIM_OFF);
}



void create_head(){
       
    page_head.pageHeadCont = lv_obj_create(lv_layer_top());//Write codes screen_home_label_battery
    lv_obj_set_pos(page_head.pageHeadCont, 0, 0);
    lv_obj_set_size(page_head.pageHeadCont, 240, 30);
    lv_obj_set_scrollbar_mode(page_head.pageHeadCont, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_home_cont_head, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(page_head.pageHeadCont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.pageHeadCont, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(page_head.pageHeadCont, 40, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.pageHeadCont, lv_color_hex(0x9a8b8b), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.pageHeadCont, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(page_head.pageHeadCont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(page_head.pageHeadCont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(page_head.pageHeadCont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(page_head.pageHeadCont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(page_head.pageHeadCont, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_home_label_battery
    page_head.battery_label = lv_label_create(page_head.pageHeadCont);
    lv_obj_set_pos(page_head.battery_label, 200, 10);
    lv_obj_set_size(page_head.battery_label, 40, 20);
    lv_label_set_text(page_head.battery_label, "" LV_SYMBOL_BATTERY_FULL " ");
    lv_label_set_long_mode(page_head.battery_label, LV_LABEL_LONG_WRAP);

    //Write style for screen_home_page_head.battery_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(page_head.battery_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(page_head.battery_label, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(page_head.battery_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(page_head.battery_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(page_head.battery_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_home_page_head.wifi_img
    page_head.wifi_img = lv_image_create(page_head.pageHeadCont);
    lv_obj_set_pos(page_head.wifi_img, 10, 8);
    lv_obj_set_size(page_head.wifi_img, 20, 20);
    lv_obj_add_flag(page_head.wifi_img, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_src(page_head.wifi_img, &no_wifi);
    lv_image_set_pivot(page_head.wifi_img, 50,50);
    lv_image_set_rotation(page_head.wifi_img, 0);

    //Write style for screen_home_page_head.wifi_img, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(page_head.wifi_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(page_head.wifi_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_home_ page_head.time_label
    page_head.time_label = lv_label_create(page_head.pageHeadCont);
    lv_obj_set_pos( page_head.time_label, 30, 6);
    lv_obj_set_size( page_head.time_label, 170, 20);
    lv_label_set_text( page_head.time_label, "11:25");

    //Write style for screen_home_ page_head.time_label, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_radius( page_head.time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color( page_head.time_label, lv_color_hex(0x12548b), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(page_head.time_label, &font_puhui_16_4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa( page_head.time_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space( page_head.time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align( page_head.time_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa( page_head.time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top( page_head.time_label, 3, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right( page_head.time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom( page_head.time_label, 3, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left( page_head.time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width( page_head.time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);     

  //Write codes screen_game_cont_control
    page_head.control_panel = lv_obj_create(lv_layer_top());
    lv_obj_set_pos(page_head.control_panel, 0, -155);  // 收起态：移出屏幕顶，点击后滑到 0,0
    lv_obj_set_size(page_head.control_panel, 240, 155);
    lv_obj_set_scrollbar_mode(page_head.control_panel, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_game_cont_control, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(page_head.control_panel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.control_panel, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(page_head.control_panel, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.control_panel, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.control_panel, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(page_head.control_panel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(page_head.control_panel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(page_head.control_panel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(page_head.control_panel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(page_head.control_panel, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_add_flag(page_head.control_panel,LV_OBJ_FLAG_HIDDEN);

    //Write codes screen_game_cont_time
    lv_obj_t *cont_time = lv_obj_create(page_head.control_panel);
    lv_obj_set_pos(cont_time, 5, 42);
    lv_obj_set_size(cont_time, 230, 35);
    lv_obj_set_scrollbar_mode(cont_time, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_game_cont_time, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(cont_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(cont_time, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(cont_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(cont_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(cont_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(cont_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(cont_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(cont_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_img_time
    lv_obj_t *cont_time_img = lv_image_create(cont_time);
    lv_obj_set_pos(cont_time_img, 10, 3);
    lv_obj_set_size(cont_time_img, 30, 30);
    lv_obj_add_flag(cont_time_img, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_src(cont_time_img, &_time_RGB565A8_30x30);
    lv_image_set_pivot(cont_time_img, 50,50);
    lv_image_set_rotation(cont_time_img, 0);

    //Write style for screen_game_img_time, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(cont_time_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(cont_time_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_slider_time
    page_head.time_silder = lv_slider_create(cont_time);
    lv_obj_set_pos(page_head.time_silder, 54, 12);
    lv_obj_set_size(page_head.time_silder, 140, 8);
    lv_slider_set_range(page_head.time_silder, 0, 60);
    lv_slider_set_mode(page_head.time_silder, LV_SLIDER_MODE_NORMAL);
    lv_slider_set_value(page_head.time_silder, 10, LV_ANIM_OFF);

    //Write style for screen_game_slider_time, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.time_silder, 60, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.time_silder, lv_color_hex(0x34ffa4), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.time_silder, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.time_silder, 50, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(page_head.time_silder, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(page_head.time_silder, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_game_slider_time, Part: LV_PART_INDICATOR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.time_silder, 255, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.time_silder, lv_color_hex(0x34ff98), LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.time_silder, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.time_silder, 50, LV_PART_INDICATOR|LV_STATE_DEFAULT);

    //Write style for screen_game_slider_time, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.time_silder, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.time_silder, lv_color_hex(0x00ed5c), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.time_silder, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.time_silder, 50, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes screen_game_label_time
    page_head.expire_time_label = lv_label_create(cont_time);
    lv_obj_set_pos(page_head.expire_time_label, 198, 8);
    lv_obj_set_size(page_head.expire_time_label, 30, 30);
    lv_label_set_text(page_head.expire_time_label, "10");
    lv_label_set_long_mode(page_head.expire_time_label, LV_LABEL_LONG_WRAP);

    //Write style for screen_game_label_time, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(page_head.expire_time_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(page_head.expire_time_label, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(page_head.expire_time_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(page_head.expire_time_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(page_head.expire_time_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_cont_volume
    lv_obj_t *cont_volume = lv_obj_create(page_head.control_panel);
    lv_obj_set_pos(cont_volume, 5, 82);
    lv_obj_set_size(cont_volume, 230, 35);
    lv_obj_set_scrollbar_mode(cont_volume, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_game_cont_volume, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(cont_volume, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(cont_volume, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(cont_volume, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(cont_volume, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(cont_volume, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(cont_volume, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(cont_volume, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(cont_volume, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_img_volume
    lv_obj_t *cont_volume_img  = lv_image_create(cont_volume);
    lv_obj_set_pos(cont_volume_img, 10, 3);
    lv_obj_set_size(cont_volume_img, 30, 30);
    lv_obj_add_flag(cont_volume_img, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_src(cont_volume_img, &_volume_RGB565A8_30x30);
    lv_image_set_pivot(cont_volume_img, 50,50);
    lv_image_set_rotation(cont_volume_img, 0);

    //Write style for screen_game_img_volume, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(cont_volume_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(cont_volume_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_slider_volume
    page_head.volume_silder = lv_slider_create(cont_volume);
    lv_obj_set_pos(page_head.volume_silder, 54, 12);
    lv_obj_set_size(page_head.volume_silder, 140, 8);
    lv_slider_set_range(page_head.volume_silder, 0, 100);
    lv_slider_set_mode(page_head.volume_silder, LV_SLIDER_MODE_NORMAL);
    lv_slider_set_value(page_head.volume_silder, 50, LV_ANIM_OFF);

    //Write style for screen_game_slider_volume, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.volume_silder, 60, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.volume_silder, lv_color_hex(0x34ffa4), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.volume_silder, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.volume_silder, 50, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(page_head.volume_silder, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(page_head.volume_silder, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_game_slider_volume, Part: LV_PART_INDICATOR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.volume_silder, 255, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.volume_silder, lv_color_hex(0x34ff98), LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.volume_silder, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.volume_silder, 50, LV_PART_INDICATOR|LV_STATE_DEFAULT);

    //Write style for screen_game_slider_volume, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.volume_silder, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.volume_silder, lv_color_hex(0x00ed5c), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.volume_silder, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.volume_silder, 50, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes screen_game_label_volume
    page_head.volume_label = lv_label_create(cont_volume);
    lv_obj_set_pos( page_head.volume_label, 198, 8);
    lv_obj_set_size( page_head.volume_label, 30, 30);
    lv_label_set_text( page_head.volume_label, "50");
    lv_label_set_long_mode( page_head.volume_label, LV_LABEL_LONG_WRAP);

    //Write style for screen_game_label_volume, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color( page_head.volume_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font( page_head.volume_label, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa( page_head.volume_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align( page_head.volume_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width( page_head.volume_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_cont_sun
    lv_obj_t *cont_sun = lv_obj_create(page_head.control_panel);
    lv_obj_set_pos(cont_sun, 5, 2);
    lv_obj_set_size(cont_sun, 230, 35);
    lv_obj_set_scrollbar_mode(cont_sun, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_game_cont_sun, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(cont_sun, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(cont_sun, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(cont_sun, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(cont_sun, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(cont_sun, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(cont_sun, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(cont_sun, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(cont_sun, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_img_sun
    lv_obj_t *cont_sun_img  = lv_image_create(cont_sun);
    lv_obj_set_pos(cont_sun_img, 10, 3);
    lv_obj_set_size(cont_sun_img, 30, 30);
    lv_obj_add_flag(cont_sun_img, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_src(cont_sun_img, &_sun_RGB565A8_30x30);
    lv_image_set_pivot(cont_sun_img, 50,50);
    lv_image_set_rotation(cont_sun_img, 0);

    //Write style for screen_game_img_sun, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(cont_sun_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(cont_sun_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_slider_sun
    page_head.sun_silder = lv_slider_create(cont_sun);
    lv_obj_set_pos(page_head.sun_silder, 54, 12);
    lv_obj_set_size(page_head.sun_silder, 140, 8);
    lv_slider_set_range(page_head.sun_silder, 0, 100);
    lv_slider_set_mode(page_head.sun_silder, LV_SLIDER_MODE_NORMAL);
    lv_slider_set_value(page_head.sun_silder, 50, LV_ANIM_OFF);

    //Write style for screen_game_slider_sun, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.sun_silder, 60, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.sun_silder, lv_color_hex(0x34ffa4), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.sun_silder, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.sun_silder, 50, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(page_head.sun_silder, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(page_head.sun_silder, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_game_slider_sun, Part: LV_PART_INDICATOR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.sun_silder, 255, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.sun_silder, lv_color_hex(0x34ff98), LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.sun_silder, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.sun_silder, 50, LV_PART_INDICATOR|LV_STATE_DEFAULT);

    //Write style for screen_game_slider_sun, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(page_head.sun_silder, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(page_head.sun_silder, lv_color_hex(0x00ed5c), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(page_head.sun_silder, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.sun_silder, 50, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes screen_game_label_sun
    page_head.sun_label  = lv_label_create(cont_sun);
    lv_obj_set_pos(page_head.sun_label, 198, 8);
    lv_obj_set_size(page_head.sun_label, 30, 30);
    lv_label_set_text(page_head.sun_label, "50");
    lv_label_set_long_mode(page_head.sun_label, LV_LABEL_LONG_WRAP);

    //Write style for screen_game_label_sun, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(page_head.sun_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(page_head.sun_label, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(page_head.sun_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(page_head.sun_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(page_head.sun_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

  //Write codes screen_game_cont_wifi
    lv_obj_t *cont_wifi = lv_obj_create(page_head.control_panel);
    lv_obj_set_pos(cont_wifi, 5, 115);
    lv_obj_set_size(cont_wifi, 230, 35);
    lv_obj_set_scrollbar_mode(cont_wifi, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_game_cont_wifi, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(cont_wifi, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(cont_wifi, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(cont_wifi, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(cont_wifi, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(cont_wifi, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(cont_wifi, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(cont_wifi, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(cont_wifi, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_img_wifi
    lv_obj_t *cont_wifi_img = lv_image_create(cont_wifi);
    lv_obj_set_pos(cont_wifi_img, 10, 3);
    lv_obj_set_size(cont_wifi_img, 30, 30);
    lv_obj_add_flag(cont_wifi_img, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_src(cont_wifi_img, &_wifiEnbale_RGB565A8_30x30);
    lv_image_set_pivot(cont_wifi_img, 50,50);
    lv_image_set_rotation(cont_wifi_img, 0);

    //Write style for screen_game_img_wifi, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(cont_wifi_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(cont_wifi_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_game_sw_wifi
    page_head.wifi_switch = lv_switch_create(cont_wifi);
    lv_obj_set_pos( page_head.wifi_switch, 60, 6);
    lv_obj_set_size( page_head.wifi_switch, 40, 20);

    //Write style for screen_game_sw_wifi, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa( page_head.wifi_switch, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color( page_head.wifi_switch, lv_color_hex(0xc9ff00), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir( page_head.wifi_switch, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width( page_head.wifi_switch, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius( page_head.wifi_switch, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width( page_head.wifi_switch, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_game_sw_wifi, Part: LV_PART_INDICATOR, State: LV_STATE_CHECKED.
    lv_obj_set_style_bg_opa( page_head.wifi_switch, 255, LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_bg_color( page_head.wifi_switch, lv_color_hex(0xffb900), LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_bg_grad_dir( page_head.wifi_switch, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_CHECKED);
    lv_obj_set_style_border_width( page_head.wifi_switch, 0, LV_PART_INDICATOR|LV_STATE_CHECKED);

    //Write style for screen_game_sw_wifi, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa( page_head.wifi_switch, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color( page_head.wifi_switch, lv_color_hex(0xe06105), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir( page_head.wifi_switch, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width( page_head.wifi_switch, 0, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius( page_head.wifi_switch, 10, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes screen_game_label_wifi
    page_head.wifi_status_label = lv_label_create(cont_wifi);
    lv_obj_set_pos(  page_head.wifi_status_label, 108, 0);
    lv_obj_set_size(  page_head.wifi_status_label, 30, 30);
    lv_label_set_text(  page_head.wifi_status_label, "off");
    lv_label_set_long_mode(  page_head.wifi_status_label, LV_LABEL_LONG_WRAP);

    //Write style for screen_game_label_wifi, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(  page_head.wifi_status_label, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(  page_head.wifi_status_label, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(  page_head.wifi_status_label, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(  page_head.wifi_status_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(  page_head.wifi_status_label, 8, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(  page_head.wifi_status_label, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

     //Write codes screen_game_btn_usb_disk
     lv_obj_t * btn_usb_disk = lv_button_create(cont_wifi);
     lv_obj_set_pos(btn_usb_disk, 150, 2);
     lv_obj_set_size(btn_usb_disk, 32, 32);
     lv_obj_t *  btn_usb_disk_label = lv_label_create(btn_usb_disk);
     lv_label_set_text(btn_usb_disk_label, "" LV_SYMBOL_USB " ");
     lv_label_set_long_mode(btn_usb_disk_label, LV_LABEL_LONG_WRAP);
     lv_obj_align(btn_usb_disk_label, LV_ALIGN_CENTER, 0, 0);
     lv_obj_set_style_pad_all(btn_usb_disk, 0, LV_STATE_DEFAULT);
     lv_obj_set_width(btn_usb_disk_label, LV_PCT(100));

        //Write style for screen_game_btn_usb_disk, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
     lv_obj_set_style_bg_opa(btn_usb_disk, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
     lv_obj_set_style_border_width(btn_usb_disk, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
     lv_obj_set_style_radius(btn_usb_disk, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
     lv_obj_set_style_shadow_width(btn_usb_disk, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
     lv_obj_set_style_text_color(btn_usb_disk, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
     lv_obj_set_style_text_font(btn_usb_disk, &lv_font_montserratMedium_20, LV_PART_MAIN|LV_STATE_DEFAULT);
     lv_obj_set_style_text_opa(btn_usb_disk, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
     lv_obj_set_style_text_align(btn_usb_disk, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);


    // 事件绑在 lv_layer_top()：pageHeadCont 隐藏后仍能收到点击（靠子对象冒泡上来），
    // 从而在面板展开时再次点击可收起。layer_top 不加 CLICKABLE，保持点击穿透到子对象。
    // 给两个容器子树开启冒泡（交互控件除外），点击顶部条/面板空白区即可切换。
    enable_bubble_recursive(page_head.pageHeadCont);
    enable_bubble_recursive(page_head.control_panel);
    lv_obj_add_event_cb(lv_layer_top(), page_head_click_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(page_head.time_silder,time_change_handler,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_add_event_cb(page_head.sun_silder,sun_change_handler,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_add_event_cb(page_head.volume_silder,volume_change_handler,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_add_event_cb(page_head.wifi_switch,wifi_switch_cb,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_add_event_cb(btn_usb_disk,udisk_entry_click_handler,LV_EVENT_CLICKED,NULL);



}

void custom_init(lv_ui *ui)
{
     create_head();
}

void screen_load_register(screen_load *screen_load){
       screen_load_method = screen_load;
}
void screen_load_execute(lv_obj_t *obj,SCREEN_LOAD_STAUS loadStatus){

  if(obj == guider_ui.screen_home){
        screen_load_method->main_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_wifi){
        screen_load_method->wifi_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_photo){
        screen_load_method->photo_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_music){
        screen_load_method->music_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_robot){   
        screen_load_method->robot_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_radio){
        screen_load_method->radio_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_camera){
        screen_load_method->camera_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_weather){
        screen_load_method->weather_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_anim){
        screen_load_method->lottie_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_game){
        screen_load_method->game_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_fishtank){
        screen_load_method->fishtank_screen_load(loadStatus);
    }else if(obj == guider_ui.screen_record_vol){
        screen_load_method->record_vol_screen_load(loadStatus);
    }

}