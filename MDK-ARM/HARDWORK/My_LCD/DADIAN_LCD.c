#include "DADIAN_LCD.h"
#include "MAIN_LCD.h"
#include "My_S_Analy.h"
#include "AD9959.h"
#include "dac.h"
#include <stdbool.h>
#include <stdint.h>
#include  "PE43703.h"
/* 1. 统一 GUI Guider 对象入口，避免每个函数都重复书写 guider_ui。
 * 2. 本文件只写手写业务逻辑，不修改 GUI Guider generated 文件，页面重导出后仍通过控件名重新绑定。 */
#define ui (&guider_ui)

enum
{
  /* 1. 频率输入框单位是 kHz，因此这里的 100 表示每次步进 100kHz。
   * 2. 频率最终下发 AD9959 前会乘以 1000，转换为驱动需要的 Hz。 */
  DADIAN_FREQ_STEP_KHZ = 100u,

  /* 1. 频率默认值与当前打点页 generated 初始值保持一致。
   * 2. 当输入框为空、对象失效或文本解析失败时，使用该值作为兜底。 */
  DADIAN_FREQ_DEFAULT_KHZ = 110000u,

  /* 1. PE43703 衰减默认值固定为 0。
   * 2. 这里只表示控制字输入框默认值，不改变 PE43703 驱动内部通信逻辑。 */
  DADIAN_ATT_DEFAULT = 0u,

  /* 1. 幅值默认值使用当前 generated 页面里 ta_3 的初始值 350。
   * 2. 幅值单位是 AD9959 ACR 幅度控制字，不是 mV；范围由 AD9959_Set_Amp() 接口决定。 */
  DADIAN_AMP_DEFAULT = 350u,

  /* 1. 幅值 +/- 按钮固定每次改 10。
   * 2. 手动输入值只做 0~1023 钳位，不强制改成 10 的倍数，方便临时细调。 */
  DADIAN_AMP_STEP = 10u,

  /* 1. AD9959 当前按 0~200MHz 处理。
   * 2. 输入框单位是 kHz，所以最大值写成 200000。 */
  DADIAN_FREQ_MAX_KHZ = 200000u,

  /* 1. PE43703 常用控制字范围按 0~127 处理。
   * 2. 超出范围时直接钳位，避免错误输入下发到衰减器。 */
  DADIAN_ATT_MAX = 127u,

  /* 1. AD9959_Set_Amp() 的合法幅度控制字为 0~1023。
   * 2. 0 表示关闭该通道幅值输出，1023 表示 DDS 侧满幅输出。 */
  DADIAN_AMP_MAX = 1023u,

  /* 1. screen_1_1_ddlist_2 的 generated 选项顺序固定为 CW、AM。
   * 2. 这里把选项值写成枚举常量，确认按钮里按模式分流，避免 AM 误走 CW 的衰减器链路。 */
  DADIAN_MODE_CW = 0u,
  DADIAN_MODE_AM = 1u,

  /* 1. 打点页 AM 是给外部 AM 调制链路提供“固定测试组合”。
   * 2. CH3 固定输出 10kHz 基带，幅值来自 ta_3；CH2 固定输出 110MHz 载波，幅值保持为当前硬件链路验证过的 130。 */
  DADIAN_AM_BASEBAND_KHZ = 10u,
  DADIAN_AM_CARRIER_KHZ = 110000u,
  DADIAN_AM_CARRIER_AMP = 230,

  /* 1. DAC2 直流偏置沿用调制页 AM 的当前硬件配置。
   * 2. 该值只在 AM 模式确认时下发，CW 模式不碰 DAC，避免改变原打点输出习惯。 */
  DADIAN_AM_DAC_BIAS = 300u
};

typedef enum
{
  /* 1. 这些动作码只给打点页的 +/- 按钮使用。
   * 2. 确认按钮单独走确认回调，不与参数步进动作混用。 */
  DADIAN_ACT_FREQ_INC = 0,
  DADIAN_ACT_FREQ_DEC,
  DADIAN_ACT_ATT_INC,
  DADIAN_ACT_ATT_DEC,
  DADIAN_ACT_AMP_INC,
  DADIAN_ACT_AMP_DEC
} dadian_action_t;

/* 1. g_events_bound 标记当前 screen_1_1 的按钮是否已经绑定过。
 * 2. 离开打点页时清零，GUI Guider 重建页面后可以重新绑定新的控件对象。 */
static bool g_events_bound = false;

/* 打点页离页静音：
 * 1. 函数作用：当用户离开 screen_1_1 打点页面时，关闭本页面可能打开的 CW/AM 输出。
 * 2. 输入输出：无输入参数、无返回值；直接写 AD9959 幅值寄存器并停止 DAC2 偏置输出。
 * 3. 关键语义：只把输出幅值拉到 0，不改变打点页输入框参数，也不清除扫频基准幅值，避免影响后续验收调参。 */
static void DADIAN_StopAllOutputs(void)
{
  /* 步骤1：把 AD9959 四个通道幅值全部清零。
   * 1. CW 模式可能使用 CH0~CH3 任意一个通道。
   * 2. AM 模式固定使用 CH3 基带和 CH2 载波。
   * 3. 因此离开打点页时统一清四路，避免页面切走后仍有残留射频或基带输出。 */
  AD9959_Set_Amp(CH0, 0u);
  AD9959_Set_Amp(CH1, 0u);
  AD9959_Set_Amp(CH2, 0u);
  AD9959_Set_Amp(CH3, 0u);
  IO_Update();

  /* 步骤2：停止 AM 测试链路使用的 DAC2 直流偏置。
   * 1. 如果当前不是 AM 模式，重复停止 DAC 不会影响 AD9959 扫频基准幅值。
   * 2. 如果当前是 AM 模式，可以避免离页后外部 AM 链路继续保留直流偏置。 */
  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 0u);
  HAL_DAC_Stop(&hdac1, DAC_CHANNEL_2);
}

/* 打点页整数钳位工具：
 * 1. 函数作用：把输入值限制在 0~max_value 范围内。
 * 2. 输入输出：value 是待处理的有符号整数，max_value 是业务上限，返回值是钳位后的整数。
 * 3. 边界保护：负数统一变成 0，超过上限统一变成上限，避免无效参数进入硬件驱动。 */
static int32_t DADIAN_ClampValue(int32_t value, uint32_t max_value)
{
  /* 步骤1：先处理负数，避免后续转 uint32_t 时把负数误判成超大正数。 */
  if (value < 0)
  {
    value = 0;
  }

  /* 步骤2：再处理上限，保证写回输入框和下发硬件的数值一致。 */
  if ((uint32_t)value > max_value)
  {
    value = (int32_t)max_value;
  }

  return value;
}

/* 打点页 AD9959 通道读取：
 * 1. 函数作用：把 screen_1_1_ddlist_1 的 CH0~CH3 选项映射为 AD9959 驱动通道宏。
 * 2. 输入输出：无显式参数；返回 CH0/CH1/CH2/CH3 之一。
 * 3. 异常保护：若下拉框对象为空、已被 LVGL 删除或选项值异常，则默认使用 CH0。 */
static uint8_t DADIAN_ReadSelectedChannel(void)
{
  uint16_t selected = 0u;

  /* 步骤1：确认下拉框对象仍在 LVGL 对象树中，避免切页重建时访问旧对象。 */
  if (MAIN_LCD_IsObjValid(ui->screen_1_1_ddlist_1))
  {
    selected = lv_dropdown_get_selected(ui->screen_1_1_ddlist_1);
  }

  /* 步骤2：按 generated 选项顺序 CH0/CH1/CH2/CH3 映射到 AD9959 通道选择位。 */
  switch (selected)
  {
    case 1u:
      return CH1;

    case 2u:
      return CH2;

    case 3u:
      return CH3;

    case 0u:
    default:
      return CH0;
  }
}

/* 打点页输出模式读取：
 * 1. 函数作用：读取 screen_1_1_ddlist_2 的 CW/AM 选择，用于确认按钮分流不同硬件链路。
 * 2. 输入输出：无显式参数；返回 DADIAN_MODE_CW 或 DADIAN_MODE_AM。
 * 3. 异常保护：若下拉框对象无效或选项异常，默认回到 CW；这样旧页面或控件未生成时仍保持原打点行为。 */
static uint8_t DADIAN_ReadSelectedMode(void)
{
  uint16_t selected = DADIAN_MODE_CW;

  /* 步骤1：只有下拉框对象有效时才读取 LVGL 选项，防止页面重建过程中访问旧对象。 */
  if (MAIN_LCD_IsObjValid(ui->screen_1_1_ddlist_2))
  {
    selected = lv_dropdown_get_selected(ui->screen_1_1_ddlist_2);
  }

  /* 步骤2：generated 当前只定义 CW/AM 两项；其它值统一当作 CW，保证不会误触发 AM 硬件链路。 */
  if (selected == DADIAN_MODE_AM)
  {
    return DADIAN_MODE_AM;
  }

  return DADIAN_MODE_CW;
}

/* 调整打点页数值：
 * 1. 函数作用：处理频率、衰减、幅值三组 +/- 按钮的界面数值变化。
 * 2. 输入输出：action 表示按钮动作；函数只改输入框文本，不立即下发硬件。
 * 3. 边界保护：每组参数都在本函数内钳位，确保长按连续步进时不会越界。 */
static void DADIAN_AdjustValue(dadian_action_t action)
{
  int32_t value;

  /* 步骤1：频率输入框按 100kHz 步进，输入框自身单位就是 kHz。 */
  if (action == DADIAN_ACT_FREQ_INC || action == DADIAN_ACT_FREQ_DEC)
  {
    value = MAIN_LCD_ReadInt(ui->screen_1_1_ta_1, (int32_t)DADIAN_FREQ_DEFAULT_KHZ);
    value += (action == DADIAN_ACT_FREQ_INC) ? (int32_t)DADIAN_FREQ_STEP_KHZ : -(int32_t)DADIAN_FREQ_STEP_KHZ;
    value = DADIAN_ClampValue(value, DADIAN_FREQ_MAX_KHZ);
    MAIN_LCD_WriteInt(ui->screen_1_1_ta_1, value);
    return;
  }

  /* 步骤2：PE43703 衰减输入框按 1 步进，保持原有打点页控制习惯。 */
  if (action == DADIAN_ACT_ATT_INC || action == DADIAN_ACT_ATT_DEC)
  {
    value = MAIN_LCD_ReadInt(ui->screen_1_1_ta_2, (int32_t)DADIAN_ATT_DEFAULT);
    value += (action == DADIAN_ACT_ATT_INC) ? 1 : -1;
    value = DADIAN_ClampValue(value, DADIAN_ATT_MAX);
    MAIN_LCD_WriteInt(ui->screen_1_1_ta_2, value);
    return;
  }

  /* 步骤3：AD9959 幅值输入框按 10 步进，范围固定为 0~1023。 */
  value = MAIN_LCD_ReadInt(ui->screen_1_1_ta_3, (int32_t)DADIAN_AMP_DEFAULT);
  value += (action == DADIAN_ACT_AMP_INC) ? (int32_t)DADIAN_AMP_STEP : -(int32_t)DADIAN_AMP_STEP;
  value = DADIAN_ClampValue(value, DADIAN_AMP_MAX);
  MAIN_LCD_WriteInt(ui->screen_1_1_ta_3, value);
}

/* +/- 按钮回调：
 * 1. 函数作用：接收短按和长按重复事件，把 user_data 中的动作码转给 DADIAN_AdjustValue()。
 * 2. 触发条件：只响应 SHORT_CLICKED、LONG_PRESSED、LONG_PRESSED_REPEAT，避免释放时 CLICKED 再多执行一次。
 * 3. 预期结果：短按步进一次，长按达到 LVGL 长按时间后连续步进，和调制页面体验一致。 */
static void DADIAN_ActionEventCb(lv_event_t *e)
{
  uintptr_t packed;
  dadian_action_t action;
  lv_event_code_t code;

  code = lv_event_get_code(e);
  if ((code != LV_EVENT_SHORT_CLICKED) &&
      (code != LV_EVENT_LONG_PRESSED) &&
      (code != LV_EVENT_LONG_PRESSED_REPEAT))
  {
    return;
  }

  /* 步骤1：从 user_data 中取出动作码，低 8 位已经足够保存本页所有动作。 */
  packed = (uintptr_t)lv_event_get_user_data(e);
  action = (dadian_action_t)(packed & 0xFFu);

  /* 步骤2：只更新界面输入框，真正硬件下发统一放到确认按钮里完成。 */
  DADIAN_AdjustValue(action);
}

/* 确认按钮回调：
 * 1. 函数作用：读取 CW/AM 模式以及频率、衰减、幅值，钳位后按模式下发到对应硬件链路。
 * 2. 输入输出：事件来自确认按钮；函数无返回值，成功后弹出 setting ok。
 * 3. 关键语义：CW 才使用 PE43703 衰减器；AM 只把 ta_3 当作 CH3 基带幅值，不调用任何衰减器函数。 */
static void DADIAN_ConfirmEventCb(lv_event_t *e)
{
  int32_t freq_khz;
  int32_t att_value;
  int32_t amp_value;
  uint8_t selected_channel;
  uint8_t selected_mode;

  if (lv_event_get_code(e) != LV_EVENT_CLICKED)
  {
    return;
  }

  /* 步骤1：读取当前界面参数；对象无效或文本异常时使用各自默认值兜底。 */
  freq_khz = MAIN_LCD_ReadInt(ui->screen_1_1_ta_1, (int32_t)DADIAN_FREQ_DEFAULT_KHZ);
  att_value = MAIN_LCD_ReadInt(ui->screen_1_1_ta_2, (int32_t)DADIAN_ATT_DEFAULT);
  amp_value = MAIN_LCD_ReadInt(ui->screen_1_1_ta_3, (int32_t)DADIAN_AMP_DEFAULT);
  selected_channel = DADIAN_ReadSelectedChannel();
  selected_mode = DADIAN_ReadSelectedMode();

  /* 步骤2：统一做边界钳位，并把钳位后的值写回界面，让用户看到真实下发值。 */
  freq_khz = DADIAN_ClampValue(freq_khz, DADIAN_FREQ_MAX_KHZ);
  att_value = DADIAN_ClampValue(att_value, DADIAN_ATT_MAX);
  amp_value = DADIAN_ClampValue(amp_value, DADIAN_AMP_MAX);
  MAIN_LCD_WriteInt(ui->screen_1_1_ta_1, freq_khz);
  MAIN_LCD_WriteInt(ui->screen_1_1_ta_2, att_value);
  MAIN_LCD_WriteInt(ui->screen_1_1_ta_3, amp_value);

  /* 步骤3：AM 模式只服务打点页新增的 AM 测试链路。
   * 1. ta_3 只作为 CH3 的 10kHz 基带幅值，范围已经在上一步钳位到 0~1023。
   * 2. CH2 固定输出 110MHz 载波，幅值固定 130；ta_1 频率和通道下拉框在 AM 模式下不参与硬件下发。
   * 3. 这里不调用 set_attenuation()，因为你确认衰减器只用于 CW，AM 深度靠基带幅值调。 */
  if (selected_mode == DADIAN_MODE_AM)
  {
    AD9959_Set_Fre(CH3,10000); //写频率
	  AD9959_Set_Amp(CH3, amp_value);//写幅度
    AD9959_Set_Phase(CH3,0);//写相位
		//printf("%d\r\n",amp_value);
    AD9959_setsine(CH2, (uint32_t)DADIAN_AM_CARRIER_KHZ * 1000u, (uint16_t)DADIAN_AM_CARRIER_AMP, 0u);
    HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
    HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, DADIAN_AM_DAC_BIAS);
		PE43703_WriteDouble(5);
    HAL_GPIO_WritePin(Relay_1_GPIO_Port, Relay_1_Pin, 0);
    HAL_GPIO_WritePin(Relay_2_GPIO_Port, Relay_2_Pin, 0);
    HAL_GPIO_WritePin(Relay_3_GPIO_Port, Relay_3_Pin, 1);
    MAIN_LCD_ShowPopup("AM setting ok");
    return;
  }

  /* 步骤4：CW 模式保留原打点行为。
   * 1. 通道由 ddlist_1 选择，频率来自 ta_1，幅值来自 ta_3。
   * 2. 不再调用 set_frequency()，因为它内部固定写幅值 1000，会覆盖本页新增的幅值输入。 */
  /* 步骤4：CW 模式下把 ta_3 同步为扫频 DDS 基准幅值。
   * 1. 触发条件：只有 ddlist_2 选择 CW 并按下确认时才执行，AM 分支已经在上面 return。
   * 2. 执行动作：ta_3 既立即控制当前打点通道幅值，也更新 set_frequency() 后续扫频使用的 AD9959_Set_Amp() 数值。
   * 3. 预期结果：验收时可以先在打点 CW 页面调 ta_3，再启动扫频，不需要重新编译就能改变 DDS 前级驱动幅值。 */
  MY_S_Analy_SetSweepAd9959Amp((uint16_t)amp_value);

  AD9959_Set_Fre(selected_channel, (uint32_t)freq_khz * 1000u);
  AD9959_Set_Amp(selected_channel, (uint16_t)amp_value);
  IO_Update();

  /* 步骤5：只有 CW 模式写 PE43703；AM 已经在上面的分支 return，不会走到这里。 */
  set_attenuation((int)att_value);

  /* 步骤6：保持原有 CW 继电器状态切换和提示弹窗，不改变打点页外部行为。 */
  HAL_GPIO_WritePin(Relay_2_GPIO_Port, Relay_2_Pin, 1);
  HAL_GPIO_WritePin(Relay_3_GPIO_Port, Relay_3_Pin, 0);
  MAIN_LCD_ShowPopup("setting ok");
}

/* 绑定打点页按钮：
 * 1. btn_2/btn_3 控制 AD9959 频率 +/-。
 * 2. btn_4/btn_5 控制 PE43703 衰减 +/-。
 * 3. btn_7/btn_8 控制 AD9959 幅值 +/-。
 * 4. 参数按钮使用 MAIN_LCD_BindRepeatButton()，短按一次、长按连续步进；确认按钮仍只响应普通点击。 */
static void DADIAN_BindEvents(void)
{
  MAIN_LCD_BindRepeatButton(ui->screen_1_1_btn_2, DADIAN_ActionEventCb, (void *)(uintptr_t)DADIAN_ACT_FREQ_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_1_btn_3, DADIAN_ActionEventCb, (void *)(uintptr_t)DADIAN_ACT_FREQ_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_1_btn_4, DADIAN_ActionEventCb, (void *)(uintptr_t)DADIAN_ACT_ATT_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_1_btn_5, DADIAN_ActionEventCb, (void *)(uintptr_t)DADIAN_ACT_ATT_DEC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_1_btn_7, DADIAN_ActionEventCb, (void *)(uintptr_t)DADIAN_ACT_AMP_INC);
  MAIN_LCD_BindRepeatButton(ui->screen_1_1_btn_8, DADIAN_ActionEventCb, (void *)(uintptr_t)DADIAN_ACT_AMP_DEC);
  MAIN_LCD_BindClick(ui->screen_1_1_btn_6, DADIAN_ConfirmEventCb, NULL);
}

/* 打点页交互服务入口：
 * 1. 函数作用：在 screen_1_1 激活时绑定按钮事件，离开页面时清除绑定状态标记。
 * 2. 状态语义：g_events_bound 只描述当前这一批 LVGL 对象是否已绑定，不代表硬件输出状态。
 * 3. 边界处理：离开页面不重置输入框，但会执行一次硬件静音，避免打点输出在后台残留。 */
void DADIAN_UI_Service(void)
{
  /* 步骤1：只有当前活动页确实是 screen_1_1 时才绑定控件，避免访问其它页面对象。 */
  if (lv_scr_act() != ui->screen_1_1)
  {
    /* 步骤1：只有从“打点页已激活”切走时才执行一次静音。
     * 1. g_events_bound 为 true 说明上一轮确实在 screen_1_1 内完成过按钮绑定。
     * 2. 静音后立刻清零标志，避免任务循环每 5ms 反复关闭其它页面刚打开的输出。 */
    if (g_events_bound)
    {
      DADIAN_StopAllOutputs();
    }

    g_events_bound = false;
    return;
  }

  /* 步骤2：同一批页面对象只绑定一次；页面被 GUI Guider 重建后会重新进入绑定流程。 */
  if (!g_events_bound)
  {
    DADIAN_BindEvents();
    g_events_bound = true;
  }
}
