#ifndef _MODULASION_LCD_H_
#define _MODULASION_LCD_H_

#include "main.h"
#include "FreeRTOS.h"
#include "pw.h"
#include "gui_guider.h"
#include "events_init.h"

/* LVGL 调制控制页服务入口。
 * 1. 这个函数在任务循环里周期调用，只处理 screen_1_4 调制页面。
 * 2. 负责 AM/FM/ASK/FSK/PSK 的按钮绑定、参数步进、确认下发和离页停止输出。
 * 3. 业务逻辑放在手写文件中，避免 GUI Guider 重新生成后覆盖调制控制代码。 */
void Modulasion_LCD_UI_Service(void);

#endif
