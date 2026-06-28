#ifndef _MY_AD9959_LCE_H_
#define _MY_AD9959_LCE_H_

#include "main.h"
#include "FreeRTOS.h"
#include "pw.h"
#include "gui_guider.h"
#include "events_init.h"
#include "stm32h7xx_hal.h"

/* AD9959 屏幕交互服务入口。
 * 这个函数在任务循环里周期调用（例如 StartTask03），
 * 负责 screen_1_3 的参数联动、扫频启停、键盘样式和提示弹窗。 */
void AD9959_UI_Service(void);
void AD9959_ApplyKeyboardStyle(void);
#endif
