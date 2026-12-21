/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#include "events_init.h"
#include <stdio.h>
#include "lvgl.h"

#if LV_USE_GUIDER_SIMULATOR && LV_USE_FREEMASTER
#include "freemaster_client.h"
#endif

#include "../custom/custom.h"

static void screen_weather_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_weather_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 100, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_screen_weather (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_weather, screen_weather_event_handler, LV_EVENT_ALL, ui);
}

static void screen_photo_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_photo_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 100, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_screen_photo (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_photo, screen_photo_event_handler, LV_EVENT_ALL, ui);
}

static void screen_wifi_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_wifi_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 100, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void screen_wifi_connect_button_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        connect_wifi();
        break;
    }
    default:
        break;
    }
}

static void screen_wifi_cancel_button_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        lv_obj_add_flag(guider_ui.screen_wifi_form, LV_OBJ_FLAG_HIDDEN);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_wifi (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_wifi, screen_wifi_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_wifi_connect_button, screen_wifi_connect_button_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_wifi_cancel_button, screen_wifi_cancel_button_event_handler, LV_EVENT_ALL, ui);
}

static void screen_music_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_LEFT:
        {
            lv_indev_wait_release(lv_indev_active());
            int play_cont_x = lv_obj_get_x(guider_ui.screen_music_player);
            if(play_cont_x >=0) { //当前显示guider_ui.screen_music_player
                ui_animation(guider_ui.screen_music_player, 500, 0, lv_obj_get_x(guider_ui.screen_music_player), -240, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
                ui_animation(guider_ui.screen_music_player_list, 500, 0, lv_obj_get_x(guider_ui.screen_music_player_list), 0, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
                music_list_open();
            }
            break;
        }
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            int play_cont_x = lv_obj_get_x(guider_ui.screen_music_player);
            if(play_cont_x >=0) { //当前显示guider_ui.screen_music_player
                lv_indev_wait_release(lv_indev_active());
                ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_music_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 100, 200, true, false);
            } else {
                ui_animation(guider_ui.screen_music_player, 500, 0, lv_obj_get_x(guider_ui.screen_music_player), 0, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
                ui_animation(guider_ui.screen_music_player_list, 500, 0, lv_obj_get_x(guider_ui.screen_music_player_list), 240, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
            }
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void screen_music_imgbtn_pre_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        music_prev();
        break;
    }
    default:
        break;
    }
}

static void screen_music_imgbtn_next_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        music_next();
        break;
    }
    default:
        break;
    }
}

static void screen_music_imgbtn_play_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_VALUE_CHANGED:
    {
        music_play();
        break;
    }
    default:
        break;
    }
}

static void screen_music_imgbtn_list_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_animation(guider_ui.screen_music_player, 500, 0, lv_obj_get_x(guider_ui.screen_music_player), -240, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
        ui_animation(guider_ui.screen_music_player_list, 500, 0, lv_obj_get_x(guider_ui.screen_music_player_list), 0, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
        music_list_open();
        break;
    }
    default:
        break;
    }
}

static void screen_music_imgbtn_rnd_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_VALUE_CHANGED:
    {
        lv_obj_t * btn = lv_event_get_target(e);
        if(lv_obj_has_state(btn, LV_STATE_CHECKED))
        {
            music_random();
        }
        else
        {
            music_sequence();
        }
        break;
    }
    default:
        break;
    }
}

void events_init_screen_music (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_music, screen_music_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_music_imgbtn_pre, screen_music_imgbtn_pre_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_music_imgbtn_next, screen_music_imgbtn_next_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_music_imgbtn_play, screen_music_imgbtn_play_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_music_imgbtn_list, screen_music_imgbtn_list_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_music_imgbtn_rnd, screen_music_imgbtn_rnd_event_handler, LV_EVENT_ALL, ui);
}

static void screen_robot_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {

        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_robot_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 100, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_screen_robot (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_robot, screen_robot_event_handler, LV_EVENT_ALL, ui);
}

static void screen_radio_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_radio_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 100, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void screen_radio_imgbtn_playing_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_VALUE_CHANGED:
    {
        lv_obj_t * play_btn = lv_event_get_target(e);
        if(lv_obj_has_state(play_btn,LV_STATE_CHECKED)) {
            radio_toggle_play();
        } else {
            radio_toggle_play();
        }
        break;
    }
    default:
        break;
    }
}

static void screen_radio_imgbtn_next_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        radio_next();
        break;
    }
    default:
        break;
    }
}

static void screen_radio_imgbtn_pre_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        radio_prev();
        break;
    }
    default:
        break;
    }
}

void events_init_screen_radio (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_radio, screen_radio_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_radio_imgbtn_playing, screen_radio_imgbtn_playing_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_radio_imgbtn_next, screen_radio_imgbtn_next_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_radio_imgbtn_pre, screen_radio_imgbtn_pre_event_handler, LV_EVENT_ALL, ui);
}

static void screen_anim_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_anim_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 100, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_screen_anim (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_anim, screen_anim_event_handler, LV_EVENT_ALL, ui);
}

static void screen_home_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_lottie_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_anim, guider_ui.screen_anim_del, &guider_ui.screen_home_del, setup_scr_screen_anim, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_radio_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_radio, guider_ui.screen_radio_del, &guider_ui.screen_home_del, setup_scr_screen_radio, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, false, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_wifi_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_wifi, guider_ui.screen_wifi_del, &guider_ui.screen_home_del, setup_scr_screen_wifi, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_chatbot_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_robot, guider_ui.screen_robot_del, &guider_ui.screen_home_del, setup_scr_screen_robot, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_music_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_music, guider_ui.screen_music_del, &guider_ui.screen_home_del, setup_scr_screen_music, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_album_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_photo, guider_ui.screen_photo_del, &guider_ui.screen_home_del, setup_scr_screen_photo, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_game_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_game, guider_ui.screen_game_del, &guider_ui.screen_home_del, setup_scr_screen_game, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_weather_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_weather, guider_ui.screen_weather_del, &guider_ui.screen_home_del, setup_scr_screen_weather, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_camera_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_camera, guider_ui.screen_camera_del, &guider_ui.screen_home_del, setup_scr_screen_camera, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_fish_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_fishtank, guider_ui.screen_fishtank_del, &guider_ui.screen_home_del, setup_scr_screen_fishtank, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

static void screen_home_img_record_vol_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        ui_load_scr_animation(&guider_ui, &guider_ui.screen_record_vol, guider_ui.screen_record_vol_del, &guider_ui.screen_home_del, setup_scr_screen_record_vol, LV_SCR_LOAD_ANIM_OVER_LEFT, 500, 200, true, false);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_home (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_home, screen_home_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_lottie, screen_home_img_lottie_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_radio, screen_home_img_radio_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_wifi, screen_home_img_wifi_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_chatbot, screen_home_img_chatbot_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_music, screen_home_img_music_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_album, screen_home_img_album_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_game, screen_home_img_game_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_weather, screen_home_img_weather_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_camera, screen_home_img_camera_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_fish, screen_home_img_fish_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_home_img_record_vol, screen_home_img_record_vol_event_handler, LV_EVENT_ALL, ui);
}

static void screen_game_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_game_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 200, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_screen_game (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_game, screen_game_event_handler, LV_EVENT_ALL, ui);
}

static void screen_camera_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(guider_ui.screen_camera,UNLOAD);
        break;
    }
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(guider_ui.screen_camera,LOADED);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_LEFT:
        {
            lv_indev_wait_release(lv_indev_active());
            int x = lv_obj_get_x(guider_ui.screen_camera_cont_photo);
            if(x >=0) {
                ui_animation(guider_ui.screen_camera_cont_photo, 500, 0, lv_obj_get_x(guider_ui.screen_camera_cont_photo), -240, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
                ui_animation(guider_ui.screen_camera_cont_camera, 500, 0, lv_obj_get_x(guider_ui.screen_camera_cont_camera), 0, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
            }
            break;
        }
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            int x = lv_obj_get_x(guider_ui.screen_camera_cont_photo);
            if(x >=0) {
                lv_indev_wait_release(lv_indev_active());
                ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_camera_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 100, 200, true, false);
            } else {
                ui_animation(guider_ui.screen_camera_cont_photo, 500, 0, lv_obj_get_x(guider_ui.screen_camera_cont_photo), 0, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
                ui_animation(guider_ui.screen_camera_cont_camera, 500, 0, lv_obj_get_x(guider_ui.screen_camera_cont_camera), 240, &lv_anim_path_linear, 0, 0, 0, 0, (lv_anim_exec_xcb_t)lv_obj_set_x, NULL, NULL, NULL);
            }



            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_screen_camera (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_camera, screen_camera_event_handler, LV_EVENT_ALL, ui);
}

static void screen_fishtank_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        lv_point_t p = {0, 0};
        lv_indev_t *indev = lv_indev_active();
        if (indev != NULL) {
            lv_indev_get_point(indev, &p);
            fishtank_on_tap(p.x, p.y);
        }
        break;
    }
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_fishtank_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 500, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

void events_init_screen_fishtank (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_fishtank, screen_fishtank_event_handler, LV_EVENT_ALL, ui);
}

static void screen_record_vol_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_UNLOAD_START:
    {
        screen_load_execute(lv_screen_active(),UNLOAD);
        break;
    }
    case LV_EVENT_SCREEN_LOADED:
    {
        screen_load_execute(lv_screen_active(),LOADED);
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
        switch(dir) {
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_active());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_home, guider_ui.screen_home_del, &guider_ui.screen_record_vol_del, setup_scr_screen_home, LV_SCR_LOAD_ANIM_OVER_RIGHT, 200, 200, true, false);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        break;
    }
}

static void screen_record_vol_label_list_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        if(lv_obj_has_flag(guider_ui.screen_record_vol_list_records,LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_clear_flag(guider_ui.screen_record_vol_list_records,LV_OBJ_FLAG_HIDDEN);
            record_list();
        } else {
            lv_obj_add_flag(guider_ui.screen_record_vol_list_records,LV_OBJ_FLAG_HIDDEN);
        }

        break;
    }
    default:
        break;
    }
}

static void screen_record_vol_btn_record_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_VALUE_CHANGED:
    {
        lv_obj_t * btn = lv_event_get_target(e);
        if(lv_obj_has_state(btn, LV_STATE_CHECKED))
        {
            volume_recording();
        }
        else
        {
            volume_stop();
        }
        break;
    }
    default:
        break;
    }
}

static void screen_record_vol_btn_acc_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        volume_acc();
        break;
    }
    default:
        break;
    }
}

static void screen_record_vol_btn_dec_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_CLICKED:
    {
        volume_dec();
        break;
    }
    default:
        break;
    }
}

void events_init_screen_record_vol (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_record_vol, screen_record_vol_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_record_vol_label_list, screen_record_vol_label_list_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_record_vol_btn_record, screen_record_vol_btn_record_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_record_vol_btn_acc, screen_record_vol_btn_acc_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_record_vol_btn_dec, screen_record_vol_btn_dec_event_handler, LV_EVENT_ALL, ui);
}


void events_init(lv_ui *ui)
{

}
