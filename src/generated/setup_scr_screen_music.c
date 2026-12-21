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



void setup_scr_screen_music(lv_ui *ui)
{
    //Write codes screen_music
    ui->screen_music = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen_music, 240, 320);
    lv_obj_set_scrollbar_mode(ui->screen_music, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(ui->screen_music, LV_OBJ_FLAG_SCROLLABLE);

    //Write style for screen_music, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music, lv_color_hex(0x1b2b4d), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_src(ui->screen_music, &_music_player_bg_RGB565A8_240x320, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_opa(ui->screen_music, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_image_recolor_opa(ui->screen_music, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_player
    ui->screen_music_player = lv_obj_create(ui->screen_music);
    lv_obj_set_pos(ui->screen_music_player, 0, 0);
    lv_obj_set_size(ui->screen_music_player, 240, 320);
    lv_obj_set_scrollbar_mode(ui->screen_music_player, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(ui->screen_music_player, LV_OBJ_FLAG_SCROLLABLE);

    //Write style for screen_music_player, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_player, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_player, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_player, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_player, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_player, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_player, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_player, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_player, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_slider
    ui->screen_music_slider = lv_slider_create(ui->screen_music_player);
    lv_obj_set_pos(ui->screen_music_slider, 22, 298);
    lv_obj_set_size(ui->screen_music_slider, 200, 2);
    lv_slider_set_range(ui->screen_music_slider, 0, 100);
    lv_slider_set_mode(ui->screen_music_slider, LV_SLIDER_MODE_NORMAL);
    lv_slider_set_value(ui->screen_music_slider, 0, LV_ANIM_OFF);

    //Write style for screen_music_slider, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music_slider, 194, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music_slider, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music_slider, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_slider, 8, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_outline_width(ui->screen_music_slider, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_slider, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_slider, Part: LV_PART_INDICATOR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music_slider, 255, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music_slider, lv_color_hex(0x2195f6), LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music_slider, LV_GRAD_DIR_NONE, LV_PART_INDICATOR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_slider, 8, LV_PART_INDICATOR|LV_STATE_DEFAULT);

    //Write style for screen_music_slider, Part: LV_PART_KNOB, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_music_slider, 255, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music_slider, lv_color_hex(0x2195f6), LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music_slider, LV_GRAD_DIR_NONE, LV_PART_KNOB|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_slider, 8, LV_PART_KNOB|LV_STATE_DEFAULT);

    //Write codes screen_music_label_slider_time
    ui->screen_music_label_slider_time = lv_label_create(ui->screen_music_player);
    lv_obj_set_pos(ui->screen_music_label_slider_time, 167, 305);
    lv_obj_set_size(ui->screen_music_label_slider_time, 60, 12);
    lv_label_set_text(ui->screen_music_label_slider_time, "00:00/00:00");
    lv_label_set_long_mode(ui->screen_music_label_slider_time, LV_LABEL_LONG_WRAP);

    //Write style for screen_music_label_slider_time, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_label_slider_time, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_label_slider_time, &lv_font_montserratMedium_8, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_label_slider_time, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_label_slider_time, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_label_slider_time, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_label_title
    ui->screen_music_label_title = lv_label_create(ui->screen_music_player);
    lv_obj_set_pos(ui->screen_music_label_title, 50, 0);
    lv_obj_set_size(ui->screen_music_label_title, 140, 30);
    lv_label_set_text(ui->screen_music_label_title, "");
    lv_label_set_long_mode(ui->screen_music_label_title, LV_LABEL_LONG_SCROLL_CIRCULAR);

    //Write style for screen_music_label_title, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_label_title, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_label_title, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_label_title, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_label_title, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_label_title, 8, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_label_title, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_cont_cover
    ui->screen_music_cont_cover = lv_obj_create(ui->screen_music_player);
    lv_obj_set_pos(ui->screen_music_cont_cover, 0, 30);
    lv_obj_set_size(ui->screen_music_cont_cover, 240, 205);
    lv_obj_set_scrollbar_mode(ui->screen_music_cont_cover, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_music_cont_cover, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_cont_cover, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_cont_cover, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_cont_cover, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_cont_cover, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_cont_cover, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_cont_cover, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_cont_cover, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_cont_cover, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_album_img
    ui->screen_music_album_img = lv_image_create(ui->screen_music_cont_cover);
    lv_obj_set_pos(ui->screen_music_album_img, 30, 0);
    lv_obj_set_size(ui->screen_music_album_img, 180, 180);
    lv_obj_add_flag(ui->screen_music_album_img, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_src(ui->screen_music_album_img, &_music_cover_RGB565A8_180x180);
    lv_image_set_pivot(ui->screen_music_album_img, 50,50);
    lv_image_set_rotation(ui->screen_music_album_img, 0);

    //Write style for screen_music_album_img, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_album_img, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(ui->screen_music_album_img, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_label_music_name
    ui->screen_music_label_music_name = lv_label_create(ui->screen_music_cont_cover);
    lv_obj_set_pos(ui->screen_music_label_music_name, 20, 180);
    lv_obj_set_size(ui->screen_music_label_music_name, 200, 20);
    lv_label_set_text_static(ui->screen_music_label_music_name, "");
    lv_label_set_long_mode(ui->screen_music_label_music_name, LV_LABEL_LONG_SCROLL);

    //Write style for screen_music_label_music_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_label_music_name, lv_color_hex(0x00ff01), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_label_music_name, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_label_music_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_label_music_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_label_music_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_cont_operate
    ui->screen_music_cont_operate = lv_obj_create(ui->screen_music_player);
    lv_obj_set_pos(ui->screen_music_cont_operate, 5, 240);
    lv_obj_set_size(ui->screen_music_cont_operate, 230, 40);
    lv_obj_set_scrollbar_mode(ui->screen_music_cont_operate, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_music_cont_operate, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_cont_operate, 20, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_cont_operate, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_music_cont_operate, lv_color_hex(0x0F2027), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_music_cont_operate, LV_GRAD_DIR_HOR, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui->screen_music_cont_operate, lv_color_hex(0x2C5364), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui->screen_music_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui->screen_music_cont_operate, 175, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_cont_operate, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_imgbtn_pre
    ui->screen_music_imgbtn_pre = lv_imagebutton_create(ui->screen_music_cont_operate);
    lv_obj_set_pos(ui->screen_music_imgbtn_pre, 50, 5);
    lv_obj_set_size(ui->screen_music_imgbtn_pre, 30, 30);
    lv_imagebutton_set_src(ui->screen_music_imgbtn_pre, LV_IMAGEBUTTON_STATE_RELEASED, &_icon_prev_RGB565A8_30x30, NULL, NULL);
    ui->screen_music_imgbtn_pre_label = lv_label_create(ui->screen_music_imgbtn_pre);
    lv_label_set_text(ui->screen_music_imgbtn_pre_label, "");
    lv_label_set_long_mode(ui->screen_music_imgbtn_pre_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_imgbtn_pre_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_imgbtn_pre, 0, LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_pre, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_pre, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_pre, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_pre, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_imgbtn_pre, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_pre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_pre, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_pre, 0, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_pre, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_pre, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_pre, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_pre, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_pre, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_music_imgbtn_pre, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_pre, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_pre, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_pre, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_pre, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_pre, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_pre, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_music_imgbtn_pre, Part: LV_PART_MAIN, State: LV_IMAGEBUTTON_STATE_RELEASED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_pre, 0, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_pre, 255, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);

    //Write codes screen_music_imgbtn_next
    ui->screen_music_imgbtn_next = lv_imagebutton_create(ui->screen_music_cont_operate);
    lv_obj_set_pos(ui->screen_music_imgbtn_next, 140, 4);
    lv_obj_set_size(ui->screen_music_imgbtn_next, 30, 30);
    lv_imagebutton_set_src(ui->screen_music_imgbtn_next, LV_IMAGEBUTTON_STATE_RELEASED, &_icon_next_RGB565A8_30x30, NULL, NULL);
    ui->screen_music_imgbtn_next_label = lv_label_create(ui->screen_music_imgbtn_next);
    lv_label_set_text(ui->screen_music_imgbtn_next_label, "");
    lv_label_set_long_mode(ui->screen_music_imgbtn_next_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_imgbtn_next_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_imgbtn_next, 0, LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_next, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_next, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_next, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_next, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_imgbtn_next, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_next, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_next, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_next, 0, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_next, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_next, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_next, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_next, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_next, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_music_imgbtn_next, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_next, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_next, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_next, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_next, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_next, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_next, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_music_imgbtn_next, Part: LV_PART_MAIN, State: LV_IMAGEBUTTON_STATE_RELEASED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_next, 0, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_next, 255, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);

    //Write codes screen_music_imgbtn_play
    ui->screen_music_imgbtn_play = lv_imagebutton_create(ui->screen_music_cont_operate);
    lv_obj_set_pos(ui->screen_music_imgbtn_play, 95, 5);
    lv_obj_set_size(ui->screen_music_imgbtn_play, 30, 30);
    lv_obj_add_flag(ui->screen_music_imgbtn_play, LV_OBJ_FLAG_CHECKABLE);
    lv_imagebutton_set_src(ui->screen_music_imgbtn_play, LV_IMAGEBUTTON_STATE_RELEASED, &_btn_play_RGB565A8_30x30, NULL, NULL);
    lv_imagebutton_set_src(ui->screen_music_imgbtn_play, LV_IMAGEBUTTON_STATE_CHECKED_RELEASED, &_btn_pause_RGB565A8_30x30, NULL, NULL);
    ui->screen_music_imgbtn_play_label = lv_label_create(ui->screen_music_imgbtn_play);
    lv_label_set_text(ui->screen_music_imgbtn_play_label, "");
    lv_label_set_long_mode(ui->screen_music_imgbtn_play_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_imgbtn_play_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_imgbtn_play, 0, LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_play, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_play, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_play, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_play, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_imgbtn_play, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_play, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_play, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_play, 0, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_play, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_play, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_play, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_play, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_play, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_music_imgbtn_play, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_play, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_play, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_play, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_play, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_play, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_play, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_music_imgbtn_play, Part: LV_PART_MAIN, State: LV_IMAGEBUTTON_STATE_RELEASED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_play, 0, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_play, 255, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);

    //Write codes screen_music_imgbtn_list
    ui->screen_music_imgbtn_list = lv_imagebutton_create(ui->screen_music_cont_operate);
    lv_obj_set_pos(ui->screen_music_imgbtn_list, 180, 5);
    lv_obj_set_size(ui->screen_music_imgbtn_list, 30, 30);
    lv_imagebutton_set_src(ui->screen_music_imgbtn_list, LV_IMAGEBUTTON_STATE_RELEASED, &_icon_menu_RGB565A8_30x30, NULL, NULL);
    ui->screen_music_imgbtn_list_label = lv_label_create(ui->screen_music_imgbtn_list);
    lv_label_set_text(ui->screen_music_imgbtn_list_label, "");
    lv_label_set_long_mode(ui->screen_music_imgbtn_list_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_imgbtn_list_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_imgbtn_list, 0, LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_list, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_list, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_list, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_list, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_imgbtn_list, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_list, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_list, 0, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_list, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_list, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_list, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_list, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_list, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_music_imgbtn_list, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_list, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_list, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_list, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_list, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_list, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_list, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_music_imgbtn_list, Part: LV_PART_MAIN, State: LV_IMAGEBUTTON_STATE_RELEASED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_list, 0, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_list, 255, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);

    //Write codes screen_music_imgbtn_rnd
    ui->screen_music_imgbtn_rnd = lv_imagebutton_create(ui->screen_music_cont_operate);
    lv_obj_set_pos(ui->screen_music_imgbtn_rnd, 10, 5);
    lv_obj_set_size(ui->screen_music_imgbtn_rnd, 30, 30);
    lv_obj_add_flag(ui->screen_music_imgbtn_rnd, LV_OBJ_FLAG_CHECKABLE);
    lv_imagebutton_set_src(ui->screen_music_imgbtn_rnd, LV_IMAGEBUTTON_STATE_RELEASED, &_mode_sequence_RGB565A8_30x30, NULL, NULL);
    lv_imagebutton_set_src(ui->screen_music_imgbtn_rnd, LV_IMAGEBUTTON_STATE_CHECKED_RELEASED, &_mode_shuffle_RGB565A8_30x30, NULL, NULL);
    ui->screen_music_imgbtn_rnd_label = lv_label_create(ui->screen_music_imgbtn_rnd);
    lv_label_set_text(ui->screen_music_imgbtn_rnd_label, "");
    lv_label_set_long_mode(ui->screen_music_imgbtn_rnd_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_music_imgbtn_rnd_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_music_imgbtn_rnd, 0, LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_rnd, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_rnd, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_rnd, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_rnd, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_imgbtn_rnd, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_rnd, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_music_imgbtn_rnd, Part: LV_PART_MAIN, State: LV_STATE_PRESSED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_rnd, 0, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_rnd, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_rnd, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_rnd, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_rnd, 255, LV_PART_MAIN|LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_rnd, 0, LV_PART_MAIN|LV_STATE_PRESSED);

    //Write style for screen_music_imgbtn_rnd, Part: LV_PART_MAIN, State: LV_STATE_CHECKED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_rnd, 0, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_rnd, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_color(ui->screen_music_imgbtn_rnd, lv_color_hex(0xFF33FF), LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_font(ui->screen_music_imgbtn_rnd, &lv_font_montserratMedium_12, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(ui->screen_music_imgbtn_rnd, 255, LV_PART_MAIN|LV_STATE_CHECKED);
    lv_obj_set_style_shadow_width(ui->screen_music_imgbtn_rnd, 0, LV_PART_MAIN|LV_STATE_CHECKED);

    //Write style for screen_music_imgbtn_rnd, Part: LV_PART_MAIN, State: LV_IMAGEBUTTON_STATE_RELEASED.
    lv_obj_set_style_image_recolor_opa(ui->screen_music_imgbtn_rnd, 0, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);
    lv_obj_set_style_image_opa(ui->screen_music_imgbtn_rnd, 255, LV_PART_MAIN|LV_IMAGEBUTTON_STATE_RELEASED);

    //Write codes screen_music_player_list
    ui->screen_music_player_list = lv_obj_create(ui->screen_music);
    lv_obj_set_pos(ui->screen_music_player_list, 240, 0);
    lv_obj_set_size(ui->screen_music_player_list, 240, 320);
    lv_obj_set_scrollbar_mode(ui->screen_music_player_list, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(ui->screen_music_player_list, LV_OBJ_FLAG_SCROLLABLE);

    //Write style for screen_music_player_list, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_player_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_player_list, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_player_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_player_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_player_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_player_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_player_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_player_list, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_music_list_music
    ui->screen_music_list_music = lv_list_create(ui->screen_music_player_list);
    lv_obj_set_pos(ui->screen_music_list_music, 0, 35);
    lv_obj_set_size(ui->screen_music_list_music, 240, 285);
    lv_obj_set_scrollbar_mode(ui->screen_music_list_music, LV_SCROLLBAR_MODE_AUTO);
    ui->screen_music_list_music_item0 = lv_list_add_button(ui->screen_music_list_music, LV_SYMBOL_SAVE, "save");

    //Write style state: LV_STATE_DEFAULT for &style_screen_music_list_music_main_main_default
    static lv_style_t style_screen_music_list_music_main_main_default;
    ui_init_style(&style_screen_music_list_music_main_main_default);

    lv_style_set_pad_top(&style_screen_music_list_music_main_main_default, 5);
    lv_style_set_pad_left(&style_screen_music_list_music_main_main_default, 5);
    lv_style_set_pad_right(&style_screen_music_list_music_main_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_music_list_music_main_main_default, 5);
    lv_style_set_bg_opa(&style_screen_music_list_music_main_main_default, 0);
    lv_style_set_border_width(&style_screen_music_list_music_main_main_default, 0);
    lv_style_set_radius(&style_screen_music_list_music_main_main_default, 3);
    lv_style_set_shadow_width(&style_screen_music_list_music_main_main_default, 0);
    lv_obj_add_style(ui->screen_music_list_music, &style_screen_music_list_music_main_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_music_list_music_main_scrollbar_default
    static lv_style_t style_screen_music_list_music_main_scrollbar_default;
    ui_init_style(&style_screen_music_list_music_main_scrollbar_default);

    lv_style_set_radius(&style_screen_music_list_music_main_scrollbar_default, 3);
    lv_style_set_bg_opa(&style_screen_music_list_music_main_scrollbar_default, 255);
    lv_style_set_bg_color(&style_screen_music_list_music_main_scrollbar_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_music_list_music_main_scrollbar_default, LV_GRAD_DIR_NONE);
    lv_obj_add_style(ui->screen_music_list_music, &style_screen_music_list_music_main_scrollbar_default, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_music_list_music_extra_btns_main_default
    static lv_style_t style_screen_music_list_music_extra_btns_main_default;
    ui_init_style(&style_screen_music_list_music_extra_btns_main_default);

    lv_style_set_pad_top(&style_screen_music_list_music_extra_btns_main_default, 5);
    lv_style_set_pad_left(&style_screen_music_list_music_extra_btns_main_default, 5);
    lv_style_set_pad_right(&style_screen_music_list_music_extra_btns_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_music_list_music_extra_btns_main_default, 5);
    lv_style_set_border_width(&style_screen_music_list_music_extra_btns_main_default, 0);
    lv_style_set_text_color(&style_screen_music_list_music_extra_btns_main_default, lv_color_hex(0x0D3055));
    lv_style_set_text_font(&style_screen_music_list_music_extra_btns_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_music_list_music_extra_btns_main_default, 255);
    lv_style_set_radius(&style_screen_music_list_music_extra_btns_main_default, 3);
    lv_style_set_bg_opa(&style_screen_music_list_music_extra_btns_main_default, 255);
    lv_style_set_bg_color(&style_screen_music_list_music_extra_btns_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_music_list_music_extra_btns_main_default, LV_GRAD_DIR_NONE);
    lv_obj_add_style(ui->screen_music_list_music_item0, &style_screen_music_list_music_extra_btns_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_music_list_music_extra_texts_main_default
    static lv_style_t style_screen_music_list_music_extra_texts_main_default;
    ui_init_style(&style_screen_music_list_music_extra_texts_main_default);

    lv_style_set_pad_top(&style_screen_music_list_music_extra_texts_main_default, 5);
    lv_style_set_pad_left(&style_screen_music_list_music_extra_texts_main_default, 5);
    lv_style_set_pad_right(&style_screen_music_list_music_extra_texts_main_default, 5);
    lv_style_set_pad_bottom(&style_screen_music_list_music_extra_texts_main_default, 5);
    lv_style_set_border_width(&style_screen_music_list_music_extra_texts_main_default, 0);
    lv_style_set_text_color(&style_screen_music_list_music_extra_texts_main_default, lv_color_hex(0x0D3055));
    lv_style_set_text_font(&style_screen_music_list_music_extra_texts_main_default, &lv_font_montserratMedium_12);
    lv_style_set_text_opa(&style_screen_music_list_music_extra_texts_main_default, 255);
    lv_style_set_radius(&style_screen_music_list_music_extra_texts_main_default, 3);
    lv_style_set_transform_width(&style_screen_music_list_music_extra_texts_main_default, 0);
    lv_style_set_bg_opa(&style_screen_music_list_music_extra_texts_main_default, 255);
    lv_style_set_bg_color(&style_screen_music_list_music_extra_texts_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_music_list_music_extra_texts_main_default, LV_GRAD_DIR_NONE);

    //Write codes screen_music_label_song_name
    ui->screen_music_label_song_name = lv_label_create(ui->screen_music_player_list);
    lv_obj_set_pos(ui->screen_music_label_song_name, 50, 5);
    lv_obj_set_size(ui->screen_music_label_song_name, 140, 30);
    lv_label_set_text(ui->screen_music_label_song_name, "");
    lv_label_set_long_mode(ui->screen_music_label_song_name, LV_LABEL_LONG_SCROLL_CIRCULAR);

    //Write style for screen_music_label_song_name, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_music_label_song_name, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_music_label_song_name, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_music_label_song_name, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_music_label_song_name, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_music_label_song_name, 8, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_music_label_song_name, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of screen_music.


    //Update current screen layout.
    lv_obj_update_layout(ui->screen_music);

    //Init events for screen.
    events_init_screen_music(ui);
}
