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

#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"
#include "pw.h"

static void screen_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        Debug_Init_FlagLabel();

        break;
    }
    default:
        break;
    }
}

void events_init_screen (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen, screen_event_handler, LV_EVENT_ALL, ui);
}

static void screen_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        //Debug_Init_FlagLabel();    //flag初始化
        create_gui();  //创建界面
        Debug_Update_FlagLabel();  //flag更新
        //lv_chart_set_point_count(guider_ui.screen_1_2_chart_1, 512);  //_1_2界面点数
        break;
    }
    default:
        break;
    }
}

static void screen_1_btn_3_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_RELEASED:
    {
        UpdateScreen(1);
        break;
    }
    default:
        break;
    }
}

static void screen_1_btn_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_PRESSED:
    {
        update_images(1);
        break;
    }
    default:
        break;
    }
}

static void screen_1_btn_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_PRESSED:
    {
        update_images(0);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_1 (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_1, screen_1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_1_btn_3, screen_1_btn_3_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_1_btn_2, screen_1_btn_2_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_1_btn_1, screen_1_btn_1_event_handler, LV_EVENT_ALL, ui);
}

static void screen_1_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        Debug_Update_FlagLabel();
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_LEFT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_2, guider_ui.screen_1_2_del, &guider_ui.screen_1_1_del, setup_scr_screen_1_2, LV_SCR_LOAD_ANIM_OVER_LEFT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_1; // 1界面标志位删除
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_2;  //2界面标志位置1
            break;
        }
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_5, guider_ui.screen_1_5_del, &guider_ui.screen_1_1_del, setup_scr_screen_1_5, LV_SCR_LOAD_ANIM_OVER_RIGHT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_1; // 1界面标志位删除
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_5;  //5界面标志位置1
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

static void screen_1_1_btn_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_RELEASED:
    {
        UpdateScreen(0);

        break;
    }
    default:
        break;
    }
}

void events_init_screen_1_1 (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_1_1, screen_1_1_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_1_1_btn_1, screen_1_1_btn_1_event_handler, LV_EVENT_ALL, ui);
}

static void screen_1_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        Debug_Update_FlagLabel();

        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_LEFT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_3, guider_ui.screen_1_3_del, &guider_ui.screen_1_2_del, setup_scr_screen_1_3, LV_SCR_LOAD_ANIM_OVER_LEFT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_2; // 2界面标志位删除
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_3;  // 3界面标志位置1
            break;
        }
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_1, guider_ui.screen_1_1_del, &guider_ui.screen_1_2_del, setup_scr_screen_1_1, LV_SCR_LOAD_ANIM_OVER_RIGHT, 600, 100, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_2; // 2界面标志位删除
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_1;  // 1界面标志位置1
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

static void screen_1_2_btn_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_RELEASED:
    {
        UpdateScreen(0);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_1_2 (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_1_2, screen_1_2_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_1_2_btn_1, screen_1_2_btn_1_event_handler, LV_EVENT_ALL, ui);
}

static void screen_1_3_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        Debug_Update_FlagLabel();
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_LEFT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_4, guider_ui.screen_1_4_del, &guider_ui.screen_1_3_del, setup_scr_screen_1_4, LV_SCR_LOAD_ANIM_OVER_LEFT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_3; // 3界面标志位置0
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_4;  // 4界面标志位置1
            break;
        }
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_2, guider_ui.screen_1_2_del, &guider_ui.screen_1_3_del, setup_scr_screen_1_2, LV_SCR_LOAD_ANIM_OVER_RIGHT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_3; // 3界面标志位置0
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_2;  // 2界面标志位置1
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

static void screen_1_3_btn_2_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_RELEASED:
    {
        UpdateScreen(0);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_1_3 (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_1_3, screen_1_3_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_1_3_btn_2, screen_1_3_btn_2_event_handler, LV_EVENT_ALL, ui);
}

static void screen_1_4_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        Debug_Update_FlagLabel();
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_LEFT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_5, guider_ui.screen_1_5_del, &guider_ui.screen_1_4_del, setup_scr_screen_1_5, LV_SCR_LOAD_ANIM_OVER_LEFT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_4; // 4界面标志位置0
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_5;  // 5界面标志位置1
            break;
        }
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_3, guider_ui.screen_1_3_del, &guider_ui.screen_1_4_del, setup_scr_screen_1_3, LV_SCR_LOAD_ANIM_OVER_RIGHT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_4; // 4界面标志位置0
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_3;  // 3界面标志位置1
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

static void screen_1_4_btn_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_RELEASED:
    {
        UpdateScreen(0);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_1_4 (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_1_4, screen_1_4_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_1_4_btn_1, screen_1_4_btn_1_event_handler, LV_EVENT_ALL, ui);
}

static void screen_1_5_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_SCREEN_LOADED:
    {
        Debug_Update_FlagLabel();
        break;
    }
    case LV_EVENT_GESTURE:
    {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        switch(dir) {
        case LV_DIR_LEFT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_1, guider_ui.screen_1_1_del, &guider_ui.screen_1_5_del, setup_scr_screen_1_1, LV_SCR_LOAD_ANIM_OVER_LEFT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_5; // 5界面标志位置0
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_1;  // 1界面标志位置1
            break;
        }
        case LV_DIR_RIGHT:
        {
            lv_indev_wait_release(lv_indev_get_act());
            ui_load_scr_animation(&guider_ui, &guider_ui.screen_1_4, guider_ui.screen_1_4_del, &guider_ui.screen_1_5_del, setup_scr_screen_1_4, LV_SCR_LOAD_ANIM_OVER_RIGHT, 200, 200, false, true);
            Screen_Update_Flags &= ~FLAG_UPDATE_SCR_1_5; // 5界面标志位置0
            Screen_Update_Flags |= FLAG_UPDATE_SCR_1_4;  // 4界面标志位置1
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

static void screen_1_5_btn_1_event_handler (lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    switch (code) {
    case LV_EVENT_RELEASED:
    {
        UpdateScreen(0);
        break;
    }
    default:
        break;
    }
}

void events_init_screen_1_5 (lv_ui *ui)
{
    lv_obj_add_event_cb(ui->screen_1_5, screen_1_5_event_handler, LV_EVENT_ALL, ui);
    lv_obj_add_event_cb(ui->screen_1_5_btn_1, screen_1_5_btn_1_event_handler, LV_EVENT_ALL, ui);
}


void events_init(lv_ui *ui)
{

}
