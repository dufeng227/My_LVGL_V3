#ifndef _DADIAN_LCD_H_
#define _DADIAN_LCD_H_

#include "main.h"
#include "FreeRTOS.h"
#include "pw.h"
#include "gui_guider.h"
#include "events_init.h"

/* 打点页面交互服务入口。
 * 1. 这个函数在任务循环里周期调用。
 * 2. 负责 screen_1_1 的按钮绑定、参数步进、确认下发和提示弹窗。
 * 3. 这里只处理打点页，不和 screen_1_3 的扫频逻辑混在一起。 */
void DADIAN_UI_Service(void);

#endif
