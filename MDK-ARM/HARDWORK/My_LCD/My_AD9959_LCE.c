#include "My_AD9959_LCE.h"
#include "MAIN_LCD.h"
#include "MY_IQ_FFT.h"
#include "My_S_Analy.h"
#include "AD9959.h"
#include "PE43703.h"
#include "tim.h"
#include <stdbool.h>
#include <stdint.h>

/* 1) 统一 GUI Guider 对象入口，减少长前缀重复。 */
#define ui (&guider_ui)

enum
{
  /* 2) 基础扫频固定步进 100kHz（按你的赛题基础要求）。 */
  AD9959_SWEEP_STEP_KHZ = 100u,
  /* 3) 退出页面后恢复这组默认输入。 */
  AD9959_SWEEP_DEFAULT_START_KHZ = 110000u,
  AD9959_SWEEP_DEFAULT_END_KHZ = 130000u,
  AD9959_SWEEP_DEFAULT_TIME_S = 1u,
  AD9959_SWEEP_DEFAULT_AMP = 100u,
  /* 4) Sao_time 在当前工程是 uint8_t，这里做上限保护。 */
  AD9959_SWEEP_TIME_MAX_S = 255u
};

typedef enum
{
  AD9959_ACT_SWEEP_START_INC = 0,  
  AD9959_ACT_SWEEP_START_DEC,      //起始频率 + -   
  AD9959_ACT_SWEEP_END_INC,        
  AD9959_ACT_SWEEP_END_DEC,        //终止频率 + -
  AD9959_ACT_SWEEP_TIME_INC,
  AD9959_ACT_SWEEP_TIME_DEC,       //扫频时间 + -
  AD9959_ACT_SWEEP_AMP_INC,
  AD9959_ACT_SWEEP_AMP_DEC         //扫频幅值 + -
} ad9959_action_t;

/* 扫频配置结构体：
 * 1) 只存“界面参数”与“执行参数”的唯一来源。
 * 2) 不再复制成第二套 state，避免双状态不一致。 */
typedef struct
{
  uint32_t start_khz;     /* 起始频率（kHz） */
  uint32_t end_khz;       /* 终止频率（kHz） */
  uint32_t total_time_s;  /* Sao_time 秒语义：25M->45M 全量程总时间（秒） */
  uint16_t amp_level;     /* 幅值等级（0~100，步进10） */
} ad9959_sweep_cfg_t;

/* 扫频运行最小状态：
 * 1) g_sweep_running：扫频是否在运行。
 * 2) g_sweep_current_khz：下一次要下发的频点。 */
static ad9959_sweep_cfg_t g_sweep_cfg = {0};
static uint8_t g_sweep_running = 0u;
static uint32_t g_sweep_current_khz = 0u;

/* 页面与样式状态标志。 */
static bool g_events_bound = false;
static bool g_keyboard_style_ready = false;
static bool g_was_on_screen_1_3 = false;

/* 判断 AD9959 设置页是否处于可安全访问状态：
 * 1. 函数作用：统一判断 screen_1_3 是否为当前活动页，并且对象没有被 LVGL 自动删除。
 * 2. 状态语义：返回 true 才允许读写 screen_1_3 的输入框、标签和按钮。
 * 3. 边界保护：切屏动画 auto_del=true 时旧页面可能已经释放，必须避免继续访问旧控件指针。 */
static bool AD9959_IsScreenReady(void)
{
  /* 步骤1：先确认当前活动页仍是 screen_1_3；若已经切走，业务服务只能做硬件收尾。 */
  if (lv_scr_act() != ui->screen_1_3)
  {
    return false;
  }

  /* 步骤2：再确认 screen_1_3 对象仍有效；若 LVGL 已自动删除旧页，直接禁止访问页面控件。 */
  if (!MAIN_LCD_IsObjValid(ui->screen_1_3))
  {
    return false;
  }

  return true;
}

/* 从全局变量读取扫频频率边界（Hz->kHz）。 */
static uint32_t AD9959_GetSweepMinKHz(void)
{
  uint32_t min_khz = AD9959_SAO_MIM / 1000u;
  if (min_khz == 0u)
  {
    min_khz = 1u;
  }
  return min_khz;
}

static uint32_t AD9959_GetSweepMaxKHz(void)
{
  uint32_t max_khz = AD9959_SAO_MAX / 1000u;
  if (max_khz == 0u)
  {
    max_khz = AD9959_SWEEP_DEFAULT_END_KHZ;
  }
  return max_khz;
}

/* 更新实时频率标签（只显示数值，不拼单位）：
 * 1) 输入单位是 kHz。
 * 2) 输出格式是 X.Y（例如 25.0）。
 * 3) 按你的要求用 uint8_t 保存整数与小数位。 */
static void AD9959_UpdateSweepFreqLabel(uint32_t freq_khz)
{
  char buf[16];
  uint8_t mhz_int = (uint8_t)(freq_khz / 1000u);
  uint8_t mhz_dec = (uint8_t)(((freq_khz % 1000u) + 50u) / 100u);

  /* 步骤1：实时频率标签属于 screen_1_3，页面切走或旧对象删除后不能继续写。 */
  if (!MAIN_LCD_IsObjValid(ui->screen_1_3_label_fre_num))
  {
    return;
  }

  if (mhz_dec >= 10u)
  {
    mhz_dec = 0u;
    mhz_int = (uint8_t)(mhz_int + 1u);
  }

  lv_snprintf(buf, sizeof(buf), "%u.%u", (unsigned int)mhz_int, (unsigned int)mhz_dec);
  lv_label_set_text(ui->screen_1_3_label_fre_num, buf);
}

/* 键盘透明样式：
 * 1) 主背景半透明。
 * 2) 按键背景也半透明（修复“只有底板透明，按键不透明”）。 */
void AD9959_ApplyKeyboardStyle(void)
{
  lv_obj_t *kb = ui->g_kb_top_layer;

  if (g_keyboard_style_ready)
  {
    return;
  }
  if (!MAIN_LCD_IsObjValid(kb))
  {
    return;
  }

  lv_obj_set_style_bg_opa(kb, LV_OPA_70, LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_color(kb, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
  lv_obj_set_style_border_opa(kb, LV_OPA_50, LV_PART_MAIN | LV_STATE_DEFAULT);

  lv_obj_set_style_bg_opa(kb, LV_OPA_70, LV_PART_ITEMS | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_color(kb, lv_color_hex(0xF2F7FF), LV_PART_ITEMS | LV_STATE_DEFAULT);
  lv_obj_set_style_text_opa(kb, LV_OPA_COVER, LV_PART_ITEMS | LV_STATE_DEFAULT);
  lv_obj_set_style_border_opa(kb, LV_OPA_50, LV_PART_ITEMS | LV_STATE_DEFAULT);

  lv_obj_set_style_bg_opa(kb, LV_OPA_90, LV_PART_ITEMS | LV_STATE_PRESSED);
  lv_obj_set_style_bg_color(kb, lv_color_hex(0xD7E8FF), LV_PART_ITEMS | LV_STATE_PRESSED);

  g_keyboard_style_ready = true;
}

/* 读取扫频输入并钳位：
 * 1) 频率边界来自 AD9959_SAO_MIM/MAX。
 * 2) 时间最小1秒、最大255秒。
 * 3) 幅值限制 0~100 且步进10。 */
static void AD9959_SweepReadConfig(ad9959_sweep_cfg_t *cfg)
{
  uint32_t min_khz = AD9959_GetSweepMinKHz();
  uint32_t max_khz = AD9959_GetSweepMaxKHz();
  uint32_t tmp_khz;

  cfg->total_time_s = (uint32_t)MAIN_LCD_ReadInt(ui->screen_1_3_ta_28, (int32_t)AD9959_SWEEP_DEFAULT_TIME_S);
  cfg->start_khz = (uint32_t)MAIN_LCD_ReadInt(ui->screen_1_3_ta_26, (int32_t)AD9959_SWEEP_DEFAULT_START_KHZ);
  cfg->end_khz = (uint32_t)MAIN_LCD_ReadInt(ui->screen_1_3_ta_27, (int32_t)AD9959_SWEEP_DEFAULT_END_KHZ);
  cfg->amp_level = (uint16_t)MAIN_LCD_ReadInt(ui->screen_1_3_ta_29, (int32_t)AD9959_SWEEP_DEFAULT_AMP);

  if (cfg->total_time_s < 1u)
  {
    cfg->total_time_s = 1u;
  }
  if (cfg->total_time_s > AD9959_SWEEP_TIME_MAX_S)
  {
    cfg->total_time_s = AD9959_SWEEP_TIME_MAX_S;
  }

  if (cfg->start_khz < min_khz)
  {
    cfg->start_khz = min_khz;
  }
  if (cfg->start_khz > max_khz)
  {
    cfg->start_khz = max_khz;
  }

  if (cfg->end_khz < min_khz)
  {
    cfg->end_khz = min_khz;
  }
  if (cfg->end_khz > max_khz)
  {
    cfg->end_khz = max_khz;
  }

  if (cfg->start_khz > cfg->end_khz)
  {
    tmp_khz = cfg->start_khz;
    cfg->start_khz = cfg->end_khz;
    cfg->end_khz = tmp_khz;
  }

  if (cfg->amp_level > 100u)
  {
    cfg->amp_level = 100u;
  }
  cfg->amp_level = (uint16_t)((cfg->amp_level / 10u) * 10u);

  /* 把钳位后的值写回界面。 */
  MAIN_LCD_WriteInt(ui->screen_1_3_ta_28, (int32_t)cfg->total_time_s);
  MAIN_LCD_WriteInt(ui->screen_1_3_ta_26, (int32_t)cfg->start_khz);
  MAIN_LCD_WriteInt(ui->screen_1_3_ta_27, (int32_t)cfg->end_khz);
  MAIN_LCD_WriteInt(ui->screen_1_3_ta_29, (int32_t)cfg->amp_level);
}

/* 下发当前频点：
 * 1) kHz -> Hz。
 * 2) 频率+幅值统一走你封装的 set_freq_amplitude。 */
static void AD9959_SweepApplyCurrent(void)
{
  uint32_t freq_hz = g_sweep_current_khz * 1000u;
  set_freq_amplitude(freq_hz, g_sweep_cfg.amp_level);     // 衰减设置   输出
  AD9959_UpdateSweepFreqLabel(g_sweep_current_khz);
}

/* 推进到下一个频点：
 * 1) 固定 +100kHz。
 * 2) 超过终止频率就回到起始频率。 */
static void AD9959_SweepAdvance(void)
{
  uint32_t next_khz = g_sweep_current_khz + AD9959_SWEEP_STEP_KHZ;
  if (next_khz > g_sweep_cfg.end_khz)
  {
    next_khz = g_sweep_cfg.start_khz;
  }
  g_sweep_current_khz = next_khz;
}

/* 按 TIM7 触发计数消费扫频步数：
 * 1) TIM7 中断里 Fre_flag7++。
 * 2) 这里一次取走累计值并逐步消费，避免 1-bit 标志位丢步。 */
static void AD9959_SweepRunStepsByFlagCounter(void)
{
  uint32_t pending_steps;

  if (g_sweep_running == 0u)
  {
    return;
  }

  __disable_irq();
  pending_steps = Fre_flag7;
  Fre_flag7 = 0u;
  __enable_irq();

  while (pending_steps > 0u)
  {
    AD9959_SweepApplyCurrent();
    AD9959_SweepAdvance();
    pending_steps--;
  }
}

/* 启动扫频：
 * 1) 读取并锁定当前扫频参数。
 * 2) Sao_time 写“秒语义”（25M->45M全量程总时间）。
 * 3) 清中断计数与触发计数。
 * 4) 立刻下发起点，保证按下确认后马上有输出变化。 */
static void AD9959_StartSweep(void)
{
  AD9959_SweepReadConfig(&g_sweep_cfg);

  g_sweep_running = 1u;
  g_sweep_current_khz = g_sweep_cfg.start_khz;

  Sao_time = (uint8_t)g_sweep_cfg.total_time_s;
  Sao_count7 = 0u;

  __disable_irq();
  Fre_flag7 = 0u;
  __enable_irq();

  HAL_TIM_Base_Start_IT(&htim7);

  AD9959_SweepApplyCurrent();
  AD9959_SweepAdvance();
  MAIN_LCD_ShowPopup("Sweep Started");
}

/* 硬件静音：
 * 1) AD9959 频率清零。
 * 2) PE43703 衰减拉到最大 127。 */
static void AD9959_MuteOutput(void)
{
  AD9959_Set_Fre(CH0, 0u);
  AD9959_Set_Amp(CH0, 0u);
  IO_Update();
  PE43703_WriteDouble(127u);
}

/* 停止扫频：
 * 1) 停 TIM7。
 * 2) 清扫频计数。
 * 3) 可选静音与弹窗。 */
static void AD9959_StopSweep(bool show_popup, bool mute_output)
{
  g_sweep_running = 0u;

  HAL_TIM_Base_Stop_IT(&htim7);
  Sao_count7 = 0u;

  __disable_irq();
  Fre_flag7 = 0u;
  __enable_irq();

  if (mute_output)
  {
    AD9959_MuteOutput();
  }

  if (show_popup)
  {
    MAIN_LCD_ShowPopup("Sweep Stopped");
  }
}

/* 重置输入为默认值，并把实时频率标签置 0：
 * 1. 函数作用：每次重新进入 AD9959 设置页时，把扫频参数恢复到默认测试值。
 * 2. 状态语义：本函数只允许在 screen_1_3 当前有效时调用，离页后不再访问这些控件。
 * 3. 边界保护：底层 MAIN_LCD_WriteInt() 会再次检查 textarea 是否有效，避免 GUI 重建过程中的空窗口。 */
static void AD9959_ResetInputsToDefault(void)
{
  MAIN_LCD_WriteInt(ui->screen_1_3_ta_26, (int32_t)AD9959_SWEEP_DEFAULT_START_KHZ);
  MAIN_LCD_WriteInt(ui->screen_1_3_ta_27, (int32_t)AD9959_SWEEP_DEFAULT_END_KHZ);
  MAIN_LCD_WriteInt(ui->screen_1_3_ta_28, (int32_t)AD9959_SWEEP_DEFAULT_TIME_S);
  MAIN_LCD_WriteInt(ui->screen_1_3_ta_29, (int32_t)AD9959_SWEEP_DEFAULT_AMP);
  AD9959_UpdateSweepFreqLabel(0u);
}

/* 确认按钮：
 * 1) 未运行 -> 启动。
 * 2) 运行中 -> 停止（不静音，留当前输出给用户观察）。 */
static void AD9959_ConfirmEventCb(lv_event_t *e)
{
  if (lv_event_get_code(e) != LV_EVENT_CLICKED)
  {
    return;
  }

  if (g_sweep_running != 0u)
  {
    AD9959_StopSweep(true, false);
  }
  else
  {
    AD9959_StartSweep();
		HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,1);
		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,0);
  }
}

/* 处理扫频页面 +/- 调整（仅保留扫频相关输入）。 */
static void AD9959_AdjustSweepValue(ad9959_action_t action)
{
  int32_t value;
  uint32_t min_khz = AD9959_GetSweepMinKHz();
  uint32_t max_khz = AD9959_GetSweepMaxKHz();

  if (action == AD9959_ACT_SWEEP_TIME_INC || action == AD9959_ACT_SWEEP_TIME_DEC)
  {
    value = MAIN_LCD_ReadInt(ui->screen_1_3_ta_28, (int32_t)AD9959_SWEEP_DEFAULT_TIME_S);
    value += (action == AD9959_ACT_SWEEP_TIME_INC) ? 1 : -1;
    if (value < 1)
    {
      value = 1;
    }
    if (value > (int32_t)AD9959_SWEEP_TIME_MAX_S)
    {
      value = (int32_t)AD9959_SWEEP_TIME_MAX_S;
    }
    MAIN_LCD_WriteInt(ui->screen_1_3_ta_28, value);
    return;
  }

  if (action == AD9959_ACT_SWEEP_START_INC || action == AD9959_ACT_SWEEP_START_DEC)
  {
    value = MAIN_LCD_ReadInt(ui->screen_1_3_ta_26, (int32_t)min_khz);
    value += (action == AD9959_ACT_SWEEP_START_INC) ? (int32_t)AD9959_SWEEP_STEP_KHZ : -(int32_t)AD9959_SWEEP_STEP_KHZ;
    if ((uint32_t)value < min_khz)
    {
      value = (int32_t)min_khz;
    }
    if ((uint32_t)value > max_khz)
    {
      value = (int32_t)max_khz;
    }
    MAIN_LCD_WriteInt(ui->screen_1_3_ta_26, value);
    return;
  }

  if (action == AD9959_ACT_SWEEP_END_INC || action == AD9959_ACT_SWEEP_END_DEC)
  {
    value = MAIN_LCD_ReadInt(ui->screen_1_3_ta_27, (int32_t)max_khz);
    value += (action == AD9959_ACT_SWEEP_END_INC) ? (int32_t)AD9959_SWEEP_STEP_KHZ : -(int32_t)AD9959_SWEEP_STEP_KHZ;
    if ((uint32_t)value < min_khz)
    {
      value = (int32_t)min_khz;
    }
    if ((uint32_t)value > max_khz)
    {
      value = (int32_t)max_khz;
    }
    MAIN_LCD_WriteInt(ui->screen_1_3_ta_27, value);
    return;
  }

  if (action == AD9959_ACT_SWEEP_AMP_INC || action == AD9959_ACT_SWEEP_AMP_DEC)
  {
    value = MAIN_LCD_ReadInt(ui->screen_1_3_ta_29, (int32_t)AD9959_SWEEP_DEFAULT_AMP);
    value += (action == AD9959_ACT_SWEEP_AMP_INC) ? 10 : -10;
    if (value < 0)
    {
      value = 0;
    }
    if (value > 100)
    {
      value = 100;
    }
    value = (value / 10) * 10;
    MAIN_LCD_WriteInt(ui->screen_1_3_ta_29, value);
  }
}

/* 把按钮 user_data 里的动作码转成枚举后执行。 */
static void AD9959_ActionEventCb(lv_event_t *e)
{
  uintptr_t packed;
  ad9959_action_t action;
  lv_event_code_t code;

  code = lv_event_get_code(e);
  /* 步骤1：这里只给参数 +/- 按钮使用，不给确认按钮使用。
   * 步骤2：短按用 SHORT_CLICKED 触发一次，避免释放时 CLICKED 再重复触发。
   * 步骤3：长按用 LONG_PRESSED 先触发一次，再用 LONG_PRESSED_REPEAT 连续步进。 */
  if ((code != LV_EVENT_SHORT_CLICKED) &&
      (code != LV_EVENT_LONG_PRESSED) &&
      (code != LV_EVENT_LONG_PRESSED_REPEAT))
  {
    return;
  }

  packed = (uintptr_t)lv_event_get_user_data(e);
  action = (ad9959_action_t)(packed & 0xFFu);
  AD9959_AdjustSweepValue(action);
}

/* 扫频页按钮绑定补充说明：
 * 1. 确认按钮只保留普通点击，避免长按误触发启动/停止。
 * 2. 参数 +/- 按钮支持短按一次和长按连续步进。
 * 3. 每次进入页面只绑定一次，避免重复回调造成多次加减。 */
static void AD9959_BindEvents(void)
{
  MAIN_LCD_BindClick(ui->screen_1_3_btn_3, AD9959_ConfirmEventCb, NULL);
  MAIN_LCD_BindRepeatButton(ui->screen_1_3_btn_54, AD9959_ActionEventCb, (void *)(uintptr_t)AD9959_ACT_SWEEP_START_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_3_btn_55, AD9959_ActionEventCb, (void *)(uintptr_t)AD9959_ACT_SWEEP_START_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_3_btn_56, AD9959_ActionEventCb, (void *)(uintptr_t)AD9959_ACT_SWEEP_END_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_3_btn_57, AD9959_ActionEventCb, (void *)(uintptr_t)AD9959_ACT_SWEEP_END_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_3_btn_58, AD9959_ActionEventCb, (void *)(uintptr_t)AD9959_ACT_SWEEP_TIME_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_3_btn_59, AD9959_ActionEventCb, (void *)(uintptr_t)AD9959_ACT_SWEEP_TIME_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_3_btn_60, AD9959_ActionEventCb, (void *)(uintptr_t)AD9959_ACT_SWEEP_AMP_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_3_btn_61, AD9959_ActionEventCb, (void *)(uintptr_t)AD9959_ACT_SWEEP_AMP_DEC);
}

/* AD9959 交互服务入口：
 * 1) 不在 screen_1_3：如果刚离开，只执行“停扫频+静音+状态清理”，不再写旧页面控件。
 * 2) 在 screen_1_3：确认页面对象有效后，首次绑定事件并恢复默认输入。
 * 3) 扫频运行时：按 Fre_flag7 计数推进频点，只有当前页有效时才刷新界面标签。 */
void AD9959_UI_Service(void)
{
  bool on_screen_1_3 = AD9959_IsScreenReady();

  if (!on_screen_1_3)
  {
    if (g_was_on_screen_1_3)
    {
      if (g_sweep_running != 0u)
      {
        AD9959_StopSweep(false, true);
      }
      else
      {
        AD9959_MuteOutput();
      }

      /* 步骤1：离开页面后旧 screen_1_3 可能已经被 GUI Guider 自动删除。
       * 目的：这里只清业务状态，不写 textarea/label，避免访问 stale pointer 造成偶发卡死。 */
      g_events_bound = false;
      g_keyboard_style_ready = false;
    }

    g_was_on_screen_1_3 = false;
    return;
  }

  g_was_on_screen_1_3 = true;

  if (!g_events_bound)
  {
    AD9959_BindEvents();
    /* 步骤2：重新进入并确认页面有效后，再恢复默认输入和实时频率标签。
     * 预期结果：用户返回主页再进入 AD9959 页时，界面恢复默认值，同时不会在离页阶段碰旧对象。 */
    AD9959_ResetInputsToDefault();
    g_events_bound = true;
  }

  AD9959_ApplyKeyboardStyle();
  AD9959_SweepRunStepsByFlagCounter();
}
