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
#include "custom.h"



void setup_scr_screen_1_3(lv_ui *ui)
{
    //Write codes screen_1_3
    ui->screen_1_3 = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen_1_3, 800, 480);
    lv_obj_set_scrollbar_mode(ui->screen_1_3, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_1_3, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_cont_1
    ui->screen_1_3_cont_1 = lv_obj_create(ui->screen_1_3);
    lv_obj_set_pos(ui->screen_1_3_cont_1, 0, 0);
    lv_obj_set_size(ui->screen_1_3_cont_1, 800, 480);
    lv_obj_set_scrollbar_mode(ui->screen_1_3_cont_1, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_1_3_cont_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_cont_1, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(ui->screen_1_3_cont_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui->screen_1_3_cont_1, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(ui->screen_1_3_cont_1, LV_BORDER_SIDE_FULL, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_cont_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_cont_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_cont_1, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_cont_1, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_cont_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_cont_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_cont_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_cont_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_cont_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_2
    ui->screen_1_3_btn_2 = lv_btn_create(ui->screen_1_3_cont_1);
    ui->screen_1_3_btn_2_label = lv_label_create(ui->screen_1_3_btn_2);
    lv_label_set_text(ui->screen_1_3_btn_2_label, "返回");
    lv_label_set_long_mode(ui->screen_1_3_btn_2_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_2_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_2, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_2_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_2, -2, 0);
    lv_obj_set_size(ui->screen_1_3_btn_2, 103, 46);

    //Write style for screen_1_3_btn_2, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_2, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_2, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_2, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_2, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_2, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_2, &lv_font_SourceHanSerifSC_Regular_28, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_2, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_2, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_3
    ui->screen_1_3_btn_3 = lv_btn_create(ui->screen_1_3_cont_1);
    ui->screen_1_3_btn_3_label = lv_label_create(ui->screen_1_3_btn_3);
    lv_label_set_text(ui->screen_1_3_btn_3_label, "确认");
    lv_label_set_long_mode(ui->screen_1_3_btn_3_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_3_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_3, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_3_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_3, 692, 0);
    lv_obj_set_size(ui->screen_1_3_btn_3, 103, 46);

    //Write style for screen_1_3_btn_3, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_3, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_3, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_3, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_3, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_3, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_3, &lv_font_SourceHanSerifSC_Regular_28, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_3, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_3, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_1
    ui->screen_1_3_label_1 = lv_label_create(ui->screen_1_3);
    lv_label_set_text(ui->screen_1_3_label_1, "AD9959\n");
    lv_label_set_long_mode(ui->screen_1_3_label_1, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_1, 350, 12);
    lv_obj_set_size(ui->screen_1_3_label_1, 100, 32);

    //Write style for screen_1_3_label_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_1, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_1, &lv_font_Antonio_Regular_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_1, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_tabview_1
    ui->screen_1_3_tabview_1 = lv_tabview_create(ui->screen_1_3, LV_DIR_LEFT, 100);
    lv_obj_set_pos(ui->screen_1_3_tabview_1, 0, 51);
    lv_obj_set_size(ui->screen_1_3_tabview_1, 798, 424);
    lv_obj_set_scrollbar_mode(ui->screen_1_3_tabview_1, LV_SCROLLBAR_MODE_OFF);

    //Write style for screen_1_3_tabview_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_tabview_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_tabview_1, lv_color_hex(0xeaeff3), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_tabview_1, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_tabview_1, lv_color_hex(0x4d4d4d), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_tabview_1, &lv_font_SourceHanSerifSC_Regular_17, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_tabview_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_tabview_1, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_tabview_1, 16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_tabview_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_tabview_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_tabview_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_1_3_tabview_1_extra_btnm_main_default
    static lv_style_t style_screen_1_3_tabview_1_extra_btnm_main_default;
    ui_init_style(&style_screen_1_3_tabview_1_extra_btnm_main_default);

    lv_style_set_bg_opa(&style_screen_1_3_tabview_1_extra_btnm_main_default, 255);
    lv_style_set_bg_color(&style_screen_1_3_tabview_1_extra_btnm_main_default, lv_color_hex(0xffffff));
    lv_style_set_bg_grad_dir(&style_screen_1_3_tabview_1_extra_btnm_main_default, LV_GRAD_DIR_NONE);
    lv_style_set_border_width(&style_screen_1_3_tabview_1_extra_btnm_main_default, 0);
    lv_style_set_radius(&style_screen_1_3_tabview_1_extra_btnm_main_default, 0);
    lv_obj_add_style(lv_tabview_get_tab_btns(ui->screen_1_3_tabview_1), &style_screen_1_3_tabview_1_extra_btnm_main_default, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_DEFAULT for &style_screen_1_3_tabview_1_extra_btnm_items_default
    static lv_style_t style_screen_1_3_tabview_1_extra_btnm_items_default;
    ui_init_style(&style_screen_1_3_tabview_1_extra_btnm_items_default);

    lv_style_set_text_color(&style_screen_1_3_tabview_1_extra_btnm_items_default, lv_color_hex(0x4d4d4d));
    lv_style_set_text_font(&style_screen_1_3_tabview_1_extra_btnm_items_default, &lv_font_zw_KeLaiYinLanDeYeWan_16);
    lv_style_set_text_opa(&style_screen_1_3_tabview_1_extra_btnm_items_default, 255);
    lv_obj_add_style(lv_tabview_get_tab_btns(ui->screen_1_3_tabview_1), &style_screen_1_3_tabview_1_extra_btnm_items_default, LV_PART_ITEMS|LV_STATE_DEFAULT);

    //Write style state: LV_STATE_CHECKED for &style_screen_1_3_tabview_1_extra_btnm_items_checked
    static lv_style_t style_screen_1_3_tabview_1_extra_btnm_items_checked;
    ui_init_style(&style_screen_1_3_tabview_1_extra_btnm_items_checked);

    lv_style_set_text_color(&style_screen_1_3_tabview_1_extra_btnm_items_checked, lv_color_hex(0x2195f6));
    lv_style_set_text_font(&style_screen_1_3_tabview_1_extra_btnm_items_checked, &lv_font_SourceHanSerifSC_Regular_23);
    lv_style_set_text_opa(&style_screen_1_3_tabview_1_extra_btnm_items_checked, 255);
    lv_style_set_border_width(&style_screen_1_3_tabview_1_extra_btnm_items_checked, 4);
    lv_style_set_border_opa(&style_screen_1_3_tabview_1_extra_btnm_items_checked, 255);
    lv_style_set_border_color(&style_screen_1_3_tabview_1_extra_btnm_items_checked, lv_color_hex(0x2195f6));
    lv_style_set_border_side(&style_screen_1_3_tabview_1_extra_btnm_items_checked, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_radius(&style_screen_1_3_tabview_1_extra_btnm_items_checked, 0);
    lv_style_set_bg_opa(&style_screen_1_3_tabview_1_extra_btnm_items_checked, 60);
    lv_style_set_bg_color(&style_screen_1_3_tabview_1_extra_btnm_items_checked, lv_color_hex(0x2195f6));
    lv_style_set_bg_grad_dir(&style_screen_1_3_tabview_1_extra_btnm_items_checked, LV_GRAD_DIR_NONE);
    lv_obj_add_style(lv_tabview_get_tab_btns(ui->screen_1_3_tabview_1), &style_screen_1_3_tabview_1_extra_btnm_items_checked, LV_PART_ITEMS|LV_STATE_CHECKED);

    //Write codes 扫频
    ui->screen_1_3_tabview_1_tab_1 = lv_tabview_add_tab(ui->screen_1_3_tabview_1,"扫频");
    lv_obj_t * screen_1_3_tabview_1_tab_1_label = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(screen_1_3_tabview_1_tab_1_label, "");

    //Write codes screen_1_3_btn_55
    ui->screen_1_3_btn_55 = lv_btn_create(ui->screen_1_3_tabview_1_tab_1);
    ui->screen_1_3_btn_55_label = lv_label_create(ui->screen_1_3_btn_55);
    lv_label_set_text(ui->screen_1_3_btn_55_label, " " LV_SYMBOL_MINUS " ");
    lv_label_set_long_mode(ui->screen_1_3_btn_55_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_55_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_55, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_55_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_55, 535, 281);
    lv_obj_set_size(ui->screen_1_3_btn_55, 60, 40);

    //Write style for screen_1_3_btn_55, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_55, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_55, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_55, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_55, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_55, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_55, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_55, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_55, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_53
    ui->screen_1_3_label_53 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_53, "k Hz\n");
    lv_label_set_long_mode(ui->screen_1_3_label_53, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_53, 420, 284);
    lv_obj_set_size(ui->screen_1_3_label_53, 74, 35);

    //Write style for screen_1_3_label_53, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_53, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_53, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_53, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_53, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_53, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_ta_26
    ui->screen_1_3_ta_26 = lv_textarea_create(ui->screen_1_3_tabview_1_tab_1);
    lv_textarea_set_text(ui->screen_1_3_ta_26, "  110000");
    lv_textarea_set_placeholder_text(ui->screen_1_3_ta_26, "");
    lv_textarea_set_password_bullet(ui->screen_1_3_ta_26, "*");
    lv_textarea_set_password_mode(ui->screen_1_3_ta_26, false);
    lv_textarea_set_one_line(ui->screen_1_3_ta_26, true);
    lv_textarea_set_accepted_chars(ui->screen_1_3_ta_26, "");
    lv_textarea_set_max_length(ui->screen_1_3_ta_26, 32);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_1_3_ta_26, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_1_3_ta_26, 222, 280);
    lv_obj_set_size(ui->screen_1_3_ta_26, 147, 48);

    //Write style for screen_1_3_ta_26, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_1_3_ta_26, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_ta_26, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_ta_26, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_ta_26, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_ta_26, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_ta_26, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_ta_26, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_ta_26, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_ta_26, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_ta_26, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui->screen_1_3_ta_26, lv_color_hex(0xb6bcc0), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui->screen_1_3_ta_26, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui->screen_1_3_ta_26, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui->screen_1_3_ta_26, 9, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui->screen_1_3_ta_26, 3, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_ta_26, 7, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_ta_26, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_ta_26, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_ta_26, 11, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_1_3_ta_26, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_ta_26, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_ta_26, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_ta_26, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_ta_26, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_54
    ui->screen_1_3_btn_54 = lv_btn_create(ui->screen_1_3_tabview_1_tab_1);
    ui->screen_1_3_btn_54_label = lv_label_create(ui->screen_1_3_btn_54);
    lv_label_set_text(ui->screen_1_3_btn_54_label, " " LV_SYMBOL_PLUS " ");
    lv_label_set_long_mode(ui->screen_1_3_btn_54_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_54_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_54, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_54_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_54, 143, 287);
    lv_obj_set_size(ui->screen_1_3_btn_54, 60, 40);

    //Write style for screen_1_3_btn_54, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_54, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_54, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_54, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_54, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_54, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_54, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_54, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_54, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_52
    ui->screen_1_3_label_52 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_52, "起始频率\n");
    lv_label_set_long_mode(ui->screen_1_3_label_52, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_52, -4, 285);
    lv_obj_set_size(ui->screen_1_3_label_52, 125, 34);

    //Write style for screen_1_3_label_52, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_52, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_52, &lv_font_SourceHanSerifSC_Regular_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_52, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_52, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_52, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_54
    ui->screen_1_3_label_54 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_54, "终止频率\n");
    lv_label_set_long_mode(ui->screen_1_3_label_54, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_54, -8, 349);
    lv_obj_set_size(ui->screen_1_3_label_54, 125, 34);

    //Write style for screen_1_3_label_54, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_54, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_54, &lv_font_SourceHanSerifSC_Regular_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_54, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_54, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_54, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_57
    ui->screen_1_3_btn_57 = lv_btn_create(ui->screen_1_3_tabview_1_tab_1);
    ui->screen_1_3_btn_57_label = lv_label_create(ui->screen_1_3_btn_57);
    lv_label_set_text(ui->screen_1_3_btn_57_label, "\n " LV_SYMBOL_MINUS " \n");
    lv_label_set_long_mode(ui->screen_1_3_btn_57_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_57_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_57, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_57_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_57, 535, 344);
    lv_obj_set_size(ui->screen_1_3_btn_57, 60, 40);

    //Write style for screen_1_3_btn_57, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_57, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_57, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_57, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_57, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_57, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_57, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_57, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_57, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_55
    ui->screen_1_3_label_55 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_55, "k Hz\n");
    lv_label_set_long_mode(ui->screen_1_3_label_55, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_55, 420, 347);
    lv_obj_set_size(ui->screen_1_3_label_55, 73, 35);

    //Write style for screen_1_3_label_55, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_55, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_55, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_55, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_55, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_55, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_56
    ui->screen_1_3_btn_56 = lv_btn_create(ui->screen_1_3_tabview_1_tab_1);
    ui->screen_1_3_btn_56_label = lv_label_create(ui->screen_1_3_btn_56);
    lv_label_set_text(ui->screen_1_3_btn_56_label, " " LV_SYMBOL_PLUS " ");
    lv_label_set_long_mode(ui->screen_1_3_btn_56_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_56_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_56, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_56_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_56, 143, 352);
    lv_obj_set_size(ui->screen_1_3_btn_56, 60, 40);

    //Write style for screen_1_3_btn_56, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_56, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_56, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_56, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_56, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_56, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_56, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_56, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_56, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_ta_27
    ui->screen_1_3_ta_27 = lv_textarea_create(ui->screen_1_3_tabview_1_tab_1);
    lv_textarea_set_text(ui->screen_1_3_ta_27, "  130000");
    lv_textarea_set_placeholder_text(ui->screen_1_3_ta_27, "");
    lv_textarea_set_password_bullet(ui->screen_1_3_ta_27, "*");
    lv_textarea_set_password_mode(ui->screen_1_3_ta_27, false);
    lv_textarea_set_one_line(ui->screen_1_3_ta_27, true);
    lv_textarea_set_accepted_chars(ui->screen_1_3_ta_27, "");
    lv_textarea_set_max_length(ui->screen_1_3_ta_27, 32);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_1_3_ta_27, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_1_3_ta_27, 221, 342);
    lv_obj_set_size(ui->screen_1_3_ta_27, 150, 48);

    //Write style for screen_1_3_ta_27, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_1_3_ta_27, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_ta_27, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_ta_27, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_ta_27, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_ta_27, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_ta_27, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_ta_27, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_ta_27, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_ta_27, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_ta_27, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui->screen_1_3_ta_27, lv_color_hex(0xb6bcc0), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui->screen_1_3_ta_27, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui->screen_1_3_ta_27, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui->screen_1_3_ta_27, 9, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui->screen_1_3_ta_27, 3, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_ta_27, 7, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_ta_27, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_ta_27, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_ta_27, 11, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_1_3_ta_27, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_ta_27, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_ta_27, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_ta_27, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_ta_27, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_59
    ui->screen_1_3_btn_59 = lv_btn_create(ui->screen_1_3_tabview_1_tab_1);
    ui->screen_1_3_btn_59_label = lv_label_create(ui->screen_1_3_btn_59);
    lv_label_set_text(ui->screen_1_3_btn_59_label, "\n " LV_SYMBOL_MINUS " \n");
    lv_label_set_long_mode(ui->screen_1_3_btn_59_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_59_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_59, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_59_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_59, 535, 214);
    lv_obj_set_size(ui->screen_1_3_btn_59, 60, 40);

    //Write style for screen_1_3_btn_59, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_59, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_59, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_59, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_59, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_59, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_59, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_59, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_59, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_57
    ui->screen_1_3_label_57 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_57, "s\n\n");
    lv_label_set_long_mode(ui->screen_1_3_label_57, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_57, 418, 218);
    lv_obj_set_size(ui->screen_1_3_label_57, 73, 35);

    //Write style for screen_1_3_label_57, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_57, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_57, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_57, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_57, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_57, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_ta_28
    ui->screen_1_3_ta_28 = lv_textarea_create(ui->screen_1_3_tabview_1_tab_1);
    lv_textarea_set_text(ui->screen_1_3_ta_28, "  1");
    lv_textarea_set_placeholder_text(ui->screen_1_3_ta_28, "");
    lv_textarea_set_password_bullet(ui->screen_1_3_ta_28, "*");
    lv_textarea_set_password_mode(ui->screen_1_3_ta_28, false);
    lv_textarea_set_one_line(ui->screen_1_3_ta_28, true);
    lv_textarea_set_accepted_chars(ui->screen_1_3_ta_28, "");
    lv_textarea_set_max_length(ui->screen_1_3_ta_28, 32);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_1_3_ta_28, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_1_3_ta_28, 236, 211);
    lv_obj_set_size(ui->screen_1_3_ta_28, 120, 48);

    //Write style for screen_1_3_ta_28, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_1_3_ta_28, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_ta_28, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_ta_28, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_ta_28, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_ta_28, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_ta_28, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_ta_28, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_ta_28, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_ta_28, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_ta_28, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui->screen_1_3_ta_28, lv_color_hex(0xb6bcc0), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui->screen_1_3_ta_28, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui->screen_1_3_ta_28, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui->screen_1_3_ta_28, 9, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui->screen_1_3_ta_28, 3, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_ta_28, 7, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_ta_28, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_ta_28, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_ta_28, 11, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_1_3_ta_28, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_ta_28, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_ta_28, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_ta_28, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_ta_28, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_58
    ui->screen_1_3_btn_58 = lv_btn_create(ui->screen_1_3_tabview_1_tab_1);
    ui->screen_1_3_btn_58_label = lv_label_create(ui->screen_1_3_btn_58);
    lv_label_set_text(ui->screen_1_3_btn_58_label, " " LV_SYMBOL_PLUS " ");
    lv_label_set_long_mode(ui->screen_1_3_btn_58_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_58_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_58, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_58_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_58, 142, 213);
    lv_obj_set_size(ui->screen_1_3_btn_58, 60, 40);

    //Write style for screen_1_3_btn_58, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_58, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_58, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_58, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_58, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_58, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_58, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_58, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_58, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_56
    ui->screen_1_3_label_56 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_56, "时间");
    lv_label_set_long_mode(ui->screen_1_3_label_56, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_56, 10, 215);
    lv_obj_set_size(ui->screen_1_3_label_56, 101, 36);

    //Write style for screen_1_3_label_56, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_56, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_56, &lv_font_SourceHanSerifSC_Regular_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_56, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_56, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_56, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_58
    ui->screen_1_3_label_58 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_58, "幅值");
    lv_label_set_long_mode(ui->screen_1_3_label_58, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_58, 9, 143);
    lv_obj_set_size(ui->screen_1_3_label_58, 101, 36);

    //Write style for screen_1_3_label_58, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_58, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_58, &lv_font_SourceHanSerifSC_Regular_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_58, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_58, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_58, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_60
    ui->screen_1_3_btn_60 = lv_btn_create(ui->screen_1_3_tabview_1_tab_1);
    ui->screen_1_3_btn_60_label = lv_label_create(ui->screen_1_3_btn_60);
    lv_label_set_text(ui->screen_1_3_btn_60_label, " " LV_SYMBOL_PLUS " ");
    lv_label_set_long_mode(ui->screen_1_3_btn_60_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_60_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_60, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_60_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_60, 142, 143);
    lv_obj_set_size(ui->screen_1_3_btn_60, 60, 40);

    //Write style for screen_1_3_btn_60, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_60, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_60, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_60, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_60, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_60, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_60, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_60, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_60, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_ta_29
    ui->screen_1_3_ta_29 = lv_textarea_create(ui->screen_1_3_tabview_1_tab_1);
    lv_textarea_set_text(ui->screen_1_3_ta_29, "  100");
    lv_textarea_set_placeholder_text(ui->screen_1_3_ta_29, "");
    lv_textarea_set_password_bullet(ui->screen_1_3_ta_29, "*");
    lv_textarea_set_password_mode(ui->screen_1_3_ta_29, false);
    lv_textarea_set_one_line(ui->screen_1_3_ta_29, true);
    lv_textarea_set_accepted_chars(ui->screen_1_3_ta_29, "");
    lv_textarea_set_max_length(ui->screen_1_3_ta_29, 32);
#if LV_USE_KEYBOARD != 0 || LV_USE_ZH_KEYBOARD != 0
    lv_obj_add_event_cb(ui->screen_1_3_ta_29, ta_event_cb, LV_EVENT_ALL, ui->g_kb_top_layer);
#endif
    lv_obj_set_pos(ui->screen_1_3_ta_29, 236, 138);
    lv_obj_set_size(ui->screen_1_3_ta_29, 120, 48);

    //Write style for screen_1_3_ta_29, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_text_color(ui->screen_1_3_ta_29, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_ta_29, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_ta_29, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_ta_29, 2, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_ta_29, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_ta_29, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_ta_29, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_ta_29, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_ta_29, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_ta_29, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_color(ui->screen_1_3_ta_29, lv_color_hex(0xb6bcc0), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_opa(ui->screen_1_3_ta_29, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_spread(ui->screen_1_3_ta_29, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_x(ui->screen_1_3_ta_29, 9, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_ofs_y(ui->screen_1_3_ta_29, 3, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_ta_29, 7, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_ta_29, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_ta_29, 4, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_ta_29, 11, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write style for screen_1_3_ta_29, Part: LV_PART_SCROLLBAR, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_ta_29, 255, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_ta_29, lv_color_hex(0x2195f6), LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_ta_29, LV_GRAD_DIR_NONE, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_ta_29, 0, LV_PART_SCROLLBAR|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_59
    ui->screen_1_3_label_59 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_59, "mVpp\n\n\n");
    lv_label_set_long_mode(ui->screen_1_3_label_59, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_59, 407, 146);
    lv_obj_set_size(ui->screen_1_3_label_59, 99, 35);

    //Write style for screen_1_3_label_59, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_59, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_59, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_59, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_59, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_59, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_btn_61
    ui->screen_1_3_btn_61 = lv_btn_create(ui->screen_1_3_tabview_1_tab_1);
    ui->screen_1_3_btn_61_label = lv_label_create(ui->screen_1_3_btn_61);
    lv_label_set_text(ui->screen_1_3_btn_61_label, "\n " LV_SYMBOL_MINUS " \n");
    lv_label_set_long_mode(ui->screen_1_3_btn_61_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(ui->screen_1_3_btn_61_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_pad_all(ui->screen_1_3_btn_61, 0, LV_STATE_DEFAULT);
    lv_obj_set_width(ui->screen_1_3_btn_61_label, LV_PCT(100));
    lv_obj_set_pos(ui->screen_1_3_btn_61, 535, 142);
    lv_obj_set_size(ui->screen_1_3_btn_61, 60, 40);

    //Write style for screen_1_3_btn_61, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(ui->screen_1_3_btn_61, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui->screen_1_3_btn_61, lv_color_hex(0x2195f6), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui->screen_1_3_btn_61, LV_GRAD_DIR_NONE, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui->screen_1_3_btn_61, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_btn_61, 5, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_btn_61, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_btn_61, lv_color_hex(0xffffff), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_btn_61, &lv_font_montserratMedium_16, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_btn_61, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_btn_61, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_fre_num
    ui->screen_1_3_label_fre_num = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_fre_num, "00.0\n\n\n\n");
    lv_label_set_long_mode(ui->screen_1_3_label_fre_num, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_fre_num, 222, 29);
    lv_obj_set_size(ui->screen_1_3_label_fre_num, 124, 29);

    //Write style for screen_1_3_label_fre_num, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_fre_num, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_fre_num, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_fre_num, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_fre_num, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_fre_num, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_fre
    ui->screen_1_3_label_fre = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_fre, "实时频率");
    lv_label_set_long_mode(ui->screen_1_3_label_fre, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_fre, 81, 27);
    lv_obj_set_size(ui->screen_1_3_label_fre, 153, 36);

    //Write style for screen_1_3_label_fre, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_fre, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_fre, &lv_font_SourceHanSerifSC_Regular_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_fre, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_fre, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_fre, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_label_60
    ui->screen_1_3_label_60 = lv_label_create(ui->screen_1_3_tabview_1_tab_1);
    lv_label_set_text(ui->screen_1_3_label_60, "M\n\n\n\n");
    lv_label_set_long_mode(ui->screen_1_3_label_60, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(ui->screen_1_3_label_60, 324, 29);
    lv_obj_set_size(ui->screen_1_3_label_60, 38, 28);

    //Write style for screen_1_3_label_60, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui->screen_1_3_label_60, lv_color_hex(0x000000), LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui->screen_1_3_label_60, &lv_font_montserratMedium_30, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(ui->screen_1_3_label_60, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(ui->screen_1_3_label_60, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(ui->screen_1_3_label_60, 0, LV_PART_MAIN|LV_STATE_DEFAULT);

    //Write codes screen_1_3_img_1
    ui->screen_1_3_img_1 = lv_img_create(ui->screen_1_3);
    lv_obj_add_flag(ui->screen_1_3_img_1, LV_OBJ_FLAG_CLICKABLE);
    lv_img_set_src(ui->screen_1_3_img_1, &_DIAN_SAI_loge_alpha_130x86);
    lv_img_set_pivot(ui->screen_1_3_img_1, 50,50);
    lv_img_set_angle(ui->screen_1_3_img_1, 0);
    lv_obj_set_pos(ui->screen_1_3_img_1, 668, 55);
    lv_obj_set_size(ui->screen_1_3_img_1, 130, 86);

    //Write style for screen_1_3_img_1, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_img_recolor_opa(ui->screen_1_3_img_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_img_opa(ui->screen_1_3_img_1, 255, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui->screen_1_3_img_1, 0, LV_PART_MAIN|LV_STATE_DEFAULT);
    lv_obj_set_style_clip_corner(ui->screen_1_3_img_1, true, LV_PART_MAIN|LV_STATE_DEFAULT);

    //The custom code of screen_1_3.


    //Update current screen layout.
    lv_obj_update_layout(ui->screen_1_3);

    //Init events for screen.
    events_init_screen_1_3(ui);
}
