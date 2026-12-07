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



void setup_scr_screen_camera(lv_ui *ui)
{
    //Write codes screen_camera
    ui->screen_camera = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen_camera, 240, 320);
    lv_obj_set_scrollbar_mode(ui->screen_camera, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(ui->screen_camera, LV_OBJ_FLAG_SCROLLABLE);

    //Write style for screen_camera, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_camera, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_camera_cont_camera
    ui->screen_camera_cont_camera = lv_obj_create(ui->screen_camera);
    lv_obj_set_pos(ui->screen_camera_cont_camera, 240, 0);
    lv_obj_set_size(ui->screen_camera_cont_camera, 240, 320);
    lv_obj_set_scrollbar_mode(ui->screen_camera_cont_camera, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(ui->screen_camera_cont_camera, LV_OBJ_FLAG_SCROLLABLE);

    //Write style for screen_camera_cont_camera, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_camera_cont_camera, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_camera_cont_camera, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_camera_cont_camera, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_camera_cont_camera, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_camera_cont_camera, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_camera_cont_camera, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_camera_cont_camera, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_camera_cont_camera, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_camera_cont_camera, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_camera_cont_camera, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_camera_cont_photo
    ui->screen_camera_cont_photo = lv_obj_create(ui->screen_camera);
    lv_obj_set_pos(ui->screen_camera_cont_photo, 1, 0);
    lv_obj_set_size(ui->screen_camera_cont_photo, 240, 320);
    lv_obj_set_scrollbar_mode(ui->screen_camera_cont_photo, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(ui->screen_camera_cont_photo, LV_OBJ_FLAG_SCROLLABLE);

    //Write style for screen_camera_cont_photo, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_camera_cont_photo, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_camera_cont_photo, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_camera_cont_photo, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_camera_cont_photo, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_camera_cont_photo, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_camera_cont_photo, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_camera_cont_photo, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_camera_cont_photo, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_camera_cont_photo, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_camera_cont_photo, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_camera_img_photo
    ui->screen_camera_img_photo = lv_image_create(ui->screen_camera_cont_photo);
    lv_obj_set_pos(ui->screen_camera_img_photo, 0, 0);
    lv_obj_set_size(ui->screen_camera_img_photo, 240, 320);
    lv_obj_add_flag(ui->screen_camera_img_photo, LV_OBJ_FLAG_CLICKABLE);
    lv_image_set_src(ui->screen_camera_img_photo, &_confident_240x320_RGB565A8_240x320);
    lv_image_set_pivot(ui->screen_camera_img_photo, 50,50);
    lv_image_set_rotation(ui->screen_camera_img_photo, 0);

    //Write style for screen_camera_img_photo, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_image_recolor_opa(ui->screen_camera_img_photo, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_image_opa(ui->screen_camera_img_photo, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_camera_btn_next
    ui->screen_camera_btn_next = lv_button_create(ui->screen_camera_cont_photo);
    lv_obj_set_pos(ui->screen_camera_btn_next, 195, 130);
    lv_obj_set_size(ui->screen_camera_btn_next, 35, 30);
    ui->screen_camera_btn_next_label = lv_label_create(ui->screen_camera_btn_next);
    lv_label_set_text(ui->screen_camera_btn_next_label, "" LV_SYMBOL_RIGHT " ");
    lv_label_set_long_mode(ui->screen_camera_btn_next_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_camera_btn_next_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_camera_btn_next, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_camera_btn_next_label, LV_PCT(100));

    //Write style for screen_camera_btn_next, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_camera_btn_next, 103, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_camera_btn_next, lv_color_hex(0xb1c9de), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_camera_btn_next, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_camera_btn_next, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_camera_btn_next, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_camera_btn_next, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_camera_btn_next, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_camera_btn_next, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_camera_btn_next, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_camera_btn_next, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_camera_btn_pre
    ui->screen_camera_btn_pre = lv_button_create(ui->screen_camera_cont_photo);
    lv_obj_set_pos(ui->screen_camera_btn_pre, 4, 130);
    lv_obj_set_size(ui->screen_camera_btn_pre, 35, 30);
    ui->screen_camera_btn_pre_label = lv_label_create(ui->screen_camera_btn_pre);
    lv_label_set_text(ui->screen_camera_btn_pre_label, "" LV_SYMBOL_LEFT " ");
    lv_label_set_long_mode(ui->screen_camera_btn_pre_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_camera_btn_pre_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_camera_btn_pre, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_camera_btn_pre_label, LV_PCT(100));

    //Write style for screen_camera_btn_pre, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_camera_btn_pre, 103, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_camera_btn_pre, lv_color_hex(0xb1c9de), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_camera_btn_pre, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_camera_btn_pre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_camera_btn_pre, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_camera_btn_pre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_camera_btn_pre, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_camera_btn_pre, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_camera_btn_pre, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_camera_btn_pre, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of screen_camera.


    //Update current screen layout.
    lv_obj_update_layout(ui->screen_camera);

    //Init events for screen.
    events_init_screen_camera(ui);
}
