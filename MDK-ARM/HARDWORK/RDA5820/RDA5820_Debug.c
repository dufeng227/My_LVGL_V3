#include "RDA5820_Debug.h"
#include <stdio.h>

#define RDA5820_DEBUG_CHANNEL_CHAN_MASK     0xFFC0U
#define RDA5820_DEBUG_CHANNEL_BAND_MASK     0x000CU
#define RDA5820_DEBUG_CHANNEL_SPACE_MASK    0x0003U
#define RDA5820_DEBUG_STATUS_READCHAN_MASK  0x03FFU
#define RDA5820_DEBUG_FM_READY_BIT          0x0080U
#define RDA5820_DEBUG_TX_DEVIATION_KHZ      75U

static uint32_t RDA5820_DebugGetSpaceKHz(RDA5820_Space_t space)
{
    /* 1. 函数作用：把调试回读中的 space 枚举转成 kHz。
     * 2. 边界处理：未知值按 100kHz 显示，避免调试信息中断。
     */
    switch (space)
    {
        case RDA5820_SPACE_200K:
            return 200UL;

        case RDA5820_SPACE_50K:
            return 50UL;

        case RDA5820_SPACE_100K:
        default:
            return 100UL;
    }
}

static uint32_t RDA5820_DebugGetBandBottomKHz(RDA5820_Band_t band)
{
    /* 1. 函数作用：返回 band 起点，用于调试打印频率换算。
     * 2. 关键规则：76~108MHz 和 76~91MHz 都以 76000kHz 为起点。
     */
    switch (band)
    {
        case RDA5820_BAND_76_91:
        case RDA5820_BAND_76_108:
            return RDA5820_BAND_76_91_BOTTOM_KHZ;

        case RDA5820_BAND_USER:
            return RDA5820_BAND_USER_BOTTOM_KHZ;

        case RDA5820_BAND_87_108:
        default:
            return RDA5820_BAND_87_108_BOTTOM_KHZ;
    }
}

static RDA5820_Band_t RDA5820_DebugDecodeBandFromChannelReg(uint16_t channel_reg)
{
    uint16_t band_bits = (uint16_t)((channel_reg & RDA5820_DEBUG_CHANNEL_BAND_MASK) >> 2);

    if (band_bits > (uint16_t)RDA5820_BAND_USER)
    {
        return RDA5820_BAND_87_108;
    }

    return (RDA5820_Band_t)band_bits;
}

static RDA5820_Space_t RDA5820_DebugDecodeSpaceFromChannelReg(uint16_t channel_reg)
{
    switch (channel_reg & RDA5820_DEBUG_CHANNEL_SPACE_MASK)
    {
        case (uint16_t)RDA5820_SPACE_200K:
            return RDA5820_SPACE_200K;

        case (uint16_t)RDA5820_SPACE_50K:
            return RDA5820_SPACE_50K;

        case (uint16_t)RDA5820_SPACE_100K:
        default:
            return RDA5820_SPACE_100K;
    }
}

static uint32_t RDA5820_DebugChannelToFrequencyKHz(RDA5820_Band_t band,
                                                   RDA5820_Space_t space,
                                                   uint32_t channel)
{
    return RDA5820_DebugGetBandBottomKHz(band) + (channel * RDA5820_DebugGetSpaceKHz(space));
}

static RDA5820_Band_t RDA5820_DebugSelectTxBandForFrequencyKHz(uint32_t freq_khz)
{
    /* 1. 函数作用：按目标载波推导应使用的 TX band 名称。
     * 2. 预期结果：80MHz 显示 RDA5820_BAND_76_108。
     */
    if (freq_khz < RDA5820_BAND_76_91_BOTTOM_KHZ)
    {
        return RDA5820_BAND_USER;
    }

    if (freq_khz < RDA5820_BAND_87_108_BOTTOM_KHZ)
    {
        return RDA5820_BAND_76_108;
    }

    return RDA5820_BAND_87_108;
}

static const char *RDA5820_DebugGetBandName(RDA5820_Band_t band)
{
    switch (band)
    {
        case RDA5820_BAND_87_108:
            return "RDA5820_BAND_87_108";

        case RDA5820_BAND_76_91:
            return "RDA5820_BAND_76_91";

        case RDA5820_BAND_76_108:
            return "RDA5820_BAND_76_108";

        case RDA5820_BAND_USER:
            return "RDA5820_BAND_USER";

        default:
            return "RDA5820_BAND_UNKNOWN";
    }
}

void RDA5820_FM_TX_Print_Test(uint32_t freq_khz)
{
    RDA5820_Status_t ret;
    RDA5820_Band_t tx_band;
    uint16_t chip_id = 0;
    uint16_t mode_reg = 0;
    uint16_t pa_reg = 0;
    uint16_t input_gain_reg = 0;
    uint16_t ready_reg = 0;
    uint16_t channel_reg = 0;
    uint16_t status_reg = 0;
    uint32_t now_freq_khz = 0;
    uint32_t reg03_channel = 0;
    uint32_t reg03_freq_khz = 0;
    uint32_t reg0a_channel = 0;
    uint32_t reg0a_freq_khz = 0;
    RDA5820_Band_t reg03_band;
    RDA5820_Space_t reg03_space;

    /* 1. 函数作用：按 75kHz 默认频偏启动 TX，并打印关键寄存器。
     * 2. 调试重点：确认 80MHz 是否进入 76~108MHz band，以及 0x68 低 8 位是否为 0xF0。
     */
    tx_band = RDA5820_DebugSelectTxBandForFrequencyKHz(freq_khz);
    ret = RDA5820_FM_TX_Set(freq_khz, RDA5820_DEBUG_TX_DEVIATION_KHZ);
    if (ret != RDA5820_OK)
    {
        printf("RDA5820_FM_TX_Set failed, freq=%lu kHz, dev=%u kHz, ret=%d\r\n",
               (unsigned long)freq_khz,
               (unsigned int)RDA5820_DEBUG_TX_DEVIATION_KHZ,
               ret);
        return;
    }

    ret = RDA5820_ReadChipId(&chip_id);
    if (ret != RDA5820_OK)
    {
        printf("RDA5820_ReadChipId failed, ret=%d\r\n", ret);
        return;
    }

    (void)RDA5820_GetFrequencyKHz(&now_freq_khz);
    (void)RDA5820_ReadReg(RDA5820_REG_CHANNEL, &channel_reg);
    (void)RDA5820_ReadReg(RDA5820_REG_STATUS, &status_reg);
    (void)RDA5820_ReadReg(RDA5820_REG_WORK_MODE, &mode_reg);
    (void)RDA5820_ReadReg(RDA5820_REG_TX_PA_GAIN, &pa_reg);
    (void)RDA5820_ReadReg(RDA5820_REG_TX_INPUT_GAIN, &input_gain_reg);
    (void)RDA5820_ReadReg(RDA5820_REG_RSSI, &ready_reg);

    reg03_band = RDA5820_DebugDecodeBandFromChannelReg(channel_reg);
    reg03_space = RDA5820_DebugDecodeSpaceFromChannelReg(channel_reg);
    reg03_channel = (uint32_t)((channel_reg & RDA5820_DEBUG_CHANNEL_CHAN_MASK) >> 6);
    reg03_freq_khz = RDA5820_DebugChannelToFrequencyKHz(reg03_band, reg03_space, reg03_channel);
    reg0a_channel = (uint32_t)(status_reg & RDA5820_DEBUG_STATUS_READCHAN_MASK);
    reg0a_freq_khz = RDA5820_DebugChannelToFrequencyKHz(reg03_band, reg03_space, reg0a_channel);

    printf("RDA5820 chip_id=0x%04X\r\n", chip_id);
    printf("RDA5820 FM TX start\r\n");
    printf("TX carrier target=%lu kHz, band=%s\r\n",
           (unsigned long)freq_khz,
           RDA5820_DebugGetBandName(tx_band));
    printf("TX freq=%lu kHz (0x03 readback)\r\n", (unsigned long)now_freq_khz);
    printf("REG03_CHANNEL=0x%04X, chan=%lu, band=%s, space=%lu kHz, freq_from_reg03=%lu kHz\r\n",
           channel_reg,
           (unsigned long)reg03_channel,
           RDA5820_DebugGetBandName(reg03_band),
           (unsigned long)RDA5820_DebugGetSpaceKHz(reg03_space),
           (unsigned long)reg03_freq_khz);
    printf("REG0A_STATUS=0x%04X, readchan=%lu, freq_if_from_reg0a=%lu kHz\r\n",
           status_reg,
           (unsigned long)reg0a_channel,
           (unsigned long)reg0a_freq_khz);
    printf("WORK_MODE=0x%04X, low4=0x%X\r\n",
           mode_reg,
           (unsigned int)(mode_reg & 0x000F));
    printf("TX_PA_REG=0x%04X, pa_low6=%u\r\n",
           pa_reg,
           (unsigned int)(pa_reg & 0x003FU));
    printf("TX_INPUT_GAIN_REG=0x%04X\r\n", input_gain_reg);
    printf("FMTX_AUDIO_DEV=0x%02X\r\n", (unsigned int)(input_gain_reg & 0x00FFU));
    printf("FM_READY_REG=0x%04X, ready=%u\r\n",
           ready_reg,
           (unsigned int)((ready_reg & RDA5820_DEBUG_FM_READY_BIT) != 0U));
}
