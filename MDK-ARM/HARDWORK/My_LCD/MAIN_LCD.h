#ifndef _MAIN_LCD_H_
#define _MAIN_LCD_H_

#include "lvgl.h"
#include <stdbool.h>
#include <stdint.h>

/* LVGL 对象有效性检查：
 * 1. obj 是任意 LVGL 对象指针，可能来自当前页面，也可能来自已经被自动删除的旧页面。
 * 2. 返回 true 表示对象非空且仍在 LVGL 对象树中，可以继续读写。
 * 3. 返回 false 时，上层必须跳过读写或使用默认值，避免切屏动画自动删除旧页面后访问悬空指针。 */
bool MAIN_LCD_IsObjValid(lv_obj_t *obj);

/* LCD 公共提示弹窗：
 * 1. msg 是要显示的英文提示文本，避免中文字体缺失时出现方框。
 * 2. 函数内部会自动关闭上一个弹窗，并创建新的 1 秒提示。
 * 3. 弹窗挂在 LVGL 顶层 layer，适合多个页面共用。 */
void MAIN_LCD_ShowPopup(const char *msg);

/* LCD 输入框整数读取：
 * 1. ta 是 LVGL textarea 控件指针。
 * 2. fallback 是空指针、空文本或解析失败时使用的兜底值。
 * 3. 返回值是解析后的有符号整数，方便上层继续做范围钳位。 */
int32_t MAIN_LCD_ReadInt(lv_obj_t *ta, int32_t fallback);

/* LCD 输入框整数写入：
 * 1. ta 是 LVGL textarea 控件指针。
 * 2. value 是要显示到输入框的整数。
 * 3. 函数内部统一转成十进制字符串，保证各页面显示格式一致。 */
void MAIN_LCD_WriteInt(lv_obj_t *ta, int32_t value);

/* LCD 按钮点击绑定：
 * 1. btn 是 LVGL 按钮对象。
 * 2. cb 是点击事件回调函数。
 * 3. user_data 用来传递按钮动作码。
 * 4. 函数会先移除同一回调再重新添加，避免重复绑定导致重复触发。 */
void MAIN_LCD_BindClick(lv_obj_t *btn, lv_event_cb_t cb, void *user_data);

/* LCD 按钮短按/长按重复绑定：
 * 1. btn 是 LVGL 按钮对象，通常用于参数 +/- 步进按钮。
 * 2. cb 是业务回调，回调内部只需要处理 SHORT_CLICKED/LONG_PRESSED/LONG_PRESSED_REPEAT。
 * 3. user_data 用来传递按钮动作码，保持和 MAIN_LCD_BindClick() 一致。
 * 4. 该接口只绑定一个 LV_EVENT_ALL 回调，避免短按和长按松手时重复加减。 */
void MAIN_LCD_BindRepeatButton(lv_obj_t *btn, lv_event_cb_t cb, void *user_data);

#endif
