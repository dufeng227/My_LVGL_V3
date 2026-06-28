#ifndef _UART_LINK_H_
#define _UART_LINK_H_

#include "main.h"
#include "lvgl.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 函数作用：
 * 1. 通过 USART3 发送一行 ASCII 文本，用于两块 STM32 之间的板间通信。
 * 2. 输入参数 text 不需要手动添加 "\r\n"，函数内部会自动补齐一帧结束符。
 * 3. 返回 HAL_UART_Transmit() 的执行结果；HAL_OK 表示本行已经发送完成。 */
HAL_StatusTypeDef UART_Link_SendLine(const char *text);

/* 函数作用：
 * 1. 从 USART3 中断接收缓存中取出一行完整文本。
 * 2. out_line 用来保存接收到的不含 "\r\n" 的文本，out_size 是 out_line 的总字节数。
 * 3. 返回 1 表示取到新行，返回 0 表示当前没有完整一行，调用者可以在任务循环中反复轮询。 */
uint8_t UART_Link_ReceiveLine(char *out_line, uint16_t out_size);

/* 函数作用：
 * 1. 从 USART3 接收一行文本，并在指定页面处于当前活动页面时，直接更新指定 LVGL label。
 * 2. target_screen 用来限定“只在目标界面更新”，target_label 是要写入文本的标签控件。
 * 3. 返回 1 表示本次收到新行并成功写入 label，返回 0 表示没有新行、页面不匹配或控件无效。 */
uint8_t UART_Link_ReceiveLineToLabel(lv_obj_t *target_screen, lv_obj_t *target_label);

#ifdef __cplusplus
}
#endif

#endif
