/******************************************
 * 文件：RDA5820.h
 * 功能：RDA5820 FM TX 发射驱动接口
 * 说明：
 * 1. 当前工程只保留 FM 发射主线，不再暴露接收/解调和学长旧接口。
 * 2. RDA5820 通信统一走 MY_I2C 的 IIC_DEVICE_RDA5820，不再使用旧版独立软件 I2C。
 * 3. 频率单位统一为 kHz，例如 80000 表示 80.000MHz。
 * 4. 频偏单位统一为 kHz，例如 75 表示目标频偏约 +/-75kHz。
 ******************************************/

#ifndef __RDA5820_H
#define __RDA5820_H

#include "main.h"
#include "MY_I2C.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 1. I2C 地址使用 7-bit 地址 0x11。
 * 2. 底层发送时再左移并补读写位，所以这里不能写成 0x22。
 */
#define RDA5820_I2C_ADDR                  0x11U
#define RDA5820_CHIP_ID_HIGH              0x58U

/* 1. 当前驱动允许 65MHz~109MHz，覆盖常用 FM TX 实验频段。
 * 2. 80MHz 发射会自动选择 76~108MHz band，避免落入 87~108MHz 后频率偏移。
 */
#define RDA5820_FREQ_MIN_KHZ              65000UL
#define RDA5820_FREQ_MAX_KHZ              109000UL
#define RDA5820_BAND_87_108_BOTTOM_KHZ    87000UL
#define RDA5820_BAND_76_91_BOTTOM_KHZ     76000UL
#define RDA5820_BAND_USER_BOTTOM_KHZ      65000UL
#define RDA5820_DEFAULT_SPACE_KHZ         100UL

/* 1. 只保留 TX 主线和调试回读需要的寄存器地址。
 * 2. 0x41 控制 TX PA，0x68 控制 TX ADC/PGA 和 FMTX_AUDIO_DEV。
 * 3. 0x0B[7] 仍用于判断 FM_READY。
 */
#define RDA5820_REG_CHIP_ID               0x00U
#define RDA5820_REG_POWER                 0x02U
#define RDA5820_REG_CHANNEL               0x03U
#define RDA5820_REG_STATUS                0x0AU
#define RDA5820_REG_RSSI                  0x0BU
#define RDA5820_REG_WORK_MODE             0x40U
#define RDA5820_REG_TX_PA_GAIN            0x41U
#define RDA5820_REG_USER_BAND_BOTTOM      0x53U
#define RDA5820_REG_USER_BAND_TOP         0x54U
#define RDA5820_REG_TX_INPUT_GAIN         0x68U

typedef enum
{
    RDA5820_OK = 0,
    RDA5820_ERR_I2C,
    RDA5820_ERR_ID,
    RDA5820_ERR_PARAM,
    RDA5820_ERR_TIMEOUT
} RDA5820_Status_t;

typedef enum
{
    RDA5820_MODE_IDLE = 0,
    RDA5820_MODE_TX = 1
} RDA5820_Mode_t;

typedef enum
{
    RDA5820_BAND_87_108 = 0,
    RDA5820_BAND_76_91,
    RDA5820_BAND_76_108,
    RDA5820_BAND_USER
} RDA5820_Band_t;

typedef enum
{
    RDA5820_SPACE_100K = 0,
    RDA5820_SPACE_200K,
    RDA5820_SPACE_50K
} RDA5820_Space_t;

/* 1. 基础接口：供 TX 主线和 Debug 模块读写 RDA5820 寄存器。
 * 2. value/chip_id/freq_khz 不能传空指针，失败会返回 RDA5820_ERR_PARAM。
 */
RDA5820_Status_t RDA5820_Init(void);
RDA5820_Status_t RDA5820_ReadReg(uint8_t reg, uint16_t *value);
RDA5820_Status_t RDA5820_WriteReg(uint8_t reg, uint16_t value);
RDA5820_Status_t RDA5820_ReadChipId(uint16_t *chip_id);
RDA5820_Status_t RDA5820_SetFrequencyKHz(uint32_t freq_khz);
RDA5820_Status_t RDA5820_GetFrequencyKHz(uint32_t *freq_khz);

/* 1. TX 调试接口：保留 PA、ADC/PGA 的独立设置能力，方便现场调输出幅度和输入灵敏度。
 * 2. 正式发射优先调用 RDA5820_FM_TX_Set()，避免遗漏 band、TX 模式、频偏和 READY 等步骤。
 * 3. RDA5820_FM_TX_Set2() 为低噪声对比路径，不改变旧 Set() 行为。
 */
RDA5820_Status_t RDA5820_SetTxInputGain(uint8_t adc_gain_0_3, uint8_t pga_gain_0_7);
RDA5820_Status_t RDA5820_SetTxGain(uint8_t pa_gain_0_63, uint8_t pga_gain_0_7);
RDA5820_Status_t RDA5820_FM_TX_Set(uint32_t carrier_khz, uint16_t deviation_khz);
RDA5820_Status_t RDA5820_FM_TX_Set2(uint32_t carrier_khz, uint16_t deviation_khz);
RDA5820_Status_t RDA5820_FM_TX_Set2Gain(uint32_t carrier_khz,
                                        uint16_t deviation_khz,
                                        uint8_t adc_gain_0_3,
                                        uint8_t pga_gain_0_7);
RDA5820_Status_t RDA5820_FM_TX_Stop(void);

#ifdef __cplusplus
}
#endif

#endif
