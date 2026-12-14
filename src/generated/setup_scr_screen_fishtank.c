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



void setup_scr_screen_fishtank(lv_ui *ui)
{
    //Write codes screen_fishtank
    ui->screen_fishtank = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen_fishtank, 240, 320);
    lv_obj_set_scrollbar_mode(ui->screen_fishtank, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_flag(ui->screen_fishtank, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(ui->screen_fishtank, LV_OBJ_FLAG_SCROLLABLE);

    //Write style for screen_fishtank, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_fishtank, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_fishtank, lv_color_hex(0x1B6B93), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_fishtank, LV_GRAD_DIR_VER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui->screen_fishtank, lv_color_hex(0x062E4E), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui->screen_fishtank, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui->screen_fishtank, 255, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_fishtank_cont_sand
    ui->screen_fishtank_cont_sand = lv_obj_create(ui->screen_fishtank);
    lv_obj_set_pos(ui->screen_fishtank_cont_sand, 0, 286);
    lv_obj_set_size(ui->screen_fishtank_cont_sand, 240, 34);
    lv_obj_set_scrollbar_mode(ui->screen_fishtank_cont_sand, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(ui->screen_fishtank_cont_sand, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(ui->screen_fishtank_cont_sand, LV_OBJ_FLAG_CHECKABLE);

    //Write style for screen_fishtank_cont_sand, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_fishtank_cont_sand, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_fishtank_cont_sand, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_fishtank_cont_sand, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_fishtank_cont_sand, lv_color_hex(0xD8B26E), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_fishtank_cont_sand, LV_GRAD_DIR_VER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui->screen_fishtank_cont_sand, lv_color_hex(0xB98F4F), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_main_stop(ui->screen_fishtank_cont_sand, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_stop(ui->screen_fishtank_cont_sand, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_fishtank_cont_sand, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_fishtank_cont_sand, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_fishtank_cont_sand, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_fishtank_cont_sand, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_fishtank_cont_sand, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of screen_fishtank.


    //Update current screen layout.
    lv_obj_update_layout(ui->screen_fishtank);

    //Init events for screen.
    events_init_screen_fishtank(ui);
}
