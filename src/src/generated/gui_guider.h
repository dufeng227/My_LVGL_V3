/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#ifndef GUI_GUIDER_H
#define GUI_GUIDER_H
#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

typedef struct
{
  
	lv_obj_t *screen;
	bool screen_del;
	lv_obj_t *screen_cont_2;
	lv_obj_t *screen_bar_1;
	lv_obj_t *screen_label_1;
	lv_obj_t *screen_img_1;
	lv_obj_t *screen_1;
	bool screen_1_del;
	lv_obj_t *screen_1_cont_2;
	lv_obj_t *screen_1_cont_1;
	lv_obj_t *screen_1_img_label;
	lv_obj_t *screen_1_img_4;
	lv_obj_t *screen_1_img_3;
	lv_obj_t *screen_1_img_2;
	lv_obj_t *screen_1_img_1;
	lv_obj_t *screen_1_img_5;
	lv_obj_t *screen_1_btn_3;
	lv_obj_t *screen_1_btn_3_label;
	lv_obj_t *screen_1_btn_2;
	lv_obj_t *screen_1_btn_2_label;
	lv_obj_t *screen_1_btn_1;
	lv_obj_t *screen_1_btn_1_label;
	lv_obj_t *screen_1_1;
	bool screen_1_1_del;
	lv_obj_t *screen_1_1_cont_1;
	lv_obj_t *screen_1_1_ta_1;
	lv_obj_t *screen_1_1_btn_3;
	lv_obj_t *screen_1_1_btn_3_label;
	lv_obj_t *screen_1_1_label_3;
	lv_obj_t *screen_1_1_btn_2;
	lv_obj_t *screen_1_1_btn_2_label;
	lv_obj_t *screen_1_1_label_2;
	lv_obj_t *screen_1_1_btn_1;
	lv_obj_t *screen_1_1_btn_1_label;
	lv_obj_t *screen_1_1_label_4;
	lv_obj_t *screen_1_1_ta_2;
	lv_obj_t *screen_1_1_btn_4;
	lv_obj_t *screen_1_1_btn_4_label;
	lv_obj_t *screen_1_1_btn_5;
	lv_obj_t *screen_1_1_btn_5_label;
	lv_obj_t *screen_1_1_btn_6;
	lv_obj_t *screen_1_1_btn_6_label;
	lv_obj_t *screen_1_1_btn_7;
	lv_obj_t *screen_1_1_btn_7_label;
	lv_obj_t *screen_1_1_ta_3;
	lv_obj_t *screen_1_1_btn_8;
	lv_obj_t *screen_1_1_btn_8_label;
	lv_obj_t *screen_1_1_ddlist_1;
	lv_obj_t *screen_1_1_ddlist_2;
	lv_obj_t *screen_1_2;
	bool screen_1_2_del;
	lv_obj_t *screen_1_2_cont_1;
	lv_obj_t *screen_1_2_chart_2;
	lv_chart_series_t *screen_1_2_chart_2_0;
	lv_obj_t *screen_1_2_chart_1;
	lv_chart_series_t *screen_1_2_chart_1_0;
	lv_obj_t *screen_1_2_btn_1;
	lv_obj_t *screen_1_2_btn_1_label;
	lv_obj_t *screen_1_2_cont_2;
	lv_obj_t *screen_1_2_label_9;
	lv_obj_t *screen_1_2_label_10;
	lv_obj_t *screen_1_2_label_8;
	lv_obj_t *screen_1_2_label_7;
	lv_obj_t *screen_1_2_label_6;
	lv_obj_t *screen_1_2_cont_3;
	lv_obj_t *screen_1_2_label_15;
	lv_obj_t *screen_1_2_label_14;
	lv_obj_t *screen_1_2_label_13;
	lv_obj_t *screen_1_2_label_12;
	lv_obj_t *screen_1_2_label_11;
	lv_obj_t *screen_1_3;
	bool screen_1_3_del;
	lv_obj_t *screen_1_3_cont_1;
	lv_obj_t *screen_1_3_btn_2;
	lv_obj_t *screen_1_3_btn_2_label;
	lv_obj_t *screen_1_3_btn_3;
	lv_obj_t *screen_1_3_btn_3_label;
	lv_obj_t *screen_1_3_label_1;
	lv_obj_t *screen_1_3_tabview_1;
	lv_obj_t *screen_1_3_tabview_1_tab_1;
	lv_obj_t *screen_1_3_btn_55;
	lv_obj_t *screen_1_3_btn_55_label;
	lv_obj_t *screen_1_3_label_53;
	lv_obj_t *screen_1_3_ta_26;
	lv_obj_t *screen_1_3_btn_54;
	lv_obj_t *screen_1_3_btn_54_label;
	lv_obj_t *screen_1_3_label_52;
	lv_obj_t *screen_1_3_label_54;
	lv_obj_t *screen_1_3_btn_57;
	lv_obj_t *screen_1_3_btn_57_label;
	lv_obj_t *screen_1_3_label_55;
	lv_obj_t *screen_1_3_btn_56;
	lv_obj_t *screen_1_3_btn_56_label;
	lv_obj_t *screen_1_3_ta_27;
	lv_obj_t *screen_1_3_btn_59;
	lv_obj_t *screen_1_3_btn_59_label;
	lv_obj_t *screen_1_3_label_57;
	lv_obj_t *screen_1_3_ta_28;
	lv_obj_t *screen_1_3_btn_58;
	lv_obj_t *screen_1_3_btn_58_label;
	lv_obj_t *screen_1_3_label_56;
	lv_obj_t *screen_1_3_label_58;
	lv_obj_t *screen_1_3_btn_60;
	lv_obj_t *screen_1_3_btn_60_label;
	lv_obj_t *screen_1_3_ta_29;
	lv_obj_t *screen_1_3_label_59;
	lv_obj_t *screen_1_3_btn_61;
	lv_obj_t *screen_1_3_btn_61_label;
	lv_obj_t *screen_1_3_label_fre_num;
	lv_obj_t *screen_1_3_label_fre;
	lv_obj_t *screen_1_3_label_60;
	lv_obj_t *screen_1_3_img_1;
	lv_obj_t *screen_1_4;
	bool screen_1_4_del;
	lv_obj_t *screen_1_4_cont_1;
	lv_obj_t *screen_1_4_tabview_1;
	lv_obj_t *screen_1_4_tabview_1_tab_1;
	lv_obj_t *screen_1_4_tabview_1_tab_2;
	lv_obj_t *screen_1_4_tabview_1_tab_3;
	lv_obj_t *screen_1_4_tabview_1_tab_4;
	lv_obj_t *screen_1_4_tabview_1_tab_5;
	lv_obj_t *screen_1_4_label_1;
	lv_obj_t *screen_1_4_label_2;
	lv_obj_t *screen_1_4_label_3;
	lv_obj_t *screen_1_4_label_4;
	lv_obj_t *screen_1_4_label_5;
	lv_obj_t *screen_1_4_label_6;
	lv_obj_t *screen_1_4_btn_3;
	lv_obj_t *screen_1_4_btn_3_label;
	lv_obj_t *screen_1_4_btn_4;
	lv_obj_t *screen_1_4_btn_4_label;
	lv_obj_t *screen_1_4_btn_5;
	lv_obj_t *screen_1_4_btn_5_label;
	lv_obj_t *screen_1_4_btn_8;
	lv_obj_t *screen_1_4_btn_8_label;
	lv_obj_t *screen_1_4_ta_1;
	lv_obj_t *screen_1_4_ta_2;
	lv_obj_t *screen_1_4_btn_6;
	lv_obj_t *screen_1_4_btn_6_label;
	lv_obj_t *screen_1_4_ta_3;
	lv_obj_t *screen_1_4_btn_7;
	lv_obj_t *screen_1_4_btn_7_label;
	lv_obj_t *screen_1_4_btn_14;
	lv_obj_t *screen_1_4_btn_14_label;
	lv_obj_t *screen_1_4_btn_13;
	lv_obj_t *screen_1_4_btn_13_label;
	lv_obj_t *screen_1_4_btn_12;
	lv_obj_t *screen_1_4_btn_12_label;
	lv_obj_t *screen_1_4_label_12;
	lv_obj_t *screen_1_4_label_11;
	lv_obj_t *screen_1_4_label_10;
	lv_obj_t *screen_1_4_ta_6;
	lv_obj_t *screen_1_4_ta_5;
	lv_obj_t *screen_1_4_ta_4;
	lv_obj_t *screen_1_4_btn_11;
	lv_obj_t *screen_1_4_btn_11_label;
	lv_obj_t *screen_1_4_btn_10;
	lv_obj_t *screen_1_4_btn_10_label;
	lv_obj_t *screen_1_4_btn_9;
	lv_obj_t *screen_1_4_btn_9_label;
	lv_obj_t *screen_1_4_label_9;
	lv_obj_t *screen_1_4_label_8;
	lv_obj_t *screen_1_4_label_7;
	lv_obj_t *screen_1_4_btn_20;
	lv_obj_t *screen_1_4_btn_20_label;
	lv_obj_t *screen_1_4_btn_19;
	lv_obj_t *screen_1_4_btn_19_label;
	lv_obj_t *screen_1_4_btn_18;
	lv_obj_t *screen_1_4_btn_18_label;
	lv_obj_t *screen_1_4_label_18;
	lv_obj_t *screen_1_4_label_17;
	lv_obj_t *screen_1_4_label_16;
	lv_obj_t *screen_1_4_ta_9;
	lv_obj_t *screen_1_4_ta_8;
	lv_obj_t *screen_1_4_ta_7;
	lv_obj_t *screen_1_4_btn_17;
	lv_obj_t *screen_1_4_btn_17_label;
	lv_obj_t *screen_1_4_btn_16;
	lv_obj_t *screen_1_4_btn_16_label;
	lv_obj_t *screen_1_4_btn_15;
	lv_obj_t *screen_1_4_btn_15_label;
	lv_obj_t *screen_1_4_label_15;
	lv_obj_t *screen_1_4_cont_5;
	lv_obj_t *screen_1_4_label_14;
	lv_obj_t *screen_1_4_label_13;
	lv_obj_t *screen_1_4_btn_56;
	lv_obj_t *screen_1_4_btn_56_label;
	lv_obj_t *screen_1_4_btn_55;
	lv_obj_t *screen_1_4_btn_55_label;
	lv_obj_t *screen_1_4_btn_54;
	lv_obj_t *screen_1_4_btn_54_label;
	lv_obj_t *screen_1_4_btn_53;
	lv_obj_t *screen_1_4_btn_53_label;
	lv_obj_t *screen_1_4_btn_52;
	lv_obj_t *screen_1_4_btn_52_label;
	lv_obj_t *screen_1_4_btn_51;
	lv_obj_t *screen_1_4_btn_51_label;
	lv_obj_t *screen_1_4_btn_50;
	lv_obj_t *screen_1_4_btn_50_label;
	lv_obj_t *screen_1_4_btn_49;
	lv_obj_t *screen_1_4_btn_49_label;
	lv_obj_t *screen_1_4_label_33;
	lv_obj_t *screen_1_4_btn_26;
	lv_obj_t *screen_1_4_btn_26_label;
	lv_obj_t *screen_1_4_btn_25;
	lv_obj_t *screen_1_4_btn_25_label;
	lv_obj_t *screen_1_4_btn_24;
	lv_obj_t *screen_1_4_btn_24_label;
	lv_obj_t *screen_1_4_label_24;
	lv_obj_t *screen_1_4_label_23;
	lv_obj_t *screen_1_4_label_22;
	lv_obj_t *screen_1_4_ta_12;
	lv_obj_t *screen_1_4_ta_11;
	lv_obj_t *screen_1_4_ta_10;
	lv_obj_t *screen_1_4_btn_23;
	lv_obj_t *screen_1_4_btn_23_label;
	lv_obj_t *screen_1_4_btn_22;
	lv_obj_t *screen_1_4_btn_22_label;
	lv_obj_t *screen_1_4_btn_21;
	lv_obj_t *screen_1_4_btn_21_label;
	lv_obj_t *screen_1_4_label_21;
	lv_obj_t *screen_1_4_cont_3;
	lv_obj_t *screen_1_4_label_20;
	lv_obj_t *screen_1_4_label_19;
	lv_obj_t *screen_1_4_btn_33;
	lv_obj_t *screen_1_4_btn_33_label;
	lv_obj_t *screen_1_4_btn_34;
	lv_obj_t *screen_1_4_btn_34_label;
	lv_obj_t *screen_1_4_btn_35;
	lv_obj_t *screen_1_4_btn_35_label;
	lv_obj_t *screen_1_4_btn_36;
	lv_obj_t *screen_1_4_btn_36_label;
	lv_obj_t *screen_1_4_btn_40;
	lv_obj_t *screen_1_4_btn_40_label;
	lv_obj_t *screen_1_4_btn_39;
	lv_obj_t *screen_1_4_btn_39_label;
	lv_obj_t *screen_1_4_btn_38;
	lv_obj_t *screen_1_4_btn_38_label;
	lv_obj_t *screen_1_4_btn_37;
	lv_obj_t *screen_1_4_btn_37_label;
	lv_obj_t *screen_1_4_label_32;
	lv_obj_t *screen_1_4_btn_32;
	lv_obj_t *screen_1_4_btn_32_label;
	lv_obj_t *screen_1_4_btn_31;
	lv_obj_t *screen_1_4_btn_31_label;
	lv_obj_t *screen_1_4_btn_30;
	lv_obj_t *screen_1_4_btn_30_label;
	lv_obj_t *screen_1_4_label_30;
	lv_obj_t *screen_1_4_label_29;
	lv_obj_t *screen_1_4_label_28;
	lv_obj_t *screen_1_4_ta_15;
	lv_obj_t *screen_1_4_ta_14;
	lv_obj_t *screen_1_4_ta_13;
	lv_obj_t *screen_1_4_btn_29;
	lv_obj_t *screen_1_4_btn_29_label;
	lv_obj_t *screen_1_4_btn_28;
	lv_obj_t *screen_1_4_btn_28_label;
	lv_obj_t *screen_1_4_btn_27;
	lv_obj_t *screen_1_4_btn_27_label;
	lv_obj_t *screen_1_4_label_27;
	lv_obj_t *screen_1_4_label_26;
	lv_obj_t *screen_1_4_cont_4;
	lv_obj_t *screen_1_4_label_25;
	lv_obj_t *screen_1_4_label_31;
	lv_obj_t *screen_1_4_btn_48;
	lv_obj_t *screen_1_4_btn_48_label;
	lv_obj_t *screen_1_4_btn_47;
	lv_obj_t *screen_1_4_btn_47_label;
	lv_obj_t *screen_1_4_btn_46;
	lv_obj_t *screen_1_4_btn_46_label;
	lv_obj_t *screen_1_4_btn_45;
	lv_obj_t *screen_1_4_btn_45_label;
	lv_obj_t *screen_1_4_btn_44;
	lv_obj_t *screen_1_4_btn_44_label;
	lv_obj_t *screen_1_4_btn_43;
	lv_obj_t *screen_1_4_btn_43_label;
	lv_obj_t *screen_1_4_btn_42;
	lv_obj_t *screen_1_4_btn_42_label;
	lv_obj_t *screen_1_4_btn_41;
	lv_obj_t *screen_1_4_btn_41_label;
	lv_obj_t *screen_1_4_btn_2;
	lv_obj_t *screen_1_4_btn_2_label;
	lv_obj_t *screen_1_4_img_1;
	lv_obj_t *screen_1_4_btn_1;
	lv_obj_t *screen_1_4_btn_1_label;
	lv_obj_t *screen_1_5;
	bool screen_1_5_del;
	lv_obj_t *screen_1_5_label_1;
	lv_obj_t *screen_1_5_btn_1;
	lv_obj_t *screen_1_5_btn_1_label;
	lv_obj_t *screen_2;
	bool screen_2_del;
	lv_obj_t *screen_2_label_1;
	lv_obj_t *screen_2_label_2;
	lv_obj_t *screen_2_label_3;
	lv_obj_t *g_kb_top_layer;
}lv_ui;

typedef void (*ui_setup_scr_t)(lv_ui * ui);

void ui_init_style(lv_style_t * style);

void ui_load_scr_animation(lv_ui *ui, lv_obj_t ** new_scr, bool new_scr_del, bool * old_scr_del, ui_setup_scr_t setup_scr,
                           lv_scr_load_anim_t anim_type, uint32_t time, uint32_t delay, bool is_clean, bool auto_del);

void ui_animation(void * var, int32_t duration, int32_t delay, int32_t start_value, int32_t end_value, lv_anim_path_cb_t path_cb,
                       uint16_t repeat_cnt, uint32_t repeat_delay, uint32_t playback_time, uint32_t playback_delay,
                       lv_anim_exec_xcb_t exec_cb, lv_anim_start_cb_t start_cb, lv_anim_ready_cb_t ready_cb, lv_anim_deleted_cb_t deleted_cb);


void init_scr_del_flag(lv_ui *ui);

void setup_ui(lv_ui *ui);

void init_keyboard(lv_ui *ui);

extern lv_ui guider_ui;


void setup_scr_screen(lv_ui *ui);
void setup_scr_screen_1(lv_ui *ui);
void setup_scr_screen_1_1(lv_ui *ui);
void setup_scr_screen_1_2(lv_ui *ui);
void setup_scr_screen_1_3(lv_ui *ui);
void setup_scr_screen_1_4(lv_ui *ui);
void setup_scr_screen_1_5(lv_ui *ui);
void setup_scr_screen_2(lv_ui *ui);
LV_IMG_DECLARE(_DIAN_SAI_loge_alpha_290x123);

LV_IMG_DECLARE(_hei_806x232);
LV_IMG_DECLARE(_icon_07_radar_128x128_alpha_100x100);
LV_IMG_DECLARE(_icon_01_oscilloscope_128x128_alpha_100x100);
LV_IMG_DECLARE(_icon_02_sine_128x128_alpha_100x100);
LV_IMG_DECLARE(_icon_05_chip_128x128_alpha_100x100);
LV_IMG_DECLARE(_icon_06_fft_128x128_alpha_100x100);
LV_IMG_DECLARE(_DIAN_SAI_loge_alpha_130x86);
LV_IMG_DECLARE(_DIAN_SAI_loge_alpha_130x86);

LV_FONT_DECLARE(lv_font_montserratMedium_25)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_28)
LV_FONT_DECLARE(lv_font_montserratMedium_30)
LV_FONT_DECLARE(lv_font_montserratMedium_16)
LV_FONT_DECLARE(lv_font_Antonio_Regular_30)
LV_FONT_DECLARE(lv_font_montserratMedium_24)
LV_FONT_DECLARE(lv_font_zw_KeLaiYinLanDeYeWan_30)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_17)
LV_FONT_DECLARE(lv_font_zw_KeLaiYinLanDeYeWan_16)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_23)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_30)
LV_FONT_DECLARE(lv_font_SourceHanSerifSC_Regular_18)


#ifdef __cplusplus
}
#endif
#endif
