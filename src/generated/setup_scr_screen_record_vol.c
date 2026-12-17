/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "lvgl.h"
#include <stdio.h>
#include "gui_guider.h"
#include "events_init.h"
#include "widgets_init.h"
#include "../custom/custom.h"



void setup_scr_screen_record_vol(lv_ui *ui)
{
    //Write codes screen_record_vol
    ui->screen_record_vol = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen_record_vol, 240, 320);
    lv_obj_set_scrollbar_mode(ui->screen_record_vol, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_record_vol, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_record_vol, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_record_vol, lv_color_hex(0x1b2b4d), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_record_vol, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_cont_main
    ui->screen_record_vol_cont_main = lv_obj_create(ui->screen_record_vol);
    lv_obj_set_pos(ui->screen_record_vol_cont_main, 15, 35);
    lv_obj_set_size(ui->screen_record_vol_cont_main, 210, 200);
    lv_obj_set_scrollbar_mode(ui->screen_record_vol_cont_main, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(ui->screen_record_vol_cont_main, LV_OBJ_FLAG_SCROLLABLE);

    //Write style for screen_record_vol_cont_main, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_record_vol_cont_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_record_vol_cont_main, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_record_vol_cont_main, 16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_record_vol_cont_main, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_record_vol_cont_main, LV_GRAD_DIR_HOR, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui->screen_record_vol_cont_main, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui->screen_record_vol_cont_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui->screen_record_vol_cont_main, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_record_vol_cont_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_record_vol_cont_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_record_vol_cont_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_record_vol_cont_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_cont_main, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui->screen_record_vol_cont_main, lv_color_hex(0xcdc6c6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui->screen_record_vol_cont_main, 79, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui->screen_record_vol_cont_main, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_offset_x(ui->screen_record_vol_cont_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_offset_y(ui->screen_record_vol_cont_main, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_cont_wave
    ui->screen_record_vol_cont_wave = lv_obj_create(ui->screen_record_vol_cont_main);
    lv_obj_set_pos(ui->screen_record_vol_cont_wave, 1, 65);
    lv_obj_set_size(ui->screen_record_vol_cont_wave, 210, 135);
    lv_obj_set_scrollbar_mode(ui->screen_record_vol_cont_wave, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_record_vol_cont_wave, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_record_vol_cont_wave, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_record_vol_cont_wave, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_record_vol_cont_wave, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_record_vol_cont_wave, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_record_vol_cont_wave, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_record_vol_cont_wave, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_record_vol_cont_wave, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_cont_wave, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_list_records
    ui->screen_record_vol_list_records = lv_list_create(ui->screen_record_vol_cont_main);
    lv_obj_set_pos(ui->screen_record_vol_list_records, 0, 65);
    lv_obj_set_size(ui->screen_record_vol_list_records, 210, 135);
    lv_obj_set_scrollbar_mode(ui->screen_record_vol_list_records, LV_SCROLLBAR_MODE_OFF);

    //Write style state: LV_STATE_DEFAULT for &style_screen_record_vol_list_records_main_main_default
    static lv_style_t style_screen_record_vol_list_records_main_main_default;
    ui_init_style(&style_screen_record_vol_list_records_main_main_default);

    lv_style_set_pad_top(&style_screen_record_vol_list_records_main_main_default, 2);
    lv_style_set_pad_left(&style_screen_record_vol_list_records_main_main_default, 2);
    lv_style_set_pad_right(&style_screen_record_vol_list_records_main_main_default, 2);
    lv_style_set_pad_bottom(&style_screen_record_vol_list_records_main_main_default, 2);
    lv_style_set_bg_opa(&style_screen_record_vol_list_records_main_main_default, 0);
    lv_style_set_border_width(&style_screen_record_vol_list_records_main_main_default, 0);
    lv_style_set_radius(&style_screen_record_vol_list_records_main_main_default, 3);
    lv_style_set_shadow_width(&style_screen_record_vol_list_records_main_main_default, 0);
    lv_obj_add_style(ui->screen_record_vol_list_records, &style_screen_record_vol_list_records_main_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_record_vol_list_records_main_scrollbar_default
    static lv_style_t style_screen_record_vol_list_records_main_scrollbar_default;
    ui_init_style(&style_screen_record_vol_list_records_main_scrollbar_default);

    lv_style_set_radius(&style_screen_record_vol_list_records_main_scrollbar_default, 3);
    lv_style_set_bg_opa(&style_screen_record_vol_list_records_main_scrollbar_default, 255);
    lv_style_set_bg_color(&style_screen_record_vol_list_records_main_scrollbar_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_record_vol_list_records_main_scrollbar_default, LV_GRAD_DIR_NONE);
    lv_obj_add_style(ui->screen_record_vol_list_records, &style_screen_record_vol_list_records_main_scrollbar_default, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_record_vol_list_records_extra_btns_main_default
    static lv_style_t style_screen_record_vol_list_records_extra_btns_main_default;
    ui_init_style(&style_screen_record_vol_list_records_extra_btns_main_default);

    lv_style_set_pad_top(&style_screen_record_vol_list_records_extra_btns_main_default, 5);
    lv_style_set_pad_left(&style_screen_record_vol_list_records_extra_btns_main_default, 5);
    lv_style_set_pad_right(&style_screen_record_vol_list_records_extra_btns_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_record_vol_list_records_extra_btns_main_default, 5);
    lv_style_set_border_width(&style_screen_record_vol_list_records_extra_btns_main_default, 0);
    lv_style_set_text_color(&style_screen_record_vol_list_records_extra_btns_main_default, lv_color_hex(0x0D3055));
    lv_style_set_text_font(&style_screen_record_vol_list_records_extra_btns_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_record_vol_list_records_extra_btns_main_default, 255);
    lv_style_set_radius(&style_screen_record_vol_list_records_extra_btns_main_default, 3);
    lv_style_set_bg_opa(&style_screen_record_vol_list_records_extra_btns_main_default, 255);
    lv_style_set_bg_color(&style_screen_record_vol_list_records_extra_btns_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_record_vol_list_records_extra_btns_main_default, LV_GRAD_DIR_NONE);

    //Write style state: LV_STATE_DEFAULT for &style_screen_record_vol_list_records_extra_texts_main_default
    static lv_style_t style_screen_record_vol_list_records_extra_texts_main_default;
    ui_init_style(&style_screen_record_vol_list_records_extra_texts_main_default);

    lv_style_set_pad_top(&style_screen_record_vol_list_records_extra_texts_main_default, 5);
    lv_style_set_pad_left(&style_screen_record_vol_list_records_extra_texts_main_default, 5);
    lv_style_set_pad_right(&style_screen_record_vol_list_records_extra_texts_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_record_vol_list_records_extra_texts_main_default, 5);
    lv_style_set_border_width(&style_screen_record_vol_list_records_extra_texts_main_default, 0);
    lv_style_set_text_color(&style_screen_record_vol_list_records_extra_texts_main_default, lv_color_hex(0x0D3055));
    lv_style_set_text_font(&style_screen_record_vol_list_records_extra_texts_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_record_vol_list_records_extra_texts_main_default, 255);
    lv_style_set_radius(&style_screen_record_vol_list_records_extra_texts_main_default, 3);
    lv_style_set_transform_width(&style_screen_record_vol_list_records_extra_texts_main_default, 0);
    lv_style_set_bg_opa(&style_screen_record_vol_list_records_extra_texts_main_default, 255);
    lv_style_set_bg_color(&style_screen_record_vol_list_records_extra_texts_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_record_vol_list_records_extra_texts_main_default, LV_GRAD_DIR_NONE);

    //Write codes screen_record_vol_cont_status
    ui->screen_record_vol_cont_status = lv_obj_create(ui->screen_record_vol_cont_main);
    lv_obj_set_pos(ui->screen_record_vol_cont_status, 0, 0);
    lv_obj_set_size(ui->screen_record_vol_cont_status, 210, 35);
    lv_obj_set_scrollbar_mode(ui->screen_record_vol_cont_status, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_record_vol_cont_status, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_record_vol_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_record_vol_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_record_vol_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_record_vol_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_record_vol_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_record_vol_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_record_vol_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_cont_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_label_list
    ui->screen_record_vol_label_list = lv_label_create(ui->screen_record_vol_cont_status);
    lv_obj_set_pos(ui->screen_record_vol_label_list, 168, 5);
    lv_obj_set_size(ui->screen_record_vol_label_list, 30, 30);
    lv_obj_add_flag(ui->screen_record_vol_label_list, LV_OBJ_FLAG_CLICKABLE);
    lv_label_set_text(ui->screen_record_vol_label_list, " " LV_SYMBOL_BARS " ");
    lv_label_set_long_mode(ui->screen_record_vol_label_list, LV_LABEL_LONG_WRAP);

    //Write style for screen_record_vol_label_list, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_record_vol_label_list, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_record_vol_label_list, &lv_font_montserratMedium_20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_record_vol_label_list, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_record_vol_label_list, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_label_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_img_mic
    ui->screen_record_vol_img_mic = lv_image_create(ui->screen_record_vol_cont_status);
    lv_obj_set_pos(ui->screen_record_vol_img_mic, 6, 5);
    lv_obj_set_size(ui->screen_record_vol_img_mic, 30, 30);
    lv_obj_add_flag(ui->screen_record_vol_img_mic, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_src(ui->screen_record_vol_img_mic, &_micro_press_RGB565A8_30x30);
    lv_image_set_pivot(ui->screen_record_vol_img_mic, 50,50);
    lv_image_set_rotation(ui->screen_record_vol_img_mic, 0);

    //Write style for screen_record_vol_img_mic, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_img_mic, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(ui->screen_record_vol_img_mic, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_label_status
    ui->screen_record_vol_label_status = lv_label_create(ui->screen_record_vol_cont_status);
    lv_obj_set_pos(ui->screen_record_vol_label_status, 40, 0);
    lv_obj_set_size(ui->screen_record_vol_label_status, 120, 25);
    lv_label_set_text(ui->screen_record_vol_label_status, "recording...");
    lv_label_set_long_mode(ui->screen_record_vol_label_status, LV_LABEL_LONG_WRAP);

    //Write style for screen_record_vol_label_status, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_record_vol_label_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_record_vol_label_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_record_vol_label_status, lv_color_hex(0xff8a8a), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_record_vol_label_status, &lv_font_montserratMedium_18, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_record_vol_label_status, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_record_vol_label_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_record_vol_label_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_record_vol_label_status, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_record_vol_label_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_record_vol_label_status, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_record_vol_label_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_record_vol_label_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_record_vol_label_status, 10, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_label_status, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_label_count_time
    ui->screen_record_vol_label_count_time = lv_label_create(ui->screen_record_vol_cont_main);
    lv_obj_set_pos(ui->screen_record_vol_label_count_time, 55, 40);
    lv_obj_set_size(ui->screen_record_vol_label_count_time, 100, 25);
    lv_label_set_text(ui->screen_record_vol_label_count_time, "00:00:00");
    lv_label_set_long_mode(ui->screen_record_vol_label_count_time, LV_LABEL_LONG_WRAP);

    //Write style for screen_record_vol_label_count_time, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_record_vol_label_count_time, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_record_vol_label_count_time, &lv_font_montserratMedium_20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_record_vol_label_count_time, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_record_vol_label_count_time, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_label_count_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_cont_operate
    ui->screen_record_vol_cont_operate = lv_obj_create(ui->screen_record_vol);
    lv_obj_set_pos(ui->screen_record_vol_cont_operate, 15, 259);
    lv_obj_set_size(ui->screen_record_vol_cont_operate, 210, 50);
    lv_obj_set_scrollbar_mode(ui->screen_record_vol_cont_operate, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_record_vol_cont_operate, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_record_vol_cont_operate, 1, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_record_vol_cont_operate, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_record_vol_cont_operate, lv_color_hex(0x353535), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_record_vol_cont_operate, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_record_vol_cont_operate, 20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_record_vol_cont_operate, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_record_vol_cont_operate, lv_color_hex(0x282828), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_record_vol_cont_operate, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_record_vol_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_record_vol_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_record_vol_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_record_vol_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_record_vol_btn_record
    ui->screen_record_vol_btn_record = lv_imagebutton_create(ui->screen_record_vol_cont_operate);
    lv_obj_set_pos(ui->screen_record_vol_btn_record, 86, 4);
    lv_obj_set_size(ui->screen_record_vol_btn_record, 40, 40);
    lv_obj_add_flag(ui->screen_record_vol_btn_record, LV_OBJ_FLAG_CHECKABLE);
    lv_imagebutton_set_src(ui->screen_record_vol_btn_record, LV_IMAGEBUTTON_STATE_RELEASED, &_icon_play_2x_RGB565A8_40x40, NULL, NULL);
    lv_imagebutton_set_src(ui->screen_record_vol_btn_record, LV_IMAGEBUTTON_STATE_CHECKED_RELEASED, &_icon_stop_2x_RGB565A8_40x40, NULL, NULL);
    ui->screen_record_vol_btn_record_label = lv_label_create(ui->screen_record_vol_btn_record);
    lv_label_set_text(ui->screen_record_vol_btn_record_label, "");
    lv_label_set_long_mode(ui->screen_record_vol_btn_record_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_record_vol_btn_record_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_record_vol_btn_record, 0, LV_STATE_DEFAULT);

    //Write style for screen_record_vol_btn_record, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_record, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_record, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_record, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_record, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_record_vol_btn_record, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_record, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_record_vol_btn_record, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_record, 0, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_record, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_record, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_record_vol_btn_record, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_record, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_record, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_record_vol_btn_record, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_record, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_record, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_record, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_record_vol_btn_record, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_record, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_record, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write codes screen_record_vol_btn_acc
    ui->screen_record_vol_btn_acc = lv_imagebutton_create(ui->screen_record_vol_cont_operate);
    lv_obj_set_pos(ui->screen_record_vol_btn_acc, 154, 4);
    lv_obj_set_size(ui->screen_record_vol_btn_acc, 40, 40);
    lv_imagebutton_set_src(ui->screen_record_vol_btn_acc, LV_IMAGEBUTTON_STATE_RELEASED, &_icon_ff_2x_RGB565A8_40x40, NULL, NULL);
    ui->screen_record_vol_btn_acc_label = lv_label_create(ui->screen_record_vol_btn_acc);
    lv_label_set_text(ui->screen_record_vol_btn_acc_label, "");
    lv_label_set_long_mode(ui->screen_record_vol_btn_acc_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_record_vol_btn_acc_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_record_vol_btn_acc, 0, LV_STATE_DEFAULT);

    //Write style for screen_record_vol_btn_acc, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_acc, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_record_vol_btn_acc, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_acc, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_record_vol_btn_acc, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_acc, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_record_vol_btn_acc, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_acc, 0, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_acc, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_acc, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_record_vol_btn_acc, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_acc, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_acc, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_record_vol_btn_acc, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_acc, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_acc, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_acc, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_record_vol_btn_acc, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_acc, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_acc, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_record_vol_btn_acc, Part: LV_PART_MAIN, State: LV_IMAGEBUTTON_STATE_RELEASED.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_acc, 0, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_acc, 255, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);

    //Write codes screen_record_vol_btn_dec
    ui->screen_record_vol_btn_dec = lv_imagebutton_create(ui->screen_record_vol_cont_operate);
    lv_obj_set_pos(ui->screen_record_vol_btn_dec, 17, 4);
    lv_obj_set_size(ui->screen_record_vol_btn_dec, 40, 40);
    lv_imagebutton_set_src(ui->screen_record_vol_btn_dec, LV_IMAGEBUTTON_STATE_RELEASED, &_icon_rew_2x_RGB565A8_40x40, NULL, NULL);
    ui->screen_record_vol_btn_dec_label = lv_label_create(ui->screen_record_vol_btn_dec);
    lv_label_set_text(ui->screen_record_vol_btn_dec_label, "");
    lv_label_set_long_mode(ui->screen_record_vol_btn_dec_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_record_vol_btn_dec_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_record_vol_btn_dec, 0, LV_STATE_DEFAULT);

    //Write style for screen_record_vol_btn_dec, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_dec, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_record_vol_btn_dec, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_dec, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_record_vol_btn_dec, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_dec, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_record_vol_btn_dec, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_dec, 0, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_dec, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_dec, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_record_vol_btn_dec, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_dec, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_dec, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_record_vol_btn_dec, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_dec, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_dec, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_record_vol_btn_dec, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_record_vol_btn_dec, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_record_vol_btn_dec, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_record_vol_btn_dec, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_record_vol_btn_dec, Part: LV_PART_MAIN, State: LV_IMAGEBUTTON_STATE_RELEASED.
    lv_obj_set_style_image_recolor_opa(ui->screen_record_vol_btn_dec, 0, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);
    lv_obj_set_style_image_opa(ui->screen_record_vol_btn_dec, 255, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);

    //The custom code of screen_record_vol.


    //Update current screen layout.
    lv_obj_update_layout(ui->screen_record_vol);

    //Init events for screen.
    events_init_screen_record_vol(ui);
}
