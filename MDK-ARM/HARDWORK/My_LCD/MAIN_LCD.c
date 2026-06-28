#include "MAIN_LCD.h"
#include <stdlib.h>

enum
{
  /* 1. 公共提示弹窗固定显示 1 秒。
   * 2. 多个页面共用同一个参数，后续改显示时长只需要改这一处。 */
  MAIN_LCD_POPUP_SHOW_MS = 1000u
};

/* 1. 全工程共用一个提示弹窗对象。
 * 2. 新弹窗出现时会先删除旧弹窗，保证屏幕上只显示最新提示。
 * 3. 这样可以减少每个页面各自保存弹窗状态带来的重复 RAM/Flash 占用。 */
static lv_obj_t *g_main_popup = NULL;
static lv_timer_t *g_main_popup_timer = NULL;

/* LVGL 对象有效性检查：
 * 1. 函数作用：给所有手写 UI 业务代码提供统一的 stale pointer 防护入口。
 * 2. 输入输出：obj 是可能为空、可能已被 LVGL 自动删除的对象指针；返回 true 才允许继续访问。
 * 3. 关键场景：GUI Guider 切屏时 auto_del=true，旧 screen 的 textarea/button 指针会失效，必须先用本函数过滤。 */
bool MAIN_LCD_IsObjValid(lv_obj_t *obj)
{
  /* 步骤1：先判空，避免空指针进入 LVGL 对象查询。 */
  if (obj == NULL)
  {
    return false;
  }

  /* 步骤2：再交给 LVGL 判断对象是否仍属于有效对象树。
   * 预期结果：已经被自动删除的旧页面控件会返回 false，上层直接跳过读写。 */
  if (!lv_obj_is_valid(obj))
  {
    return false;
  }

  return true;
}

/* 公共弹窗超时回调：
 * 1. LVGL 定时器到时后进入这里。
 * 2. 先删除弹窗对象，再删除定时器本身。
 * 3. 最后清空全局指针，避免后续误用已经释放的 LVGL 对象。 */
static void MAIN_LCD_PopupTimerCb(lv_timer_t *timer)
{
  LV_UNUSED(timer);

  if (MAIN_LCD_IsObjValid(g_main_popup))
  {
    lv_obj_del(g_main_popup);
    g_main_popup = NULL;
  }
  else
  {
    g_main_popup = NULL;
  }

  if (g_main_popup_timer != NULL)
  {
    lv_timer_del(g_main_popup_timer);
    g_main_popup_timer = NULL;
  }
}

/* LCD 公共提示弹窗：
 * 1. 每次显示前先清掉旧弹窗和旧定时器，避免多个提示框叠在一起。
 * 2. 弹窗挂到 lv_layer_top()，不依赖当前活动页面对象。
 * 3. 文本居中显示，样式沿用原 AD9959/打点页的白底蓝边风格。 */
void MAIN_LCD_ShowPopup(const char *msg)
{
  lv_obj_t *label;

  /* 1. 公共接口允许上层误传 NULL。
   * 2. 这里直接改成空字符串，避免 lv_label_set_text() 访问空指针。
   * 3. 正常业务传入 "setting ok" / "Sweep Started" 时行为不变。 */
  if (msg == NULL)
  {
    msg = "";
  }

  if (MAIN_LCD_IsObjValid(g_main_popup))
  {
    lv_obj_del(g_main_popup);
    g_main_popup = NULL;
  }
  else
  {
    g_main_popup = NULL;
  }

  if (g_main_popup_timer != NULL)
  {
    lv_timer_del(g_main_popup_timer);
    g_main_popup_timer = NULL;
  }

  g_main_popup = lv_obj_create(lv_layer_top());
  lv_obj_set_size(g_main_popup, 250, 86);
  lv_obj_center(g_main_popup);
  lv_obj_set_style_radius(g_main_popup, 12, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(g_main_popup, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(g_main_popup, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
  lv_obj_set_style_border_color(g_main_popup, lv_color_hex(0x2195F6), LV_PART_MAIN);
  lv_obj_set_style_border_width(g_main_popup, 2, LV_PART_MAIN);
  lv_obj_clear_flag(g_main_popup, LV_OBJ_FLAG_SCROLLABLE);

  label = lv_label_create(g_main_popup);
  lv_label_set_text(label, msg);
  lv_obj_center(label);
  lv_obj_set_style_text_color(label, lv_color_hex(0x1E3A5F), LV_PART_MAIN);

  g_main_popup_timer = lv_timer_create(MAIN_LCD_PopupTimerCb, MAIN_LCD_POPUP_SHOW_MS, NULL);
}

/* LCD 输入框整数读取：
 * 1. 先做空指针和对象有效性保护，避免页面对象未创建或已被自动删除时访问崩溃。
 * 2. 再读取 textarea 文本，并用 strtol 解析整数。
 * 3. 如果控件无效、文本为空或没有解析到数字，就返回 fallback。 */
int32_t MAIN_LCD_ReadInt(lv_obj_t *ta, int32_t fallback)
{
  const char *text;
  char *end_ptr = NULL;
  long value;

  if (!MAIN_LCD_IsObjValid(ta))
  {
    return fallback;
  }

  text = lv_textarea_get_text(ta);
  if (text == NULL)
  {
    return fallback;
  }

  value = strtol(text, &end_ptr, 10);
  if (end_ptr == text)
  {
    return fallback;
  }

  return (int32_t)value;
}

/* LCD 输入框整数写入：
 * 1. 先做控件空指针和对象有效性保护。
 * 2. 再把整数统一格式化成十进制文本。
 * 3. 最后写回 textarea，让界面显示和内部钳位后的值保持一致。 */
void MAIN_LCD_WriteInt(lv_obj_t *ta, int32_t value)
{
  char buf[24];

  if (!MAIN_LCD_IsObjValid(ta))
  {
    return;
  }

  lv_snprintf(buf, sizeof(buf), "%ld", (long)value);
  lv_textarea_set_text(ta, buf);
}

/* LCD 按钮点击绑定：
 * 1. 先检查按钮指针有效性，避免页面对象未创建或已删除时访问悬空指针。
 * 2. 先移除同一个回调，防止周期服务函数重复绑定造成多次触发。
 * 3. 再重新绑定 LV_EVENT_CLICKED，并保留上层传入的 user_data。 */
void MAIN_LCD_BindClick(lv_obj_t *btn, lv_event_cb_t cb, void *user_data)
{
  if (!MAIN_LCD_IsObjValid(btn))
  {
    return;
  }
  if (cb == NULL)
  {
    return;
  }

  lv_obj_remove_event_cb(btn, cb);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user_data);
}

/* LCD 参数按钮短按/长按重复绑定：
 * 1. 触发条件：用于 +/- 这类“只改界面参数、不直接下发硬件”的按钮。
 * 2. 执行动作：先移除同一个回调，再用 LV_EVENT_ALL 重新绑定一次。
 * 3. 边界处理：业务回调必须只响应 SHORT_CLICKED、LONG_PRESSED、LONG_PRESSED_REPEAT。
 * 4. 预期结果：短按只步进一次，长按达到 LVGL 默认长按时间后按固定周期连续步进。 */
void MAIN_LCD_BindRepeatButton(lv_obj_t *btn, lv_event_cb_t cb, void *user_data)
{
  if (!MAIN_LCD_IsObjValid(btn))
  {
    return;
  }
  if (cb == NULL)
  {
    return;
  }

  lv_obj_remove_event_cb(btn, cb);
  lv_obj_add_event_cb(btn, cb, LV_EVENT_ALL, user_data);
}
