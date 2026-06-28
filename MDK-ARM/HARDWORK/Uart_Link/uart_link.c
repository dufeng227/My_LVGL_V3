#include "uart_link.h"
#include "usart.h"
#include <stdio.h>

enum
{
  /* 1. 单行最大长度固定为 96 字节，和当前任务中的 rx_line[96] 保持一致。
   * 2. 最后一字节保留给 '\0'，所以实际可承载的文本长度为 95 字节。
   * 3. 如果后续协议字段变长，只需要同步放大这里和任务里的接收数组。 */
  UART_LINK_LINE_SIZE = 96u
};

static uint8_t g_uart_link_rx_byte = 0u;
static volatile uint8_t g_uart_link_build_line[UART_LINK_LINE_SIZE];
static volatile uint8_t g_uart_link_ready_line[UART_LINK_LINE_SIZE];
static volatile uint16_t g_uart_link_build_len = 0u;
static volatile uint8_t g_uart_link_line_ready = 0u;
static volatile uint8_t g_uart_link_rx_started = 0u;
static volatile uint8_t g_uart_link_drop_until_lf = 0u;

/* 函数作用：
 * 1. 确保 USART3 已经挂起 1 字节中断接收。
 * 2. 输入输出/状态语义：接收到的字节会进入 g_uart_link_rx_byte，然后由 HAL_UART_RxCpltCallback() 取走。
 * 3. 边界处理：不做失败计数；如果本次 HAL 忙或失败，下一次 ReceiveLine() 仍会继续尝试启动。 */
static void UART_Link_StartReceiveIfNeeded(void)
{
  if ((g_uart_link_rx_started == 0u) || (huart3.RxState == HAL_UART_STATE_READY))
  {
    if (HAL_UART_Receive_IT(&huart3, &g_uart_link_rx_byte, 1u) == HAL_OK)
    {
      g_uart_link_rx_started = 1u;
    }
    else
    {
      g_uart_link_rx_started = 0u;
    }
  }
}

/* 函数作用：
 * 1. 在 USART3 接收中断中把字节拼成一行文本。
 * 2. 输入输出/状态语义：'\n' 表示一帧结束，'\r' 被忽略，完整行写入 g_uart_link_ready_line。
 * 3. 缓存策略：如果旧行还没有被读取，新行会直接覆盖旧行，保证业务层优先拿到最新数据。 */
static void UART_Link_PushByteFromIsr(uint8_t byte)
{
  uint16_t i;

  if (byte == '\r')
  {
    return;
  }

  if (g_uart_link_drop_until_lf != 0u)
  {
    if (byte == '\n')
    {
      g_uart_link_build_len = 0u;
      g_uart_link_drop_until_lf = 0u;
    }
    return;
  }

  if (byte == '\n')
  {
    if (g_uart_link_build_len == 0u)
    {
      return;
    }

    /* 步骤1：把当前正在拼接的一行复制到 ready 缓冲区。
     * 步骤2：无论上一行是否已读取，都直接覆盖为最新行，避免业务层持续读到旧数据。
     * 步骤3：写入 '\0'，让任务侧可以按普通 C 字符串打印或解析。 */
    for (i = 0u; i < g_uart_link_build_len; i++)
    {
      g_uart_link_ready_line[i] = g_uart_link_build_line[i];
    }
    g_uart_link_ready_line[g_uart_link_build_len] = '\0';
    g_uart_link_build_len = 0u;
    g_uart_link_line_ready = 1u;
    return;
  }

  if (g_uart_link_build_len >= (UART_LINK_LINE_SIZE - 1u))
  {
    /* 步骤1：当前行已经超过缓冲区容量，继续接收会导致字符串不完整。
     * 步骤2：丢弃本行剩余字节直到下一次 '\n'，避免半帧进入业务层。
     * 步骤3：下一帧会重新从 0 开始拼接。 */
    g_uart_link_build_len = 0u;
    g_uart_link_drop_until_lf = 1u;
    return;
  }

  g_uart_link_build_line[g_uart_link_build_len] = byte;
  g_uart_link_build_len++;
}

HAL_StatusTypeDef UART_Link_SendLine(const char *text)
{
  char tx_line[UART_LINK_LINE_SIZE];
  int tx_len;

  if (text == NULL)
  {
    return HAL_ERROR;
  }

  /* 步骤1：统一把业务文本封装成以 "\r\n" 结尾的一帧。
   * 步骤2：对端接收逻辑依靠 '\n' 判断完整行，所以调用者不需要也不应该手动补换行。
   * 步骤3：如果文本过长导致 snprintf 截断，直接返回 HAL_ERROR，避免发送半帧。 */
  tx_len = snprintf(tx_line, sizeof(tx_line), "%s\r\n", text);
  if ((tx_len <= 0) || ((uint32_t)tx_len >= sizeof(tx_line)))
  {
    return HAL_ERROR;
  }

  UART_Link_StartReceiveIfNeeded();

  return HAL_UART_Transmit(&huart3, (uint8_t *)tx_line, (uint16_t)tx_len, HAL_MAX_DELAY);
}

uint8_t UART_Link_ReceiveLine(char *out_line, uint16_t out_size)
{
  uint16_t i;

  if ((out_line == NULL) || (out_size == 0u))
  {
    return 0u;
  }

  UART_Link_StartReceiveIfNeeded();

  if (g_uart_link_line_ready == 0u)
  {
    return 0u;
  }

  /* 步骤1：短暂关中断，避免复制过程中 USART3 中断正在覆盖 ready 缓冲区。
   * 步骤2：最多复制 out_size - 1 个字符，最后手动补 '\0'，保护调用者缓冲区。
   * 步骤3：复制完成后清除 ready 标志，下一次有新行到达时再置位。 */
  __disable_irq();
  for (i = 0u; i < (uint16_t)(out_size - 1u); i++)
  {
    out_line[i] = (char)g_uart_link_ready_line[i];
    if (g_uart_link_ready_line[i] == '\0')
    {
      break;
    }
  }

  if (i >= (uint16_t)(out_size - 1u))
  {
    out_line[out_size - 1u] = '\0';
  }

  g_uart_link_line_ready = 0u;
  __enable_irq();
  return 1u;
}

/* 函数作用：
 * 1. 将“UART3 收一行 + 当前界面判断 + label 直接更新”封装成一个入口，简化任务代码。
 * 2. 输入输出/参数语义：
 *    - target_screen：只有它是当前活动页面时才允许更新，避免切到别的页面时刷屏。
 *    - target_label：要显示 UART 文本的 LVGL label，例如 guider_ui.screen_1_1_label_5。
 * 3. 边界处理：
 *    - 没收到完整一行时直接返回 0，不阻塞任务。
 *    - 页面或 label 为空/无效时丢弃本行并返回 0。
 *    - 不修改 label 的滚动模式，保持 GUI Guider 当前样式，只执行直接文本更新。
 */
uint8_t UART_Link_ReceiveLineToLabel(lv_obj_t *target_screen, lv_obj_t *target_label)
{
  char rx_line[UART_LINK_LINE_SIZE];
  uint8_t updated = 0u;

  /* 步骤1：先从 UART3 取出一行完整文本。
   * 原因：没有完整一行时不需要进入 LVGL 互斥锁，减少任务间等待。 */
  if (UART_Link_ReceiveLine(rx_line, sizeof(rx_line)) == 0u)
  {
    return 0u;
  }

  /* 步骤2：基础参数保护。
   * 原因：页面未创建或 label 未创建时，调用 LVGL API 没有意义，本行直接丢弃。 */
  if ((target_screen == NULL) || (target_label == NULL))
  {
    return 0u;
  }

  /* 步骤3：进入 LVGL 互斥锁保护区。
   * 原因：lv_scr_act()、lv_obj_is_valid()、lv_label_set_text() 都属于 LVGL API，
   * 必须和其它界面任务共用 mutex_id，避免多任务同时操作对象树。 */
  osMutexAcquire(mutex_id, osWaitForever);

  /* 步骤4：确认目标页面和目标 label 都有效，并且目标页面就是当前活动页面。
   * 预期结果：不在目标界面时不打印、不更新；进入目标界面后才把最新 UART 文本写入 label。 */
  if (lv_obj_is_valid(target_screen) &&
      lv_obj_is_valid(target_label) &&
      (lv_scr_act() == target_screen))
  {
    lv_label_set_text(target_label, rx_line);
    updated = 1u;
  }

  osMutexRelease(mutex_id);

  return updated;
}

/* 函数作用：
 * 1. HAL USART 接收完成回调，USART3 每收到 1 字节会进入这里。
 * 2. 输入输出/参数语义：huart 指出触发回调的串口，本模块只处理 USART3。
 * 3. 关键步骤：先消费当前字节，再立刻重新挂起下一字节中断接收。 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if ((huart == NULL) || (huart->Instance != USART3))
  {
    return;
  }

  UART_Link_PushByteFromIsr(g_uart_link_rx_byte);
  g_uart_link_rx_started = 0u;
  UART_Link_StartReceiveIfNeeded();
}
