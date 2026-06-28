#ifndef __RDA5820_DEBUG_H
#define __RDA5820_DEBUG_H

#include "RDA5820.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 1. 函数作用：打印 FM TX 配置和关键寄存器回读。
 * 2. 使用场景：排查 80MHz 载波、PA 功率、0x68 频偏参数和 FM_READY 状态。
 * 3. 注意事项：这是调试入口，正式业务仍调用 RDA5820_FM_TX_Set()。
 */
void RDA5820_FM_TX_Print_Test(uint32_t freq_khz);

#ifdef __cplusplus
}
#endif

#endif
