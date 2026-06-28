#include "SHOW_WAVE_LCD.h"
#include "MY_IQ_FFT.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define ui (&guider_ui)

uint8_t SHOW_wave_flag = 0;  //显示标志位
 
enum
{
  /* 波形显示固定规则：
   * 1) 源数据固定使用 ADCDataLength（4096）点；
   * 2) chart 固定显示 512 点（你的硬约束）；
   * 3) 自动步进显示用于低频展开：step 只允许 1~8。 */
  WAVE_SAMPLE_COUNT = ADCDataLength,
  WAVE_DISPLAY_COUNT = 512,
  WAVE_ZERO_SEARCH_BEGIN = 1,
  WAVE_ZERO_SEARCH_END_GUARD = 1,
  WAVE_CHART_SCALE_MV = 1000,
  WAVE_FFT_REFRESH_DIV = 6,
  WAVE_DISPLAY_STEP_MIN = 1,
  WAVE_DISPLAY_STEP_MAX = 8
};

/* 双通道波形滤波缓存：
 * ch1/ch2 分别保存中值滤波后的 ADC1/ADC2 原始码值，再做一阶平滑后送图表显示。 */
/* CH1/CH2 各保留一份 32 位原始缓存，统一进入中值滤波，避免类型和位宽混用。 */
/* ADC2 中值滤波输入必须是 uint32_t 数组，不能把 uint16_t 强转成 uint32_t*。
 * 这里单独准备一份原始 32 位缓存，避免类型错配导致波形失真。 */

/* 双通道右侧信息面板文本缓存。 */
static char adc1_vpp_text[24];
static char adc2_vpp_text[24];
static char adc1_freq_text[24];
static char adc2_freq_text[24];

/* FFT 节流刷新状态，避免每次 Show_wave() 都做 2 路 4096 点 FFT。 */
static float adc1_last_fft_freq = 0.0f;
static float adc2_last_fft_freq = 0.0f;
/* 数值显示缓存（全量 4096 点分析结果）：
 * - 不使用显示窗口 max/min，避免低频仅显示半波时 Vpp 被“截短”。
 * - 标签直接读这两个缓存，保证数值与完整采样一致。 */
static float adc1_last_vpp = 0.0f;
static float adc2_last_vpp = 0.0f;
static uint8_t wave_fft_refresh_divider = 0;
/* 显示步进：
 * - step=1：按原始相邻点画图；
 * - step>1：等间隔抽点（例如 step=2 表示覆盖约 1024 样点窗口）；
 * - 用于低频场景在 512 点固定约束下尽量显示完整周期。 */
static uint16_t wave_display_step = 1u;
/* ADC1 过零显示起点：
 * 每帧重新计算；找不到过零点时保持上一帧有效起点。 */
static uint16_t wave_start_index = 0;
static uint16_t wave_last_valid_start_index = 0;
/* 主显示窗状态：仅由 ADC1 驱动，ADC2 完全跟随此时间窗。 */



static void Wave_SetSeriesColor(lv_obj_t *chart_obj, lv_chart_series_t *series, lv_color_t color)
{
  if (series != NULL)
  {
    series->color = color;
  }

  if (chart_obj != NULL)
  {
    lv_obj_set_style_line_color(chart_obj, color, LV_PART_ITEMS | LV_STATE_DEFAULT);
  }
}

/* GUI Guider 最新导出把 chart 点数置成了 5。
 * 业务刷新固定按 512 点写入，因此运行时强制校正，防止越界。 */
static void Wave_EnsureChartPointCount(lv_obj_t *chart_obj)
{
  if (chart_obj == NULL)
  {
    return;
  }

  if (lv_chart_get_point_count(chart_obj) != WAVE_DISPLAY_COUNT)
  {
    lv_chart_set_point_count(chart_obj, WAVE_DISPLAY_COUNT);
  }
}

static void Wave_FormatFrequencyText(char *buffer, uint32_t buffer_size, float freq_hz)
{
  const uint32_t freq_tenth = (uint32_t)(freq_hz * 10.0f + 0.5f);
  const uint32_t integer_part = freq_tenth / 10u;
  const uint32_t decimal_part = freq_tenth % 10u;

  lv_snprintf(buffer, buffer_size, "FFT:%lu.%01luHz",
              (unsigned long)integer_part,
              (unsigned long)decimal_part);
}



/* 把 Vpp（单位：V）格式化成显示文本。
 * 这里直接使用浮点 Vpp，不再使用旧的 ADC 码值换算路径。 */
static void Wave_FormatVoltageTextSimple(char *buffer, uint32_t buffer_size, float vpp_volt)
{
  uint32_t centivolt;
  uint32_t integer_part;
  uint32_t decimal_part;

  if ((buffer == NULL) || (buffer_size == 0u))
  {
    return;
  }

  if (vpp_volt < 0.0f)
  {
    vpp_volt = -vpp_volt;
  }

  centivolt = (uint32_t)(vpp_volt * 100.0f + 0.5f);
  integer_part = centivolt / 100u;
  decimal_part = centivolt % 100u;
  lv_snprintf(buffer, buffer_size, "Vpp:%lu.%02luV",
              (unsigned long)integer_part,
              (unsigned long)decimal_part);
}

/* 在 ADC1 去直流数组里，从前往后找“第一个负到正过零点”。
 * 当前采用 3 点确认，目的是在低频场景降低漏检率：
 * 1) p1<0
 * 2) c>=0
 * 3) n1>=0
 * 命中后立即返回索引；未命中则返回 false。 */
/* 过零搜索（当前生效版本）：
 * - 扫描方向：从前到后；
 * - 判定规则：3点确认（p1<0 && c>=0 && n1>=0）；
 * - 返回策略：命中第一个就返回。 */
static bool Wave_FindFirstZeroCrossStartSimple(const float *data, uint16_t count, uint16_t *start_index)
{
  /* 低频场景下如果过零判定过严（例如 5 点连续上升），会因为量化台阶导致漏检。
   * 这里改成 3 点确认：p1<0、c>=0、n1>=0，命中后立刻返回。
   * 该规则简单直接，和“从头找第一个负到正过零点”的策略完全一致。 */
  if ((data == NULL) || (start_index == NULL))
  {
    return false;
  }

  if (count <= (WAVE_ZERO_SEARCH_BEGIN + WAVE_ZERO_SEARCH_END_GUARD))
  {
    return false;
  }

  for (uint16_t i = WAVE_ZERO_SEARCH_BEGIN; i < (uint16_t)(count - WAVE_ZERO_SEARCH_END_GUARD); i++)
  {
    const float p1 = data[i - 1u];
    const float c = data[i];
    const float n1 = data[i + 1u];
    const bool before_negative = (p1 < 0.0f);
    const bool crossed_and_after_positive = (c >= 0.0f) && (n1 >= 0.0f);

    if (before_negative && crossed_and_after_positive)
    {
      *start_index = i;
      return true;
    }
  }

  return false;
}

/* 使用“起点 + 512 点 + 步进”方式直接绘图。
 * 设计目的：
 * 1) 保持 chart 固定 512 点不变；
 * 2) 通过 step 控制横向覆盖宽度（低频时 step>1，可看到更完整周期）；
 * 3) 继续保持算法简单，不引入复杂重采样。 */
static void Wave_UpdateChartFromFloatWindowSimple(lv_obj_t *chart_obj,
                                                  lv_chart_series_t *chart_series,
                                                  const float *src_data,
                                                  uint16_t src_count,
                                                  uint16_t start_index,
                                                  uint16_t step,
                                                  float *out_min,
                                                  float *out_max)
{
  float local_min;
  float local_max;
  lv_coord_t y_min_mv;
  lv_coord_t y_max_mv;

  if ((chart_obj == NULL) || (chart_series == NULL) || (src_data == NULL) || (src_count == 0u))
  {
    return;
  }

  if (start_index >= src_count)
  {
    start_index = 0u;
  }
  if (step < WAVE_DISPLAY_STEP_MIN)
  {
    step = WAVE_DISPLAY_STEP_MIN;
  }
  else if (step > WAVE_DISPLAY_STEP_MAX)
  {
    step = WAVE_DISPLAY_STEP_MAX;
  }

  local_min = src_data[start_index];
  local_max = src_data[start_index];

  for (uint16_t i = 0; i < WAVE_DISPLAY_COUNT; i++)
  {
    uint32_t src_index = (uint32_t)start_index + ((uint32_t)i * (uint32_t)step);
    float sample_v;
    int32_t sample_mv;

    while (src_index >= src_count)
    {
      src_index -= src_count;
    }

    sample_v = src_data[(uint16_t)src_index];
    if (sample_v < local_min)
    {
      local_min = sample_v;
    }
    if (sample_v > local_max)
    {
      local_max = sample_v;
    }

    sample_mv = (int32_t)(sample_v * (float)WAVE_CHART_SCALE_MV);
    if (sample_mv > 32767)
    {
      sample_mv = 32767;
    }
    else if (sample_mv < -32768)
    {
      sample_mv = -32768;
    }
    chart_series->y_points[i] = (lv_coord_t)sample_mv;
  }

  y_min_mv = (lv_coord_t)((int32_t)(local_min * (float)WAVE_CHART_SCALE_MV));
  y_max_mv = (lv_coord_t)((int32_t)(local_max * (float)WAVE_CHART_SCALE_MV));
  if (y_min_mv == y_max_mv)
  {
    y_max_mv = (lv_coord_t)(y_min_mv + 1);
  }
  lv_chart_set_range(chart_obj, LV_CHART_AXIS_PRIMARY_Y, y_min_mv, y_max_mv);
  chart_series->start_point = 0;
  lv_chart_refresh(chart_obj);

  if (out_min != NULL)
  {
    *out_min = local_min;
  }
  if (out_max != NULL)
  {
    *out_max = local_max;
  }
}

/* 根据“采样率 + 主频”计算显示步进（step）。
 * 公式：
 *   samples_per_cycle = Fs / f
 *   step = round(samples_per_cycle / 512)
 * 解释：
 * - 当 f=1kHz 且 Fs≈1.024MHz 时，samples_per_cycle≈1024，step≈2。
 * - step=2 时，512 点可覆盖约 1024 个采样点，低频不再只显示半波。
 * 边界：
 * - f<=0 或 Fs<=0 回退 step=1；
 * - step 限制在 1~8，避免异常频率导致跨度过大。 */
static uint16_t Wave_CalcDisplayStep(float sampling_hz, float signal_hz)
{
  float samples_per_cycle;
  float step_float;
  uint16_t step_value;

  if ((sampling_hz <= 0.0f) || (signal_hz <= 0.0f))
  {
    return WAVE_DISPLAY_STEP_MIN;
  }

  samples_per_cycle = sampling_hz / signal_hz;
  if (samples_per_cycle <= 0.0f)
  {
    return WAVE_DISPLAY_STEP_MIN;
  }

  step_float = samples_per_cycle / (float)WAVE_DISPLAY_COUNT;
  step_value = (uint16_t)(step_float + 0.5f);

  if (step_value < WAVE_DISPLAY_STEP_MIN)
  {
    step_value = WAVE_DISPLAY_STEP_MIN;
  }
  else if (step_value > WAVE_DISPLAY_STEP_MAX)
  {
    step_value = WAVE_DISPLAY_STEP_MAX;
  }

  return step_value;
}

void Show_wave(void)
{
  lv_obj_t *active_screen;
  lv_obj_t *chart_adc1;
  lv_obj_t *chart_adc2;
  lv_chart_series_t *series_adc1;
  lv_chart_series_t *series_adc2;
  bool zero_found;

  /* 步骤1：短暂加锁，只判断当前页面并获取图表对象。
   * 目的：不在锁内等待 ADC，避免检测页异常时把整个 LVGL 界面一起卡住。 */
  osMutexAcquire(mutex_id, osWaitForever);
  active_screen = lv_scr_act();
  chart_adc1 = ui->screen_1_2_chart_1;
  chart_adc2 = ui->screen_1_2_chart_2;
  series_adc1 = ui->screen_1_2_chart_1_0;
  series_adc2 = ui->screen_1_2_chart_2_0;

  if ((active_screen != ui->screen_1_2) || !(Screen_Update_Flags & FLAG_UPDATE_SCR_1_2))
  {
    osMutexRelease(mutex_id);
    return;
  }

  if ((chart_adc1 == NULL) || (chart_adc2 == NULL) || (series_adc1 == NULL) || (series_adc2 == NULL))
  {
    osMutexRelease(mutex_id);
    return;
  }

  osMutexRelease(mutex_id);

  /* 步骤2：锁外采样，ADC DMA 等待不再阻塞 lv_task_handler() 和其它页面按钮。 */
  MY_Get_Vol_double_ADC();

  /* 2) 在 ADC1 0~4095 中，从前往后找第一个过零点；找不到就保持上一帧起点。 */
  /* 过零起点锁定：
   * - 本帧命中过零：刷新当前起点，并同步记录为“上一帧有效起点”；
   * - 本帧未命中过零：沿用上一帧有效起点，避免低频工况跳回 0 导致画面抖动。 */
  zero_found = Wave_FindFirstZeroCrossStartSimple(VOL_ADC1, (uint16_t)WAVE_SAMPLE_COUNT, &wave_start_index);
  if (zero_found)
  {
    wave_last_valid_start_index = wave_start_index;
  }
  else
  {
    wave_start_index = wave_last_valid_start_index;
  }

  /* 步骤3：锁外完成幅值/频率计算，只把最终文本留给 LVGL 刷新阶段。 */
  Wave_FormatVoltageTextSimple(adc1_vpp_text, sizeof(adc1_vpp_text), adc1_last_vpp);
  Wave_FormatVoltageTextSimple(adc2_vpp_text, sizeof(adc2_vpp_text), adc2_last_vpp);
  if (wave_fft_refresh_divider == 0u)
  {
    float sampling_hz;
    /* 全量分析：用完整 4096 点更新 Vpp 与 FFT，避免在 LVGL 锁里做重计算。 */
    MY_AnalyzeADC1Wave(&adc1_last_vpp, &adc1_last_fft_freq);
    MY_AnalyzeADC2Wave(&adc2_last_vpp, &adc2_last_fft_freq);

    /* 自动步进显示：根据 ADC1 主频动态调整显示覆盖跨度。 */
    sampling_hz = MY_GetSamplingFrequency();
    wave_display_step = Wave_CalcDisplayStep(sampling_hz, adc1_last_fft_freq);
  }
  wave_fft_refresh_divider++;
  if (wave_fft_refresh_divider >= WAVE_FFT_REFRESH_DIV)
  {
    wave_fft_refresh_divider = 0u;
  }
  Wave_FormatFrequencyText(adc1_freq_text, sizeof(adc1_freq_text), adc1_last_fft_freq);
  Wave_FormatFrequencyText(adc2_freq_text, sizeof(adc2_freq_text), adc2_last_fft_freq);

  /* 步骤4：重新加锁并二次确认页面。
   * 目的：采样期间如果已经切走页面，禁止继续刷新旧图表对象。 */
  osMutexAcquire(mutex_id, osWaitForever);
  active_screen = lv_scr_act();
  chart_adc1 = ui->screen_1_2_chart_1;
  chart_adc2 = ui->screen_1_2_chart_2;
  series_adc1 = ui->screen_1_2_chart_1_0;
  series_adc2 = ui->screen_1_2_chart_2_0;

  if ((active_screen != ui->screen_1_2) || !(Screen_Update_Flags & FLAG_UPDATE_SCR_1_2))
  {
    osMutexRelease(mutex_id);
    return;
  }

  if ((chart_adc1 == NULL) || (chart_adc2 == NULL) || (series_adc1 == NULL) || (series_adc2 == NULL))
  {
    osMutexRelease(mutex_id);
    return;
  }

  if (!lv_obj_is_valid(chart_adc1) || !lv_obj_is_valid(chart_adc2))
  {
    osMutexRelease(mutex_id);
    return;
  }

  /* 步骤5：只在锁内刷新 LVGL 对象。 */
  Wave_EnsureChartPointCount(chart_adc1);
  Wave_EnsureChartPointCount(chart_adc2);
  Wave_SetSeriesColor(chart_adc1, series_adc1, lv_color_hex(0xFF3030));
  Wave_SetSeriesColor(chart_adc2, series_adc2, lv_color_hex(0x00C8FF));

  /* 3) ADC1 从该点开始显示 512 点（按自动步进抽点）。 */
  Wave_UpdateChartFromFloatWindowSimple(chart_adc1, series_adc1, VOL_ADC1, (uint16_t)WAVE_SAMPLE_COUNT,
                                        wave_start_index, wave_display_step, NULL, NULL);
  /* 4) ADC2 使用同一起点 + 同一步进，显示真实相位差。 */
  Wave_UpdateChartFromFloatWindowSimple(chart_adc2, series_adc2, VOL_ADC2, (uint16_t)WAVE_SAMPLE_COUNT,
                                        wave_start_index, wave_display_step, NULL, NULL);

  /* 步骤6：把锁外算好的文本写入 LVGL 标签。 */
  if ((ui->screen_1_2_label_13 != NULL) && lv_obj_is_valid(ui->screen_1_2_label_13))
  {
    lv_label_set_text(ui->screen_1_2_label_13, adc1_vpp_text);
  }
  if ((ui->screen_1_2_label_8 != NULL) && lv_obj_is_valid(ui->screen_1_2_label_8))
  {
    lv_label_set_text(ui->screen_1_2_label_8, adc2_vpp_text);
  }
  if ((ui->screen_1_2_label_15 != NULL) && lv_obj_is_valid(ui->screen_1_2_label_15))
  {
    lv_label_set_text(ui->screen_1_2_label_15, adc1_freq_text);
  }
  if ((ui->screen_1_2_label_9 != NULL) && lv_obj_is_valid(ui->screen_1_2_label_9))
  {
    lv_label_set_text(ui->screen_1_2_label_9, adc2_freq_text);
  }

  osMutexRelease(mutex_id);
}
