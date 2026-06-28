#include "Modulasion_LCD.h"
#include "MAIN_LCD.h"
#include "My_AD9959_LCE.h"
#include "AD9959.h"
#include "RDA5820.h"
#include "PE43703.h" 
#include "My_S_Analy.h"
#include "dac.h"
#include <stdbool.h>
#include <stdint.h>

/* 1. 统一 GUI Guider 对象入口，减少长前缀重复。
 * 2. 这里直接复用全局 guider_ui，和 DADIAN/AD9959 设置页保持同一种服务写法。 */
#define ui (&guider_ui)

enum
{
  /* 1. AM/FM 的调制频率和 ASK/FSK/PSK 的调制速率输入框单位都是 kHz。
   * 2. 按你的要求，调制频率/速率 +/- 每次固定 10kHz。 */
  MOD_LCD_RATE_STEP_KHZ = 10u,

  /* 1. 载波输入框显示单位是 MHz，内部统一换算成 kHz。
   * 2. 100kHz 步进等价于显示值每次变化 0.1MHz。 */
  MOD_LCD_CARRIER_STEP_KHZ = 100u,

  /* 1. 百分比、相位、频偏/跳频这类第三参数按你的要求每次变化 10。
   * 2. 其中频偏/跳频的输入框单位是 kHz，相位单位是度。 */
  MOD_LCD_VALUE_STEP = 1u,

  /* 1. AM 第三参数重新表示“调制深度百分比”，不再直接表示 CH3 基带幅值字。
   * 2. 深度百分比通过 MY_S_Analy 里的打点表换算成 CH3 幅值，保证调制度按实测结果下发。
   * 3. +/- 使用 10% 步进，和打点表档位保持一致。 */
  MOD_LCD_AM_DEPTH_STEP = 10u,
  MOD_LCD_AM_DEPTH_MIN = 0u,
  MOD_LCD_AM_DEPTH_MAX = 100u,

  /* 1. FM 基带从 CH1 输入 RDA5820，实际频偏会同时受 RDA 设置量和 CH1 基带幅值影响。
   * 2. 这里按最新实测固定为 845，配合 RDA5820_FM_TX_Set2Gain(..., set_value, 0, 3) 使用。
   * 3. 若后续重新打点，必须同时记录 CH1 幅值、CH3 上变频幅值、ADC/PGA，否则频偏表会失准。 */
  MOD_LCD_FM_BASEBAND_AMP = 845u,
  MOD_LCD_PHASE_0 = 0u,

  /* 1. ASK/FSK/PSK 页面固定使用 8 个数据按钮。
   * 2. 左到右依次对应 bits[0]~bits[7]，确认后循环输出这 8bit。 */
  MOD_LCD_DIGITAL_BIT_COUNT = 8u,

  /* 1. 默认值跟 GUI Guider 页面初始文本保持一致。
   * 2. 文本为空或解析失败时，用这些值兜底，避免写出随机硬件参数。 */
  MOD_LCD_DEFAULT_RATE_KHZ = 10u,
  MOD_LCD_DEFAULT_CARRIER_KHZ = 110000u,
  /* AM 深度默认值由业务层首次进入页面时写入 ta_3，不依赖 generated 里的旧文本。 */
  MOD_LCD_DEFAULT_AM_DEPTH = 50u,
  MOD_LCD_DEFAULT_PERCENT = 50u,
  MOD_LCD_DEFAULT_ASK_LOW_PERCENT = 0u,
  MOD_LCD_DEFAULT_FM_DEV_KHZ = 75u,
  MOD_LCD_DEFAULT_FSK_HOP_KHZ = 20u,
  MOD_LCD_DEFAULT_PHASE_DEG = 180u,

  /* 1. 调制速率沿用 OLED 页三位整数思路，最大先限制到 1000kHz。
   * 2. 数字调制真正下发时会再乘 2，因此 10kHz 界面值会变成 20kHz 翻转节拍。 */
  MOD_LCD_RATE_MAX_KHZ = 1000u,

  /* 1. AD9959 点频输出按当前项目常用 0~200MHz 保护。
   * 2. 输入框显示单位是 MHz，内部边界用 kHz 表示。 */
  MOD_LCD_CARRIER_MAX_KHZ = 200000u,

  /* 1. 百分比按 0~100 保护。
   * 2. 相位按 0~360 显示，驱动内部会把 360 度按 0 度等效处理。 */
  MOD_LCD_PERCENT_MAX = 100u,
  MOD_LCD_PHASE_MAX_DEG = 360u,

  /* 1. FM 频偏字段表示“真实目标频偏 kHz”，确认时会通过 MY_S_Analy 的实测比例换算成 RDA5820 设置量。
   * 2. 当前按验收常用 0~100kHz 保护，避免误输入过大导致 RDA5820 过调制。
   * 3. FSK 跳频量仍按 0~1000kHz 保护，避免误输入过大导致频点不可观察。 */
  MOD_LCD_DEV_MAX_KHZ = 100u,
  MOD_LCD_HOP_MAX_KHZ = 1000u
};

typedef enum
{
  MOD_LCD_MODE_AM = 0,
  MOD_LCD_MODE_FM,
  MOD_LCD_MODE_ASK,
  MOD_LCD_MODE_FSK,
  MOD_LCD_MODE_PSK
} mod_lcd_mode_t;

typedef enum
{
  MOD_LCD_ACT_AM_MOD_INC = 0,
  MOD_LCD_ACT_AM_MOD_DEC,
  MOD_LCD_ACT_AM_CARRIER_INC,
  MOD_LCD_ACT_AM_CARRIER_DEC,
  MOD_LCD_ACT_AM_AMP_INC,
  MOD_LCD_ACT_AM_AMP_DEC,

  MOD_LCD_ACT_FM_MOD_INC,
  MOD_LCD_ACT_FM_MOD_DEC,
  MOD_LCD_ACT_FM_CARRIER_INC,
  MOD_LCD_ACT_FM_CARRIER_DEC,
  MOD_LCD_ACT_FM_DEV_INC,
  MOD_LCD_ACT_FM_DEV_DEC,

  MOD_LCD_ACT_ASK_RATE_INC,
  MOD_LCD_ACT_ASK_RATE_DEC,
  MOD_LCD_ACT_ASK_CARRIER_INC,
  MOD_LCD_ACT_ASK_CARRIER_DEC,
  MOD_LCD_ACT_ASK_PERCENT_INC,
  MOD_LCD_ACT_ASK_PERCENT_DEC,

  MOD_LCD_ACT_FSK_RATE_INC,
  MOD_LCD_ACT_FSK_RATE_DEC,
  MOD_LCD_ACT_FSK_CARRIER_INC,
  MOD_LCD_ACT_FSK_CARRIER_DEC,
  MOD_LCD_ACT_FSK_HOP_INC,
  MOD_LCD_ACT_FSK_HOP_DEC,

  MOD_LCD_ACT_PSK_RATE_INC,
  MOD_LCD_ACT_PSK_RATE_DEC,
  MOD_LCD_ACT_PSK_CARRIER_INC,
  MOD_LCD_ACT_PSK_CARRIER_DEC,
  MOD_LCD_ACT_PSK_PHASE_INC,
  MOD_LCD_ACT_PSK_PHASE_DEC
} mod_lcd_action_t;

/* 1. g_events_bound：标记 screen_1_4 的按钮是否已经绑定。
 * 2. g_was_on_screen_1_4：用于识别“刚离开调制页”的那一拍，从而自动停止输出。
 * 3. g_output_running：只记录本页面启动的输出，避免离开其他页面时误停别处的 AD9959 业务。
 * 4. g_shared_rate_khz/g_shared_carrier_khz：AM/FM/ASK/FSK/PSK 共享的“基带/速率”和“载波”运行时状态。
 * 5. g_last_mode：记录切 tab 前所在模式，便于先读取旧 tab 手动输入值，再同步到新 tab。 */
static bool g_events_bound = false;
static bool g_was_on_screen_1_4 = false;
static bool g_output_running = false;
static uint32_t g_shared_rate_khz = MOD_LCD_DEFAULT_RATE_KHZ;
static uint32_t g_shared_carrier_khz = MOD_LCD_DEFAULT_CARRIER_KHZ;
static mod_lcd_mode_t g_last_mode = MOD_LCD_MODE_AM;

/* 判断调制页是否处于可安全访问状态：
 * 1. 函数作用：确认 screen_1_4 是当前活动页，并且对象仍在 LVGL 对象树中。
 * 2. 状态语义：返回 true 才允许绑定按钮、同步输入框、读取 tab 状态。
 * 3. 边界保护：切屏动画 auto_del=true 时旧页可能已释放，必须避免继续访问旧控件。 */
static bool Modulasion_LCD_IsScreenReady(void)
{
  /* 步骤1：先判断当前活动页，切走后不再进行调制页控件读写。 */
  if (lv_scr_act() != ui->screen_1_4)
  {
    return false;
  }

  /* 步骤2：再判断 screen_1_4 对象有效性，避免访问已经被 LVGL 删除的旧页面。 */
  if (!MAIN_LCD_IsObjValid(ui->screen_1_4))
  {
    return false;
  }

  return true;
}

/* 判断调制页 tabview 是否可安全访问：
 * 1. 函数作用：保护 lv_tabview_get_tab_act()、lv_obj_add_event_cb() 等直接 LVGL 调用。
 * 2. 输入输出：无参数，返回 true 表示 screen_1_4_tabview_1 当前有效。
 * 3. 使用场景：进入调制页绑定事件、离开调制页保存输入、tab 切换回调。 */
static bool Modulasion_LCD_IsTabviewReady(void)
{
  if (!MAIN_LCD_IsObjValid(ui->screen_1_4_tabview_1))
  {
    return false;
  }

  return true;
}

/* 整数范围钳位：
 * 1. 输入 value 是界面解析出的有符号值。
 * 2. min_value/max_value 是允许显示和下发的边界。
 * 3. 返回值保证落在范围内，给所有输入框复用。 */
static int32_t Modulasion_LCD_ClampInt(int32_t value, int32_t min_value, int32_t max_value)
{
  if (value < min_value)
  {
    value = min_value;
  }
  if (value > max_value)
  {
    value = max_value;
  }
  return value;
}

/* 读取并回写整数输入框：
 * 1. 先用 MAIN_LCD_ReadInt() 读取文本，解析失败就用 fallback。
 * 2. 再做边界钳位，避免负数或过大值进入硬件驱动。
 * 3. 最后把钳位后的值写回界面，让显示值和真实下发值一致。 */
static uint32_t Modulasion_LCD_ReadIntClamped(lv_obj_t *ta, uint32_t fallback, uint32_t min_value, uint32_t max_value)
{
  int32_t value;

  value = MAIN_LCD_ReadInt(ta, (int32_t)fallback);    //读取ta的值
  value = Modulasion_LCD_ClampInt(value, (int32_t)min_value, (int32_t)max_value); //钳位
  MAIN_LCD_WriteInt(ta, value);                       //写回ta

  return (uint32_t)value;
}

/* 调整整数输入框：
 * 1. increase 为 true 时加 step，为 false 时减 step。
 * 2. 调整后立即钳位并写回界面。
 * 3. 这里只改界面值，不立即下发硬件，用户按“确定”后统一执行。 */
static void Modulasion_LCD_AdjustIntField(lv_obj_t *ta, uint32_t fallback, uint32_t step, uint32_t min_value, uint32_t max_value, bool increase)
{
  int32_t value;

  value = MAIN_LCD_ReadInt(ta, (int32_t)fallback);
  if (increase)
  {
    value += (int32_t)step;
  }
  else
  {
    value -= (int32_t)step;
  }

  value = Modulasion_LCD_ClampInt(value, (int32_t)min_value, (int32_t)max_value);
  MAIN_LCD_WriteInt(ta, value);
}

/* 解析 MHz 一位小数输入框：
 * 1. 界面文本如 "110.0"，显示单位是 MHz。
 * 2. 内部返回 kHz，方便 0.1MHz 直接对应 100kHz 步进。
 * 3. 若文本为空或没有数字，返回 fallback_khz，避免错误文本影响硬件输出。 */
static uint32_t Modulasion_LCD_ReadCarrierKHz(lv_obj_t *ta, uint32_t fallback_khz)
{
  const char *text;
  uint32_t whole_mhz = 0u;
  uint32_t tenth_mhz = 0u;
  uint8_t found_digit = 0u;
  uint8_t after_dot = 0u;
  uint8_t tenth_done = 0u;

  if (!MAIN_LCD_IsObjValid(ta))
  {
    return fallback_khz;
  }

  text = lv_textarea_get_text(ta);
  if (text == NULL)
  {
    return fallback_khz;
  }

  while (*text != '\0')
  {
    if ((*text >= '0') && (*text <= '9'))
    {
      found_digit = 1u;
      if (after_dot == 0u)
      {
        whole_mhz = (whole_mhz * 10u) + (uint32_t)(*text - '0');
      }
      else if (tenth_done == 0u)
      {
        tenth_mhz = (uint32_t)(*text - '0');
        tenth_done = 1u;
      }
    }
    else if (*text == '.')
    {
      after_dot = 1u;
    }
    text++;
  }

  if (found_digit == 0u)
  {
    return fallback_khz;
  }

  return (whole_mhz * 1000u) + (tenth_mhz * 100u);
}

/* 写回 MHz 一位小数：
 * 1. 输入 carrier_khz 是内部统一使用的 kHz。
 * 2. 输出文本固定为 X.Y，和 GUI Guider 初始值 "110.0" 风格一致。
 * 3. 若控件为空或已经失效，直接返回，避免页面对象重建/删除时访问悬空指针。 */
static void Modulasion_LCD_WriteCarrierKHz(lv_obj_t *ta, uint32_t carrier_khz)
{
  char buf[24];
  uint32_t whole_mhz;
  uint32_t tenth_mhz;

  if (!MAIN_LCD_IsObjValid(ta))
  {
    return;
  }

  whole_mhz = carrier_khz / 1000u;
  tenth_mhz = (carrier_khz % 1000u) / 100u;
  lv_snprintf(buf, sizeof(buf), "%lu.%lu", (unsigned long)whole_mhz, (unsigned long)tenth_mhz);
  lv_textarea_set_text(ta, buf);
}

/* kHz 转 Hz：
 * 1. 页面所有频率/速率文本都以 kHz 保存。
 * 2. AD9959 驱动接口以 Hz 为单位。
 * 3. 这里保留溢出保护，防止后续放宽输入范围后乘法绕回。 */
static uint32_t Modulasion_LCD_KHzToHz(uint32_t value_khz)
{
  if (value_khz > (0xFFFFFFFFu / 1000u))
  {
    return 0xFFFFFFFFu;
  }
  return value_khz * 1000u;
}

/* 数字调制速率换算：
 * 1. 你定义的界面 10kHz 表示完整方波频率 10kHz。
 * 2. 一个完整方波周期包含高、低两个码元，所以驱动 tick 速率必须乘 2。
 * 3. 返回值单位 Hz，直接传给 AD9959_Start2ASK/FSK/PSK_Config()。 */
static uint32_t Modulasion_LCD_RateKHzToSymbolHz(uint32_t rate_khz)
{
  uint32_t rate_hz;

  rate_hz = Modulasion_LCD_KHzToHz(rate_khz);
  if (rate_hz > (0xFFFFFFFFu / 2u))
  {
    return 0xFFFFFFFFu;
  }

  return rate_hz * 2u;
}

/* 停止本页面输出：
 * 1. 先停止 AD9959 调制状态，避免 TIM2 继续翻转 P0。
 * 2. 再把 CH1/CH0 都写成 0Hz、0幅度，确保离开页面后没有残留输出。
 * 3. 最后清运行标志，后续离页轮询不会重复停硬件。 */
static void Modulasion_LCD_StopAllOutputs(void)
{
  AD9959_StopModulation();
  AD9959_setsine(CH1, 0u, 0u, MOD_LCD_PHASE_0);
  AD9959_setsine(CH0, 0u, 0u, MOD_LCD_PHASE_0);
	AD9959_setsine(CH2, 0u, 0u, MOD_LCD_PHASE_0);
  AD9959_setsine(CH3, 0u, 0u, MOD_LCD_PHASE_0);
	HAL_DAC_Stop(&hdac1, DAC_CHANNEL_2);
	RDA5820_FM_TX_Stop();
  g_output_running = false;
}

/* 获取当前 tab 对应的调制模式：
 * 1. GUI Guider 创建 tab 的顺序是 AM/FM/ASK/FSK/PSK。
 * 2. LVGL 返回的 tab 序号从 0 开始。
 * 3. 异常情况下默认按 AM 处理，避免返回未定义模式。 */
static mod_lcd_mode_t Modulasion_LCD_GetActiveMode(void)
{
  uint16_t tab_index;

  /* 步骤1：tabview 是调制页的模式来源，若页面正在切换或已删除，统一回退 AM。 */
  if (!Modulasion_LCD_IsTabviewReady())
  {
    return MOD_LCD_MODE_AM;
  }

  tab_index = lv_tabview_get_tab_act(ui->screen_1_4_tabview_1);
  if (tab_index == 1u)
  {
    return MOD_LCD_MODE_FM;
  }
  if (tab_index == 2u)
  {
    return MOD_LCD_MODE_ASK;
  }
  if (tab_index == 3u)
  {
    return MOD_LCD_MODE_FSK;
  }
  if (tab_index == 4u)
  {
    return MOD_LCD_MODE_PSK;
  }

  return MOD_LCD_MODE_AM;
}

/* 获取某个模式的“基带频率/调制速率”输入框：
 * 1. AM/FM 显示为基带频率，ASK/FSK/PSK 显示为数字调制速率。
 * 2. 五个字段共用 g_shared_rate_khz，只是 GUI Guider 生成了五个独立 textarea。
 * 3. 异常模式回退 AM 输入框，避免返回空导致后续无法读取当前值。 */
static lv_obj_t *Modulasion_LCD_GetRateField(mod_lcd_mode_t mode)
{
  if (mode == MOD_LCD_MODE_FM)
  {
    return ui->screen_1_4_ta_4;
  }
  if (mode == MOD_LCD_MODE_ASK)
  {
    return ui->screen_1_4_ta_7;
  }
  if (mode == MOD_LCD_MODE_FSK)
  {
    return ui->screen_1_4_ta_10;
  }
  if (mode == MOD_LCD_MODE_PSK)
  {
    return ui->screen_1_4_ta_13;
  }

  return ui->screen_1_4_ta_1;
}

/* 获取某个模式的“载波频率”输入框：
 * 1. 五个 tab 的载波都用 g_shared_carrier_khz 保存，单位统一为 kHz。
 * 2. 界面仍按 MHz 一位小数显示，例如 120000kHz 显示为 120.0。
 * 3. 异常模式回退 AM 载波输入框，保证确认下发时有确定来源。 */
static lv_obj_t *Modulasion_LCD_GetCarrierField(mod_lcd_mode_t mode)
{
  if (mode == MOD_LCD_MODE_FM)
  {
    return ui->screen_1_4_ta_5;
  }
  if (mode == MOD_LCD_MODE_ASK)
  {
    return ui->screen_1_4_ta_8;
  }
  if (mode == MOD_LCD_MODE_FSK)
  {
    return ui->screen_1_4_ta_11;
  }
  if (mode == MOD_LCD_MODE_PSK)
  {
    return ui->screen_1_4_ta_14;
  }

  return ui->screen_1_4_ta_2;
}

/* 把共享基带/速率写回所有 tab：
 * 1. 触发条件：按钮调整、tab 切换、确认下发、首次进入页面。
 * 2. 执行动作：五个模式的第一参数输入框全部显示同一个 g_shared_rate_khz。
 * 3. 预期结果：用户在任意 tab 改速率，切到其它 tab 不需要重新输入。 */
static void Modulasion_LCD_WriteSharedRateToAll(void)
{
  uint8_t i;
  lv_obj_t *rate_fields[5] =
  {
    ui->screen_1_4_ta_1,
    ui->screen_1_4_ta_4,
    ui->screen_1_4_ta_7,
    ui->screen_1_4_ta_10,
    ui->screen_1_4_ta_13
  };

  for (i=0u; i<(sizeof(rate_fields)/sizeof(rate_fields[0])); i++)
  {
    MAIN_LCD_WriteInt(rate_fields[i], (int32_t)g_shared_rate_khz);
  }
}

/* 把共享载波写回所有 tab：
 * 1. 触发条件：任意载波 +/-、tab 切换、确认下发、首次进入页面。
 * 2. 执行动作：五个模式的载波输入框全部显示同一个 g_shared_carrier_khz。
 * 3. 显示规则：内部 kHz，界面 MHz 一位小数，避免浮点运算和显示抖动。 */
static void Modulasion_LCD_WriteSharedCarrierToAll(void)
{
  uint8_t i;
  lv_obj_t *carrier_fields[5] =
  {
    ui->screen_1_4_ta_2,
    ui->screen_1_4_ta_5,
    ui->screen_1_4_ta_8,
    ui->screen_1_4_ta_11,
    ui->screen_1_4_ta_14
  };

  for (i=0u; i<(sizeof(carrier_fields)/sizeof(carrier_fields[0])); i++)
  {
    Modulasion_LCD_WriteCarrierKHz(carrier_fields[i], g_shared_carrier_khz);
  }
}

/* 同步两个共享字段到全部输入框：
 * 1. 本函数只负责界面显示同步，不下发 AD9959/RDA5820。
 * 2. 共享字段已经在调用前完成钳位，写回时不再重复判断。
 * 3. 这样 AM/FM/ASK/FSK/PSK 的共同参数始终保持肉眼可见的一致。 */
static void Modulasion_LCD_WriteSharedFieldsToAll(void)
{
  Modulasion_LCD_WriteSharedRateToAll();
  Modulasion_LCD_WriteSharedCarrierToAll();
}

/* 从指定模式读取共享字段：
 * 1. tab 切换前读取旧 tab，确认前读取当前 tab，捕获用户手动输入。
 * 2. 基带/速率按 0~MOD_LCD_RATE_MAX_KHZ 钳位；载波按 0~MOD_LCD_CARRIER_MAX_KHZ 钳位。
 * 3. 读取后只更新共享变量，是否写回全部 tab 由调用者决定，避免重复刷界面。 */
static void Modulasion_LCD_CaptureSharedFieldsFromMode(mod_lcd_mode_t mode)
{
  g_shared_rate_khz = Modulasion_LCD_ReadIntClamped(Modulasion_LCD_GetRateField(mode),
                                                    g_shared_rate_khz,
                                                    0u,
                                                    MOD_LCD_RATE_MAX_KHZ);
  g_shared_carrier_khz = Modulasion_LCD_ReadCarrierKHz(Modulasion_LCD_GetCarrierField(mode),
                                                       g_shared_carrier_khz);
  if (g_shared_carrier_khz > MOD_LCD_CARRIER_MAX_KHZ)
  {
    g_shared_carrier_khz = MOD_LCD_CARRIER_MAX_KHZ;
  }
}

/* 调整共享基带/速率：
 * 1. 先读取当前 tab 的输入框，避免用户手动输入后按 +/- 时覆盖掉新值。
 * 2. 再按 10kHz 步进加减，并钳位到 0~MOD_LCD_RATE_MAX_KHZ。
 * 3. 最后立即写回五个 tab，实现“任意页面调整，其它页面马上同步”。 */
static void Modulasion_LCD_AdjustSharedRate(bool increase)
{
  int32_t value;

  Modulasion_LCD_CaptureSharedFieldsFromMode(Modulasion_LCD_GetActiveMode());
  value = (int32_t)g_shared_rate_khz;
  if (increase)
  {
    value += (int32_t)MOD_LCD_RATE_STEP_KHZ;
  }
  else
  {
    value -= (int32_t)MOD_LCD_RATE_STEP_KHZ;
  }

  value = Modulasion_LCD_ClampInt(value, 0, (int32_t)MOD_LCD_RATE_MAX_KHZ);
  g_shared_rate_khz = (uint32_t)value;
  Modulasion_LCD_WriteSharedFieldsToAll();
}

/* 调整共享载波：
 * 1. 先读取当前 tab 的载波文本，支持用户手动输入 120.0 后继续按 +/-。
 * 2. 再按 100kHz 步进加减，内部单位保持 kHz。
 * 3. 最后同步五个载波输入框，确保切换调制类型时不用重新输入载波。 */
static void Modulasion_LCD_AdjustSharedCarrier(bool increase)
{
  Modulasion_LCD_CaptureSharedFieldsFromMode(Modulasion_LCD_GetActiveMode());
  if (increase)
  {
    if (g_shared_carrier_khz <= (MOD_LCD_CARRIER_MAX_KHZ - MOD_LCD_CARRIER_STEP_KHZ))
    {
      g_shared_carrier_khz += MOD_LCD_CARRIER_STEP_KHZ;
    }
    else
    {
      g_shared_carrier_khz = MOD_LCD_CARRIER_MAX_KHZ;
    }
  }
  else
  {
    if (g_shared_carrier_khz >= MOD_LCD_CARRIER_STEP_KHZ)
    {
      g_shared_carrier_khz -= MOD_LCD_CARRIER_STEP_KHZ;
    }
    else
    {
      g_shared_carrier_khz = 0u;
    }
  }

  Modulasion_LCD_WriteSharedFieldsToAll();
}

/* 读取单个数据按钮的 bit 值：
 * 1. 数据按钮实际是 LVGL button + label，真正的 0/1 存在 label 文本里。
 * 2. 文本首字符为 '1' 就按 1 处理，其它情况统一按 0 处理。
 * 3. 这样按钮文本异常、为空或控件未创建时，都不会写出随机 bit。 */
static uint8_t Modulasion_LCD_ReadBitLabel(lv_obj_t *label)
{
  const char *text;

  if (!MAIN_LCD_IsObjValid(label))
  {
    return 0u;
  }

  text = lv_label_get_text(label);
  if ((text != NULL) && (text[0] == '1'))
  {
    return 1u;
  }

  return 0u;
}

/* 写回单个数据按钮的 bit 文本：
 * 1. bit 为 0 时显示 "0"，非 0 时显示 "1"。
 * 2. 本函数只改界面文本，不直接下发 AD9959，避免误触按钮就改变正在输出的波形。
 * 3. 控件为空或已被自动删除时直接返回，保护 GUI Guider 对象生命周期切换。 */
static void Modulasion_LCD_WriteBitLabel(lv_obj_t *label, uint8_t bit)
{
  if (!MAIN_LCD_IsObjValid(label))
  {
    return;
  }

  lv_label_set_text(label, (bit == 0u) ? "0" : "1");
}

/* 切换单个数据按钮：
 * 1. 点击按钮时读取当前 label 文本。
 * 2. 当前为 0 就改成 1，当前为 1 就改成 0。
 * 3. 只更新界面显示，真正码型在“确认”时统一读取并写入 AD9959。 */
static void Modulasion_LCD_ToggleBitLabel(lv_obj_t *label)
{
  uint8_t bit;

  bit = Modulasion_LCD_ReadBitLabel(label);
  Modulasion_LCD_WriteBitLabel(label, (bit == 0u) ? 1u : 0u);
}

/* 读取 8 个数据按钮：
 * 1. 调用者按屏幕从左到右传入 8 个 label。
 * 2. bits[0] 对应最左边按钮，bits[7] 对应最右边按钮。
 * 3. 输出数组只保存 0/1，直接交给 AD9959_SetModBits() 使用。 */
static void Modulasion_LCD_ReadBitLabels(uint8_t bits[MOD_LCD_DIGITAL_BIT_COUNT],
                                         lv_obj_t *label_0, lv_obj_t *label_1,
                                         lv_obj_t *label_2, lv_obj_t *label_3,
                                         lv_obj_t *label_4, lv_obj_t *label_5,
                                         lv_obj_t *label_6, lv_obj_t *label_7)
{
  uint8_t i;
  lv_obj_t *labels[MOD_LCD_DIGITAL_BIT_COUNT] =
  {
    label_0, label_1, label_2, label_3,
    label_4, label_5, label_6, label_7
  };

  if (bits == NULL)
  {
    return;
  }

  for (i=0u; i<MOD_LCD_DIGITAL_BIT_COUNT; i++)
  {
    bits[i] = Modulasion_LCD_ReadBitLabel(labels[i]);
  }
}

/* 按当前数字调制模式读取对应 tab 的 8bit：
 * 1. ASK 读取 btn_49~btn_56，FSK 读取 btn_33~btn_40，PSK 读取 btn_41~btn_48。
 * 2. 顺序固定为屏幕从左到右，不按 GUI Guider 创建顺序，避免 FSK/PSK 右侧按钮顺序反掉。
 * 3. 非数字模式不会调用本函数；若误调用，则全部回退为 0，避免沿用旧码型。 */
static void Modulasion_LCD_ReadModeBits(mod_lcd_mode_t mode, uint8_t bits[MOD_LCD_DIGITAL_BIT_COUNT])
{
  uint8_t i;

  if (bits == NULL)
  {
    return;
  }

  if (mode == MOD_LCD_MODE_ASK)
  {
    Modulasion_LCD_ReadBitLabels(bits,
                                 ui->screen_1_4_btn_49_label, ui->screen_1_4_btn_50_label,
                                 ui->screen_1_4_btn_51_label, ui->screen_1_4_btn_52_label,
                                 ui->screen_1_4_btn_53_label, ui->screen_1_4_btn_54_label,
                                 ui->screen_1_4_btn_55_label, ui->screen_1_4_btn_56_label);
    return;
  }

  if (mode == MOD_LCD_MODE_FSK)
  {
    Modulasion_LCD_ReadBitLabels(bits,
                                 ui->screen_1_4_btn_33_label, ui->screen_1_4_btn_34_label,
                                 ui->screen_1_4_btn_35_label, ui->screen_1_4_btn_36_label,
                                 ui->screen_1_4_btn_37_label, ui->screen_1_4_btn_38_label,
                                 ui->screen_1_4_btn_39_label, ui->screen_1_4_btn_40_label);
    return;
  }

  if (mode == MOD_LCD_MODE_PSK)
  {
    Modulasion_LCD_ReadBitLabels(bits,
                                 ui->screen_1_4_btn_41_label, ui->screen_1_4_btn_42_label,
                                 ui->screen_1_4_btn_43_label, ui->screen_1_4_btn_44_label,
                                 ui->screen_1_4_btn_45_label, ui->screen_1_4_btn_46_label,
                                 ui->screen_1_4_btn_47_label, ui->screen_1_4_btn_48_label);
    return;
  }

  for (i=0u; i<MOD_LCD_DIGITAL_BIT_COUNT; i++)
  {
    bits[i] = 0u;
  }
}

/* 启动当前调制输出：
 * 1. 确认前先读取当前 tab 的共享字段，保证手动输入值参与本次下发。
 * 2. 五种模式统一使用 g_shared_rate_khz/g_shared_carrier_khz，避免切换模式后重复输入。
 * 3. 第三个特征参数仍按各模式独立读取：AM 深度、FM 频偏、ASK 低幅度、FSK 跳频、PSK 相位。 */
static void Modulasion_LCD_StartOutput(mod_lcd_mode_t mode)
{
  uint32_t modulation_khz;
  uint32_t carrier_khz;
  uint32_t rate_khz;
  uint32_t symbol_rate_hz;
  uint32_t hop_khz;
  uint32_t value;
  uint16_t am_depth_percent;
  uint16_t am_baseband_amp;
  uint16_t fm_set_value;
  RDA5820_Status_t rda_status;
  uint8_t mod_bits[MOD_LCD_DIGITAL_BIT_COUNT];

  /* 步骤0：确认调制页和 tabview 仍有效。
   * 目的：用户切屏动画过程中若旧按钮事件延迟到达，直接忽略，避免读写已删除控件。 */
  if (!Modulasion_LCD_IsScreenReady() || !Modulasion_LCD_IsTabviewReady())
  {
    return;
  }

  /* 步骤1：先捕获当前 tab 的手动输入，再同步所有 tab，让显示值和真实下发值一致。 */
  Modulasion_LCD_CaptureSharedFieldsFromMode(mode);
  Modulasion_LCD_WriteSharedFieldsToAll();
  modulation_khz = g_shared_rate_khz;
  rate_khz = g_shared_rate_khz;
  carrier_khz = g_shared_carrier_khz;

  /* 步骤2：停止旧状态，保证跨模式切换或参数重下发时没有残留 TIM2/profile 配置。 */
  Modulasion_LCD_StopAllOutputs();

  if (mode == MOD_LCD_MODE_AM)
  {
    /* 步骤3：AM 使用共享基带和共享载波，第三参数作为“调制深度百分比”。
     * 1. ta_3 的单位是 0~100%，不是 AD9959 原始幅值字。
     * 2. 读取后先按最近 10% 档归一化并写回界面，让用户看到真实使用的打点档位。
     * 3. 再通过 MY_S_Analy 的 AM 深度打点表换算 CH3 基带幅值，保证调制度按实测表下发。 */
    am_depth_percent = (uint16_t)Modulasion_LCD_ReadIntClamped(ui->screen_1_4_ta_3,
                                                               MOD_LCD_DEFAULT_AM_DEPTH,
                                                               MOD_LCD_AM_DEPTH_MIN,
                                                               MOD_LCD_AM_DEPTH_MAX);
    am_depth_percent = MY_S_Analy_NormalizeAMDepth(am_depth_percent);
    MAIN_LCD_WriteInt(ui->screen_1_4_ta_3, (int32_t)am_depth_percent);
    am_baseband_amp = MY_S_Analy_AMDepthToBasebandAmp(am_depth_percent);
    AD9959_setsine(CH3, Modulasion_LCD_KHzToHz(modulation_khz), am_baseband_amp, MOD_LCD_PHASE_0);//输出基带
		AD9959_setsine(CH2, Modulasion_LCD_KHzToHz(carrier_khz), 230, MOD_LCD_PHASE_0);   //输出载波
		HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
    HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 300);                    //输出直流
		/* 步骤4：AM 启动时把 PE43703 固定到一个保守衰减值，避免继承 PSK 切换后留下的 0dB 状态。
		 * 这样无论是上电直接进 AM，还是先点 PSK 再切 AM，AM 的输出都会回到同一个基准幅度。 */
		PE43703_WriteDouble(5);
		HAL_GPIO_WritePin(Relay_1_GPIO_Port,Relay_1_Pin,0);                               //0 AM 1 FM
		HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,0);                               //1 SK 0 M
		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,1);
    MAIN_LCD_ShowPopup("AM CH1 OK");
  }
  else if (mode == MOD_LCD_MODE_FM)
  {
    /* 步骤4：FM 使用共享基带和共享载波；ta_6 表示“希望频谱仪看到的真实频偏 kHz”。
     * 1. 先把 ta_6 钳位到 0~100kHz 并写回界面，保证显示值就是本次真实目标值。
     * 2. 再通过 MY_S_Analy 的实测比例换算为 RDA5820_FM_TX_Set2Gain() 的第二参数。
     * 3. 最新打点条件固定为 CH1 幅值 845、CH3 幅值 500、ADC=0、PGA=3；例如 ta_6=75 时 set_value=45。 */
    value = Modulasion_LCD_ReadIntClamped(ui->screen_1_4_ta_6, MOD_LCD_DEFAULT_FM_DEV_KHZ, 0u, MOD_LCD_DEV_MAX_KHZ);
    value = MY_S_Analy_NormalizeFMDeviation((uint16_t)value);
    MAIN_LCD_WriteInt(ui->screen_1_4_ta_6, (int32_t)value);
    fm_set_value = MY_S_Analy_FMDeviationToRdaSetValue((uint16_t)value);
    AD9959_setsine(CH1, 0u, 0u, MOD_LCD_PHASE_0);                    //先静音基带，保护 RDA5820 启动过程
		rda_status = RDA5820_FM_TX_Set2Gain(80000,fm_set_value,0,3);     //载波 80MHz，第二参数由真实频偏换算得到
		if (rda_status != RDA5820_OK)
		{
			AD9959_setsine(CH1, 0u, 0u, MOD_LCD_PHASE_0);                  //失败时保持基带静音，避免输出异常宽频谱
			MAIN_LCD_ShowPopup("FM TX FAIL");
			return;
		}
    AD9959_setsine(CH1, Modulasion_LCD_KHzToHz(modulation_khz), MOD_LCD_FM_BASEBAND_AMP, MOD_LCD_PHASE_0);//确认 RDA 稳定后再输出基带
		AD9959_setsine(CH3, (carrier_khz*1000)-80000000,500, 0); //打本振，幅值按最新 FM 频偏打点条件固定为 500
		PE43703_WriteDouble(5);
    HAL_GPIO_WritePin(Relay_1_GPIO_Port,Relay_1_Pin,1);
		HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,0);
		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,1);
		
		MAIN_LCD_ShowPopup("FM CH1 OK");
  }
  else if (mode == MOD_LCD_MODE_ASK)
  {
    /* 步骤5：ASK 使用共享速率和共享载波；低幅度比例仍读取 ASK 自己的第三参数。 */
    value = Modulasion_LCD_ReadIntClamped(ui->screen_1_4_ta_9, MOD_LCD_DEFAULT_ASK_LOW_PERCENT, 0u, MOD_LCD_PERCENT_MAX);//深度
    symbol_rate_hz = Modulasion_LCD_RateKHzToSymbolHz(rate_khz);
    /* 步骤5.1：确认时才读取 ASK 数据按钮，保证单独点 0/1 不会立刻影响正在输出的码型。 */
    Modulasion_LCD_ReadModeBits(MOD_LCD_MODE_ASK, mod_bits);
    AD9959_SetModBits(mod_bits);
    AD9959_Start2ASK_Config(Modulasion_LCD_KHzToHz(carrier_khz), (uint16_t)value, symbol_rate_hz);  //输出
    HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,1);
		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,0);
		PE43703_WriteDouble(5);
		MAIN_LCD_ShowPopup("ASK CH0 OK");
  }
  else if (mode == MOD_LCD_MODE_FSK)
  {
    /* 步骤6：FSK 使用共享速率和共享载波；跳频量仍读取 FSK 自己的第三参数。 */
    hop_khz = Modulasion_LCD_ReadIntClamped(ui->screen_1_4_ta_12, MOD_LCD_DEFAULT_FSK_HOP_KHZ, 0u, MOD_LCD_HOP_MAX_KHZ);
    symbol_rate_hz = Modulasion_LCD_RateKHzToSymbolHz(rate_khz);
    /* 步骤6.1：确认时读取 FSK 当前 8bit，再交给 AD9959 的 P0 profile 切换逻辑循环输出。 */
    Modulasion_LCD_ReadModeBits(MOD_LCD_MODE_FSK, mod_bits);
    AD9959_SetModBits(mod_bits);
    AD9959_Start2FSK_Config(Modulasion_LCD_KHzToHz(carrier_khz), Modulasion_LCD_KHzToHz(hop_khz), symbol_rate_hz);//输出
    HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,1);
		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,0);
		PE43703_WriteDouble(5);
		MAIN_LCD_ShowPopup("FSK CH0 OK");
  }
  else
  {
    /* 步骤7：PSK 使用共享速率和共享载波；相位角仍读取 PSK 自己的第三参数。 */
    value = Modulasion_LCD_ReadIntClamped(ui->screen_1_4_ta_15, MOD_LCD_DEFAULT_PHASE_DEG, 0u, MOD_LCD_PHASE_MAX_DEG);
    symbol_rate_hz = Modulasion_LCD_RateKHzToSymbolHz(rate_khz);
    /* 步骤7.1：确认时读取 PSK 当前 8bit；bit=0 输出 0 度，bit=1 输出设定相位。 */
    Modulasion_LCD_ReadModeBits(MOD_LCD_MODE_PSK, mod_bits);
    AD9959_SetModBits(mod_bits);
    AD9959_Start2PSK_Config(Modulasion_LCD_KHzToHz(carrier_khz), (uint16_t)value, symbol_rate_hz);//输出
    HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,1);
		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,0);
		PE43703_WriteDouble(5);
		MAIN_LCD_ShowPopup("PSK CH0 OK");
  }

  /* 步骤8：确认本页面已经启动过输出；离开 screen_1_4 时服务函数会据此自动停止。 */
  g_output_running = true;
}

/* 处理所有 +/- 按钮：
 * 1. 每个按钮通过 user_data 传入动作码。
 * 2. 基带/速率和载波改为共享调整，调整后立即同步五个 tab。
 * 3. 第三个特征参数仍按各自输入框独立调整，真正硬件下发统一由确认按钮完成。 */
static void Modulasion_LCD_AdjustValue(mod_lcd_action_t action)
{
  switch (action)
  {
    case MOD_LCD_ACT_AM_MOD_INC:
    case MOD_LCD_ACT_FM_MOD_INC:
    case MOD_LCD_ACT_ASK_RATE_INC:
    case MOD_LCD_ACT_FSK_RATE_INC:
    case MOD_LCD_ACT_PSK_RATE_INC:
      Modulasion_LCD_AdjustSharedRate(true);
      break;

    case MOD_LCD_ACT_AM_MOD_DEC:
    case MOD_LCD_ACT_FM_MOD_DEC:
    case MOD_LCD_ACT_ASK_RATE_DEC:
    case MOD_LCD_ACT_FSK_RATE_DEC:
    case MOD_LCD_ACT_PSK_RATE_DEC:
      Modulasion_LCD_AdjustSharedRate(false);
      break;

    case MOD_LCD_ACT_AM_CARRIER_INC:
    case MOD_LCD_ACT_FM_CARRIER_INC:
    case MOD_LCD_ACT_ASK_CARRIER_INC:
    case MOD_LCD_ACT_FSK_CARRIER_INC:
    case MOD_LCD_ACT_PSK_CARRIER_INC:
      Modulasion_LCD_AdjustSharedCarrier(true);
      break;

    case MOD_LCD_ACT_AM_CARRIER_DEC:
    case MOD_LCD_ACT_FM_CARRIER_DEC:
    case MOD_LCD_ACT_ASK_CARRIER_DEC:
    case MOD_LCD_ACT_FSK_CARRIER_DEC:
    case MOD_LCD_ACT_PSK_CARRIER_DEC:
      Modulasion_LCD_AdjustSharedCarrier(false);
      break;

    case MOD_LCD_ACT_AM_AMP_INC:
    case MOD_LCD_ACT_AM_AMP_DEC:
      Modulasion_LCD_AdjustIntField(ui->screen_1_4_ta_3, MOD_LCD_DEFAULT_AM_DEPTH, MOD_LCD_AM_DEPTH_STEP, MOD_LCD_AM_DEPTH_MIN, MOD_LCD_AM_DEPTH_MAX, action == MOD_LCD_ACT_AM_AMP_INC);
      break;

    case MOD_LCD_ACT_FM_DEV_INC:
    case MOD_LCD_ACT_FM_DEV_DEC:
      Modulasion_LCD_AdjustIntField(ui->screen_1_4_ta_6, MOD_LCD_DEFAULT_FM_DEV_KHZ, MOD_LCD_VALUE_STEP, 0u, MOD_LCD_DEV_MAX_KHZ, action == MOD_LCD_ACT_FM_DEV_INC);
      break;

    case MOD_LCD_ACT_ASK_PERCENT_INC:
    case MOD_LCD_ACT_ASK_PERCENT_DEC:
      Modulasion_LCD_AdjustIntField(ui->screen_1_4_ta_9, MOD_LCD_DEFAULT_ASK_LOW_PERCENT, MOD_LCD_VALUE_STEP, 0u, MOD_LCD_PERCENT_MAX, action == MOD_LCD_ACT_ASK_PERCENT_INC);
      break;

    case MOD_LCD_ACT_FSK_HOP_INC:
    case MOD_LCD_ACT_FSK_HOP_DEC:
      Modulasion_LCD_AdjustIntField(ui->screen_1_4_ta_12, MOD_LCD_DEFAULT_FSK_HOP_KHZ, MOD_LCD_VALUE_STEP, 0u, MOD_LCD_HOP_MAX_KHZ, action == MOD_LCD_ACT_FSK_HOP_INC);
      break;

    case MOD_LCD_ACT_PSK_PHASE_INC:
    case MOD_LCD_ACT_PSK_PHASE_DEC:
    default:
      Modulasion_LCD_AdjustIntField(ui->screen_1_4_ta_15, MOD_LCD_DEFAULT_PHASE_DEG, MOD_LCD_VALUE_STEP, 0u, MOD_LCD_PHASE_MAX_DEG, action == MOD_LCD_ACT_PSK_PHASE_INC);
      break;
  }
}

/* +/- 按钮回调：
 * 1. 只响应短按和长按重复事件。
 * 2. 从 user_data 取出动作码，再交给 Modulasion_LCD_AdjustValue()。
 * 3. 这样 30 个按钮共用一个回调，后续改步进只需要改动作处理表。 */
static void Modulasion_LCD_ActionEventCb(lv_event_t *e)
{
  uintptr_t packed;
  mod_lcd_action_t action;
  lv_event_code_t code;

  code = lv_event_get_code(e);
  /* 步骤1：该回调只服务 AM/FM/ASK/FSK/PSK 页面的参数 +/- 按钮。
   * 步骤2：短按只响应 SHORT_CLICKED，避免 LVGL 释放时的 CLICKED 再多执行一次。
   * 步骤3：长按先响应 LONG_PRESSED，再响应 LONG_PRESSED_REPEAT，实现连续步进。 */
  if ((code != LV_EVENT_SHORT_CLICKED) &&
      (code != LV_EVENT_LONG_PRESSED) &&
      (code != LV_EVENT_LONG_PRESSED_REPEAT))
  {
    return;
  }

  packed = (uintptr_t)lv_event_get_user_data(e);
  action = (mod_lcd_action_t)(packed & 0xFFu);
  Modulasion_LCD_AdjustValue(action);
}

/* 数据位按钮回调：
 * 1. 只响应普通点击事件，避免长按或释放事件造成一次点击切换多次。
 * 2. user_data 直接保存该按钮内部的 label 指针，回调里不需要再按控件名判断。
 * 3. 点击后只切换屏幕上的 0/1 文本，确认按钮才会真正写入 AD9959 码型。 */
static void Modulasion_LCD_BitEventCb(lv_event_t *e)
{
  lv_obj_t *label;

  if (lv_event_get_code(e) != LV_EVENT_CLICKED)
  {
    return;
  }

  label = (lv_obj_t *)lv_event_get_user_data(e);
  Modulasion_LCD_ToggleBitLabel(label);
}

/* 确认按钮回调：
 * 1. 读取当前 tab，确定 AM/FM/ASK/FSK/PSK 模式。
 */
static void Modulasion_LCD_ConfirmEventCb(lv_event_t *e)
{
  if (lv_event_get_code(e) != LV_EVENT_CLICKED)
  {
    return;
  }
  if (!Modulasion_LCD_IsScreenReady() || !Modulasion_LCD_IsTabviewReady())
  {
    return;
  }
  Modulasion_LCD_StartOutput(Modulasion_LCD_GetActiveMode());
}

/* tab 切换回调：
 * 1. LVGL 切换 AM/FM/ASK/FSK/PSK tab 时触发 VALUE_CHANGED。
 * 2. 先读取 g_last_mode 对应旧 tab 的手动输入，避免用户输入 120.0 后切页丢失。
 * 3. 再更新当前模式并同步全部输入框，让新 tab 立刻显示共享载波和共享基带/速率。 */
static void Modulasion_LCD_TabEventCb(lv_event_t *e)
{
  if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED)
  {
    return;
  }
  if (!Modulasion_LCD_IsScreenReady() || !Modulasion_LCD_IsTabviewReady())
  {
    return;
  }

  Modulasion_LCD_CaptureSharedFieldsFromMode(g_last_mode);
  g_last_mode = Modulasion_LCD_GetActiveMode();
  Modulasion_LCD_WriteSharedFieldsToAll();
}

/* 绑定调制页按钮事件：
 * 1. btn_2 是页面右上角“确定”按钮。
 * 2. 各 tab 内三组 +/- 按钮分别对应调制频率/速率、载波、第三参数。
 * 3. tabview 绑定 VALUE_CHANGED，用于切页时捕获手动输入并同步共享字段。
 * 4. 参数 +/- 使用 MAIN_LCD_BindRepeatButton()，短按一次、长按连续步进。
 * 5. ASK/FSK/PSK 数据按钮使用 MAIN_LCD_BindClick()，每次点击只切换一次 0/1 文本。 */
static void Modulasion_LCD_BindEvents(void)
{
  if (!Modulasion_LCD_IsTabviewReady())
  {
    return;
  }

  MAIN_LCD_BindClick(ui->screen_1_4_btn_2, Modulasion_LCD_ConfirmEventCb, NULL);
  lv_obj_remove_event_cb(ui->screen_1_4_tabview_1, Modulasion_LCD_TabEventCb);
  lv_obj_add_event_cb(ui->screen_1_4_tabview_1, Modulasion_LCD_TabEventCb, LV_EVENT_VALUE_CHANGED, NULL);
  //AM
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_3, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_AM_MOD_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_6, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_AM_MOD_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_4, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_AM_CARRIER_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_8, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_AM_CARRIER_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_5, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_AM_AMP_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_7, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_AM_AMP_DEC);
  //FM
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_9, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FM_MOD_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_12, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FM_MOD_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_10, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FM_CARRIER_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_13, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FM_CARRIER_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_11, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FM_DEV_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_14, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FM_DEV_DEC);
  //ASK
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_15, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_ASK_RATE_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_18, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_ASK_RATE_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_16, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_ASK_CARRIER_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_19, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_ASK_CARRIER_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_17, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_ASK_PERCENT_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_20, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_ASK_PERCENT_DEC);
  /* ASK 数据位按钮：左到右绑定 btn_49~btn_56，点击只切换对应 label 的 0/1。 */
  MAIN_LCD_BindClick(ui->screen_1_4_btn_49, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_49_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_50, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_50_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_51, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_51_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_52, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_52_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_53, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_53_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_54, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_54_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_55, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_55_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_56, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_56_label);
  //FSK
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_21, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FSK_RATE_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_24, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FSK_RATE_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_22, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FSK_CARRIER_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_25, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FSK_CARRIER_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_23, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FSK_HOP_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_26, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_FSK_HOP_DEC);
  /* FSK 数据位按钮：虽然 generated 创建顺序中 40~37 在前，这里仍按屏幕左到右绑定 33~40。 */
  MAIN_LCD_BindClick(ui->screen_1_4_btn_33, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_33_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_34, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_34_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_35, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_35_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_36, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_36_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_37, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_37_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_38, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_38_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_39, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_39_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_40, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_40_label);
	//PSK
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_27, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_PSK_RATE_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_30, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_PSK_RATE_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_28, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_PSK_CARRIER_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_31, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_PSK_CARRIER_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_29, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_PSK_PHASE_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_4_btn_32, Modulasion_LCD_ActionEventCb, (void *)(uintptr_t)MOD_LCD_ACT_PSK_PHASE_DEC);
  /* PSK 数据位按钮：左到右读取 btn_41~btn_48，确认后写入相同的 AD9959 码型缓冲。 */
  MAIN_LCD_BindClick(ui->screen_1_4_btn_41, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_41_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_42, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_42_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_43, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_43_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_44, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_44_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_45, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_45_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_46, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_46_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_47, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_47_label);
  MAIN_LCD_BindClick(ui->screen_1_4_btn_48, Modulasion_LCD_BitEventCb, ui->screen_1_4_btn_48_label);
}

/* LVGL 调制控制页服务入口：
 * 1. 不在 screen_1_4：若刚离开调制页并且本页启动过输出，就自动停止 CH0/CH1。
 * 2. 在 screen_1_4：首次进入时绑定按钮，后续 5ms 轮询不重复绑定。
 * 3. 本函数只放业务调度，不修改 GUI Guider generated 文件，也不改 .ioc。 */
void Modulasion_LCD_UI_Service(void)
{
  bool on_screen_1_4;

  on_screen_1_4 = Modulasion_LCD_IsScreenReady();
  if (!on_screen_1_4)
  {
    if (g_was_on_screen_1_4)
    {
      /* 步骤1：离开调制页前先保存最后所在 tab 的手动输入。
       * 目的：旧页面仍有效时才保存；若已被 LVGL 自动删除，则跳过控件读写避免 stale pointer。 */
      if (Modulasion_LCD_IsTabviewReady())
      {
        Modulasion_LCD_CaptureSharedFieldsFromMode(g_last_mode);
      }
      if (g_output_running)
      {
        Modulasion_LCD_StopAllOutputs();
      }
      g_events_bound = false;
    }

    g_was_on_screen_1_4 = false;
    return;
  }

  g_was_on_screen_1_4 = true;

  if (!Modulasion_LCD_IsTabviewReady())
  {
    return;
  }

  if (!g_events_bound)
  {
    Modulasion_LCD_BindEvents();
    g_events_bound = true;
    /* 步骤2：首次进入或重新进入 screen_1_4 时，同步共享字段到全部 tab。
     * 目的：保证 AM/FM/ASK/FSK/PSK 一进页面就显示同一组载波和基带/速率。 */
    g_last_mode = Modulasion_LCD_GetActiveMode();
    Modulasion_LCD_WriteSharedFieldsToAll();

    /* 步骤3：业务层覆盖 AM 深度输入框的默认值。
     * 1. GUI Guider 生成文件里 ta_3 仍可能保留旧文本，本轮不直接修改 generated。
     * 2. 进入调制页第一次绑定事件时，把 ta_3 写成 AM 深度默认值 50%，不是 CH3 原始幅值字。
     * 3. 只在页面对象新建后执行一次，不影响用户在同一页面内切换 ASK/FSK/PSK 再回 AM 时保留当前输入。 */
    MAIN_LCD_WriteInt(ui->screen_1_4_ta_3, (int32_t)MOD_LCD_DEFAULT_AM_DEPTH);
  }
	AD9959_ApplyKeyboardStyle();
}
