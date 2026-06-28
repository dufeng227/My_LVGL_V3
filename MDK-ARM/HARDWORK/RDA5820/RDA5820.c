#include "RDA5820.h"
#include "MY_DELAY.h"
#include <stdio.h>

#define RDA5820_POWER_SOFT_RESET       0x0002U
#define RDA5820_POWER_DISABLE          0x0000U
#define RDA5820_POWER_ENABLE           0x0001U
#define RDA5820_POWER_HW933_READY      0xD201U
#define RDA5820_POWER_MONO             0x2000U

#define RDA5820_CHANNEL_CHAN_MASK      0xFFC0U
#define RDA5820_CHANNEL_TUNE           0x0010U
#define RDA5820_CHANNEL_BAND_MASK      0x000CU
#define RDA5820_CHANNEL_SPACE_MASK     0x0003U

#define RDA5820_WORK_MODE_MASK         0x000FU
#define RDA5820_FM_READY_BIT           0x0080U

#define RDA5820_TX_AUDIO_DEV_75K       0x00F0U
#define RDA5820_TX_AUDIO_DEV_REG_MAX   0x00FFU
#define RDA5820_TX_DEVIATION_REF_KHZ   75U
#define RDA5820_TX_PA_GAIN_MAX         63U
#define RDA5820_TX_ADC_GAIN_STABLE     1U
#define RDA5820_TX_PGA_GAIN_MAX        7U
#define RDA5820_TX_SET2_PA_GAIN        32U
#define RDA5820_TX_SET2_ADC_GAIN       0U
#define RDA5820_TX_SET2_PGA_GAIN       1U

static RDA5820_Band_t g_rda5820_band = RDA5820_BAND_87_108;
static RDA5820_Space_t g_rda5820_space = RDA5820_SPACE_100K;
static uint32_t g_rda5820_bottom_khz = RDA5820_BAND_87_108_BOTTOM_KHZ;
static uint32_t g_rda5820_top_khz = RDA5820_FREQ_MAX_KHZ;
static uint8_t g_rda5820_initialized = 0U;

static uint32_t RDA5820_GetSpaceKHz(RDA5820_Space_t space)
{
    /* 1. 函数作用：把 space 枚举转换成 kHz 步进。
     * 2. 边界处理：未知值回落到 100kHz，避免后续除法得到异常值。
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

static uint32_t RDA5820_GetBandBottomKHz(RDA5820_Band_t band)
{
    /* 1. 函数作用：返回 band 的起始频率，用于 CHAN 换算。
     * 2. TX 关注点：80MHz 必须以 76MHz 为起点计算。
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

static uint32_t RDA5820_GetBandTopKHz(RDA5820_Band_t band)
{
    /* 1. 函数作用：返回 band 的最高允许频率。
     * 2. 边界处理：USER、76~108 和 87~108 都按芯片当前上限处理。
     */
    if (band == RDA5820_BAND_76_91)
    {
        return 91000UL;
    }

    return RDA5820_FREQ_MAX_KHZ;
}

static RDA5820_Band_t RDA5820_DecodeBandFromChannelReg(uint16_t channel_reg)
{
    uint16_t band_bits = (uint16_t)((channel_reg & RDA5820_CHANNEL_BAND_MASK) >> 2);

    /* 1. 函数作用：从 0x03 低位解出硬件当前 band。
     * 2. 边界处理：寄存器值异常时回落到普通 FM band。
     */
    if (band_bits > (uint16_t)RDA5820_BAND_USER)
    {
        return RDA5820_BAND_87_108;
    }

    return (RDA5820_Band_t)band_bits;
}

static RDA5820_Space_t RDA5820_DecodeSpaceFromChannelReg(uint16_t channel_reg)
{
    /* 1. 函数作用：从 0x03 低位解出硬件当前频率步进。
     * 2. 边界处理：保留值按 100kHz 解释，方便调试继续输出可读频率。
     */
    switch (channel_reg & RDA5820_CHANNEL_SPACE_MASK)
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

static uint32_t RDA5820_ChannelToFrequencyKHz(RDA5820_Band_t band,
                                             RDA5820_Space_t space,
                                             uint32_t channel)
{
    /* 1. 函数作用：把 CHAN 换算为工程统一使用的 kHz 频率。
     * 2. 换算公式：频率 = band 起点 + CHAN * space。
     */
    return RDA5820_GetBandBottomKHz(band) + (channel * RDA5820_GetSpaceKHz(space));
}

static RDA5820_Band_t RDA5820_SelectBandForFrequencyKHz(uint32_t freq_khz)
{
    /* 1. 函数作用：按目标发射频率自动选择 TX 使用的 band。
     * 2. 关键处理：低于 87MHz 时不能使用 RDA5820_BAND_87_108。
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

static RDA5820_Status_t RDA5820_UpdateBits(uint8_t reg, uint16_t mask, uint16_t value)
{
    uint16_t temp;
    RDA5820_Status_t status;

    /* 1. 函数作用：执行“读-改-写”寄存器流程。
     * 2. 边界处理：读或写失败时直接返回，避免上层误以为配置已生效。
     */
    status = RDA5820_ReadReg(reg, &temp);
    if (status != RDA5820_OK)
    {
        return status;
    }

    temp &= (uint16_t)(~mask);
    temp |= (uint16_t)(value & mask);
    return RDA5820_WriteReg(reg, temp);
}

static RDA5820_Status_t RDA5820_WaitFmReady(uint32_t timeout_ms)
{
    uint32_t start_tick = HAL_GetTick();
    uint16_t ready_reg = 0;
    RDA5820_Status_t status;

    /* 1. 函数作用：等待 TX 调谐流程使用的 0x0B[7] FM_READY。
     * 2. 边界处理：timeout_ms 为 0 时只检查一次，避免硬件异常造成系统卡死。
     */
    do
    {
        status = RDA5820_ReadReg(RDA5820_REG_RSSI, &ready_reg);
        if (status != RDA5820_OK)
        {
            return status;
        }

        if ((ready_reg & RDA5820_FM_READY_BIT) != 0U)
        {
            return RDA5820_OK;
        }

        if (timeout_ms == 0U)
        {
            break;
        }

        my_delay_ms(1U);
    } while ((HAL_GetTick() - start_tick) < timeout_ms);

    printf("RDA5820 FM_READY timeout, 0x0B=0x%04X\r\n", ready_reg);
    return RDA5820_ERR_TIMEOUT;
}

static RDA5820_Status_t RDA5820_ProgramUserBand(void)
{
    RDA5820_Status_t status;

    /* 1. 函数作用：配置 USER band 为 65MHz~109MHz。
     * 2. 使用场景：目标频率低于 76MHz 时才会触发，常见 80MHz 不会走这里。
     */
    status = RDA5820_WriteReg(RDA5820_REG_USER_BAND_BOTTOM,
                              (uint16_t)(RDA5820_FREQ_MIN_KHZ / 100UL));
    if (status != RDA5820_OK)
    {
        return status;
    }

    return RDA5820_WriteReg(RDA5820_REG_USER_BAND_TOP,
                            (uint16_t)(RDA5820_FREQ_MAX_KHZ / 100UL));
}

static RDA5820_Status_t RDA5820_SetTxMode(void)
{
    /* 1. 函数作用：切换到 FM TX 模式。
     * 2. 硬件语义：0x40[3:0]=1 表示 TX，其他位保持不变。
     */
    return RDA5820_UpdateBits(RDA5820_REG_WORK_MODE,
                              RDA5820_WORK_MODE_MASK,
                              (uint16_t)RDA5820_MODE_TX);
}

static RDA5820_Status_t RDA5820_ForceMono(void)
{
    /* 1. 函数作用：给 TX_Set2 低杂波对比路径保留 MONO 位配置。
     * 2. 硬件语义：0x02[13] 为 MONO，置 1 后减少 stereo/pilot 类内部链路对发射对比的影响。
     * 3. 边界保护：只通过读改写设置 bit13，保留 ENABLE、CLK_MODE 等其他位。
     */
    return RDA5820_UpdateBits(RDA5820_REG_POWER,
                              RDA5820_POWER_MONO,
                              RDA5820_POWER_MONO);
}

static RDA5820_Status_t RDA5820_SetBandSpaceInternal(RDA5820_Band_t band,
                                                     RDA5820_Space_t space)
{
    uint16_t value;
    RDA5820_Status_t status;

    if ((band > RDA5820_BAND_USER) || (space > RDA5820_SPACE_50K))
    {
        return RDA5820_ERR_PARAM;
    }

    /* 1. 函数作用：设置当前 TX 频率使用的 band 和 space。
     * 2. 边界处理：USER band 先写上下限，失败则不更新本地状态。
     */
    if (band == RDA5820_BAND_USER)
    {
        status = RDA5820_ProgramUserBand();
        if (status != RDA5820_OK)
        {
            return status;
        }
    }

    value = (uint16_t)((((uint16_t)band << 2) & RDA5820_CHANNEL_BAND_MASK) |
                       ((uint16_t)space & RDA5820_CHANNEL_SPACE_MASK));
    status = RDA5820_UpdateBits(RDA5820_REG_CHANNEL,
                                (uint16_t)(RDA5820_CHANNEL_BAND_MASK | RDA5820_CHANNEL_SPACE_MASK),
                                value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    g_rda5820_band = band;
    g_rda5820_space = space;
    g_rda5820_bottom_khz = RDA5820_GetBandBottomKHz(band);
    g_rda5820_top_khz = RDA5820_GetBandTopKHz(band);
    return RDA5820_OK;
}

static uint8_t RDA5820_ConvertDeviationKHzToAudioDev(uint16_t deviation_khz)
{
    uint32_t dev_reg;

    /* 1. 函数作用：把目标频偏 kHz 换算为 0x68[7:0] FMTX_AUDIO_DEV。
     * 2. 换算依据：当前按 75kHz -> 0xF0 做线性近似。
     * 3. 边界处理：超过 0xFF 时钳位，实际频偏仍需 SDR/频谱仪校准。
     */
    dev_reg = ((uint32_t)deviation_khz * (uint32_t)RDA5820_TX_AUDIO_DEV_75K) /
              (uint32_t)RDA5820_TX_DEVIATION_REF_KHZ;
    if (dev_reg > RDA5820_TX_AUDIO_DEV_REG_MAX)
    {
        return (uint8_t)RDA5820_TX_AUDIO_DEV_REG_MAX;
    }

    return (uint8_t)dev_reg;
}

static RDA5820_Status_t RDA5820_SetTxAudioDeviationKHz(uint16_t deviation_khz)
{
    uint16_t value;
    RDA5820_Status_t status;

    /* 1. 函数作用：写 0x68[7:0]，设置 TX 音频调制度。
     * 2. 关键保护：0x68 高位保存 ADC/PGA 增益，只改低 8 位。
     */
    status = RDA5820_ReadReg(RDA5820_REG_TX_INPUT_GAIN, &value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    value &= 0xFF00U;
    value |= (uint16_t)RDA5820_ConvertDeviationKHzToAudioDev(deviation_khz);
    return RDA5820_WriteReg(RDA5820_REG_TX_INPUT_GAIN, value);
}

static RDA5820_Status_t RDA5820_SetTxPaGainOnly(uint8_t pa_gain_0_63)
{
    uint16_t value;
    RDA5820_Status_t status;

    if (pa_gain_0_63 > 63U)
    {
        return RDA5820_ERR_PARAM;
    }

    /* 1. 函数作用：只设置 TX PA 输出功率，不碰 0x68 输入增益和频偏。
     * 2. 使用场景：Set2 需要独立降低 PA，避免复用旧 SetTxGain() 时顺带写入旧 ADC/PGA 配置。
     * 3. 边界保护：只改 0x41[5:0] TXPA_GAIN，高位保持芯片当前状态。
     */
    status = RDA5820_ReadReg(RDA5820_REG_TX_PA_GAIN, &value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    value &= 0xFFC0U;
    value |= (uint16_t)(pa_gain_0_63 & 0x3FU);
    return RDA5820_WriteReg(RDA5820_REG_TX_PA_GAIN, value);
}

static RDA5820_Status_t RDA5820_SetTxInputGainAndDeviation(uint8_t adc_gain_0_3,
                                                           uint8_t pga_gain_0_7,
                                                           uint16_t deviation_khz)
{
    uint16_t value;

    if ((adc_gain_0_3 > 3U) || (pga_gain_0_7 > 7U))
    {
        return RDA5820_ERR_PARAM;
    }

    /* 1. 函数作用：一次性写 0x68 的 TX ADC、PGA 和 FMTX_AUDIO_DEV。
     * 2. 对比目的：Set2 不走旧流程“先写 0xF0 默认值再覆盖”，减少配置瞬间的中间态。
     * 3. 位定义：0x68[9:8] 为 ADC，0x68[12:10] 为 PGA，0x68[7:0] 为音频调制度。
     */
    value = (uint16_t)RDA5820_ConvertDeviationKHzToAudioDev(deviation_khz);
    value |= (uint16_t)((uint16_t)adc_gain_0_3 << 8);
    value |= (uint16_t)((uint16_t)pga_gain_0_7 << 10);
    return RDA5820_WriteReg(RDA5820_REG_TX_INPUT_GAIN, value);
}

RDA5820_Status_t RDA5820_ReadReg(uint8_t reg, uint16_t *value)
{
    uint8_t high_byte;
    uint8_t low_byte;
    IIC_Device_t old_device;

    if (value == 0)
    {
        return RDA5820_ERR_PARAM;
    }

    /* 1. 函数作用：读取 RDA5820 16 位寄存器。
     * 2. 总线保护：进入前保存当前软件 I2C 设备，退出或失败时恢复，避免影响 SI5351。
     * 3. 通信路径：统一走 MY_I2C 的 IIC_DEVICE_RDA5820，不再使用旧版独立软件 I2C。
     */
    old_device = IIC_Get_Device();
    IIC_Select_Device(IIC_DEVICE_RDA5820);

    IIC_Start();
    IIC_Send_Byte((uint8_t)((RDA5820_I2C_ADDR << 1) | 0U));
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        IIC_Select_Device(old_device);
        printf("RDA5820 read addr ack fail, reg=0x%02X\r\n", reg);
        return RDA5820_ERR_I2C;
    }

    IIC_Send_Byte(reg);
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        IIC_Select_Device(old_device);
        printf("RDA5820 read reg ack fail, reg=0x%02X\r\n", reg);
        return RDA5820_ERR_I2C;
    }

    IIC_Start();
    IIC_Send_Byte((uint8_t)((RDA5820_I2C_ADDR << 1) | 1U));
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        IIC_Select_Device(old_device);
        printf("RDA5820 read data ack fail, reg=0x%02X\r\n", reg);
        return RDA5820_ERR_I2C;
    }

    high_byte = IIC_Read_Byte(1U);
    low_byte = IIC_Read_Byte(0U);
    IIC_Stop();
    IIC_Select_Device(old_device);

    *value = (uint16_t)(((uint16_t)high_byte << 8) | low_byte);
    return RDA5820_OK;
}

RDA5820_Status_t RDA5820_WriteReg(uint8_t reg, uint16_t value)
{
    IIC_Device_t old_device;

    /* 1. 函数作用：写入 RDA5820 16 位寄存器。
     * 2. 总线保护：任意 ACK 失败都会释放总线并恢复旧 I2C 设备选择。
     * 3. 通信路径：统一走 MY_I2C 的 IIC_DEVICE_RDA5820，不再使用旧版独立软件 I2C。
     */
    old_device = IIC_Get_Device();
    IIC_Select_Device(IIC_DEVICE_RDA5820);

    IIC_Start();
    IIC_Send_Byte((uint8_t)((RDA5820_I2C_ADDR << 1) | 0U));
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        IIC_Select_Device(old_device);
        printf("RDA5820 write addr ack fail, reg=0x%02X\r\n", reg);
        return RDA5820_ERR_I2C;
    }

    IIC_Send_Byte(reg);
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        IIC_Select_Device(old_device);
        printf("RDA5820 write reg ack fail, reg=0x%02X\r\n", reg);
        return RDA5820_ERR_I2C;
    }

    IIC_Send_Byte((uint8_t)(value >> 8));
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        IIC_Select_Device(old_device);
        printf("RDA5820 write high byte fail, reg=0x%02X\r\n", reg);
        return RDA5820_ERR_I2C;
    }

    IIC_Send_Byte((uint8_t)(value & 0x00FFU));
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        IIC_Select_Device(old_device);
        printf("RDA5820 write low byte fail, reg=0x%02X\r\n", reg);
        return RDA5820_ERR_I2C;
    }

    IIC_Stop();
    IIC_Select_Device(old_device);
    return RDA5820_OK;
}

RDA5820_Status_t RDA5820_ReadChipId(uint16_t *chip_id)
{
    if (chip_id == 0)
    {
        return RDA5820_ERR_PARAM;
    }

    return RDA5820_ReadReg(RDA5820_REG_CHIP_ID, chip_id);
}

RDA5820_Status_t RDA5820_Init(void)
{
    uint16_t chip_id;
    RDA5820_Status_t status;

    /* 1. 函数作用：按 V3 工程已验证流程完成 RDA5820 一次性上电准备。
     * 2. 执行顺序：读 ID -> 软复位 -> 使能 -> 写 0xD201 工作配置。
     * 3. 边界处理：成功后置位 initialized，避免 main 和业务层重复复位造成卡顿。
     */
    if (g_rda5820_initialized != 0U)
    {
        return RDA5820_OK;
    }

    my_delay_ms(2U);

    status = RDA5820_ReadChipId(&chip_id);
    if (status != RDA5820_OK)
    {
        return status;
    }

    printf("RDA5820 ID=0x%04X\r\n", chip_id);
    if ((uint8_t)(chip_id >> 8) != RDA5820_CHIP_ID_HIGH)
    {
        return RDA5820_ERR_ID;
    }

    status = RDA5820_WriteReg(RDA5820_REG_POWER, RDA5820_POWER_SOFT_RESET);
    if (status != RDA5820_OK)
    {
        return status;
    }
    my_delay_ms(2U);

    status = RDA5820_WriteReg(RDA5820_REG_POWER, RDA5820_POWER_ENABLE);
    if (status != RDA5820_OK)
    {
        return status;
    }
    my_delay_ms(2U);

    status = RDA5820_WriteReg(RDA5820_REG_POWER, RDA5820_POWER_HW933_READY);
    if (status != RDA5820_OK)
    {
        return status;
    }
    my_delay_ms(2U);

    g_rda5820_initialized = 1U;
    return RDA5820_OK;
}

RDA5820_Status_t RDA5820_SetFrequencyKHz(uint32_t freq_khz)
{
    uint32_t space_khz;
    uint32_t offset_khz;
    uint32_t channel;
    uint16_t reg_value;
    RDA5820_Status_t status;

    /* 1. 函数作用：按当前 band/space 设置 RDA5820 发射载波频率。
     * 2. TX 主线：这里写入 0x03 的 CHAN/band/space，随后等待 FM_READY。
     * 3. 边界处理：频率超范围、未对齐步进或 CHAN 溢出时直接返回参数错误。
     */
    if ((freq_khz < RDA5820_FREQ_MIN_KHZ) || (freq_khz > RDA5820_FREQ_MAX_KHZ))
    {
        return RDA5820_ERR_PARAM;
    }

    if ((freq_khz < g_rda5820_bottom_khz) || (freq_khz > g_rda5820_top_khz))
    {
        return RDA5820_ERR_PARAM;
    }

    space_khz = RDA5820_GetSpaceKHz(g_rda5820_space);
    offset_khz = freq_khz - g_rda5820_bottom_khz;
    if ((space_khz == 0UL) || ((offset_khz % space_khz) != 0UL))
    {
        return RDA5820_ERR_PARAM;
    }

    channel = offset_khz / space_khz;
    if (channel > 0x03FFUL)
    {
        return RDA5820_ERR_PARAM;
    }

    status = RDA5820_ReadReg(RDA5820_REG_CHANNEL, &reg_value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    reg_value &= (uint16_t)(~RDA5820_CHANNEL_CHAN_MASK);
    reg_value |= (uint16_t)((channel & 0x03FFUL) << 6);
    reg_value |= RDA5820_CHANNEL_TUNE;

    status = RDA5820_WriteReg(RDA5820_REG_CHANNEL, reg_value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    return RDA5820_WaitFmReady(500U);
}

RDA5820_Status_t RDA5820_GetFrequencyKHz(uint32_t *freq_khz)
{
    uint16_t channel_reg;
    uint32_t channel;
    RDA5820_Band_t band;
    RDA5820_Space_t space;
    RDA5820_Status_t status;

    if (freq_khz == 0)
    {
        return RDA5820_ERR_PARAM;
    }

    /* 1. 函数作用：回读当前手动设置的 TX 频率。
     * 2. 关键规则：TX 调谐按 0x03 的 CHAN/band/space 解码，不把 0x0A READCHAN 当作主频率。
     */
    status = RDA5820_ReadReg(RDA5820_REG_CHANNEL, &channel_reg);
    if (status != RDA5820_OK)
    {
        return status;
    }

    band = RDA5820_DecodeBandFromChannelReg(channel_reg);
    space = RDA5820_DecodeSpaceFromChannelReg(channel_reg);
    channel = (uint32_t)((channel_reg & RDA5820_CHANNEL_CHAN_MASK) >> 6);

    *freq_khz = RDA5820_ChannelToFrequencyKHz(band, space, channel);
    if ((*freq_khz < RDA5820_GetBandBottomKHz(band)) || (*freq_khz > RDA5820_GetBandTopKHz(band)))
    {
        return RDA5820_ERR_PARAM;
    }

    return RDA5820_OK;
}

RDA5820_Status_t RDA5820_SetTxInputGain(uint8_t adc_gain_0_3, uint8_t pga_gain_0_7)
{
    uint16_t value;
    RDA5820_Status_t status;

    if ((adc_gain_0_3 > 3U) || (pga_gain_0_7 > 7U))
    {
        return RDA5820_ERR_PARAM;
    }

    /* 1. 函数作用：按官方顺序设置 TX ADC/PGA 输入增益。
     * 2. 默认低 8 位先写 0xF0，后续 RDA5820_FM_TX_Set() 会按目标频偏覆盖低 8 位。
     */
    value = (uint16_t)(0x00F0U | ((uint16_t)adc_gain_0_3 << 8));
    status = RDA5820_WriteReg(RDA5820_REG_TX_INPUT_GAIN, value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_ReadReg(RDA5820_REG_TX_INPUT_GAIN, &value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    value |= (uint16_t)((uint16_t)pga_gain_0_7 << 10);
    return RDA5820_WriteReg(RDA5820_REG_TX_INPUT_GAIN, value);
}

RDA5820_Status_t RDA5820_SetTxGain(uint8_t pa_gain_0_63, uint8_t pga_gain_0_7)
{
    uint16_t value;
    RDA5820_Status_t status;

    if ((pa_gain_0_63 > 63U) || (pga_gain_0_7 > 7U))
    {
        return RDA5820_ERR_PARAM;
    }

    /* 1. 函数作用：设置 TX PA 输出功率和输入 PGA。
     * 2. 硬件语义：0x41[5:0] 为 TXPA_GAIN，63 表示当前最大输出配置。
     */
    status = RDA5820_ReadReg(RDA5820_REG_TX_PA_GAIN, &value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    value &= 0xFFC0U;
    value |= (uint16_t)(pa_gain_0_63 & 0x3FU);
    status = RDA5820_WriteReg(RDA5820_REG_TX_PA_GAIN, value);
    if (status != RDA5820_OK)
    {
        return status;
    }

    return RDA5820_SetTxInputGain(RDA5820_TX_ADC_GAIN_STABLE, pga_gain_0_7);
}

RDA5820_Status_t RDA5820_FM_TX_Set(uint32_t carrier_khz, uint16_t deviation_khz)
{
    RDA5820_Status_t status;
    RDA5820_Band_t tx_band;

    /* 1. 函数作用：一站式配置 RDA5820 FM TX 发射。
     * 2. 参数语义：carrier_khz 为载波 kHz，deviation_khz 为目标频偏 kHz。
     * 3. 执行顺序：初始化 -> band -> TX 模式 -> 最大 PA/稳定输入增益 -> 频偏 -> 载波。
     */
    status = RDA5820_Init();
    if (status != RDA5820_OK)
    {
        return status;
    }

    tx_band = RDA5820_SelectBandForFrequencyKHz(carrier_khz);
    status = RDA5820_SetBandSpaceInternal(tx_band, RDA5820_SPACE_100K);
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_SetTxMode();
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_SetTxGain(RDA5820_TX_PA_GAIN_MAX, RDA5820_TX_PGA_GAIN_MAX);
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_SetTxAudioDeviationKHz(deviation_khz);
    if (status != RDA5820_OK)
    {
        return status;
    }

    return RDA5820_SetFrequencyKHz(carrier_khz);
}

RDA5820_Status_t RDA5820_FM_TX_Set2(uint32_t carrier_khz, uint16_t deviation_khz)
{
    /* 1. 函数作用：保留 Set2 的默认低噪声对比配置。
     * 2. 参数语义：carrier_khz 是载波频率，deviation_khz 是目标频偏，单位均沿用旧接口。
     * 3. 关键动作：默认继续使用 ADC=0、PGA=1，保证之前的频谱对比基准不变化。
     */
    return RDA5820_FM_TX_Set2Gain(carrier_khz,
                                  deviation_khz,
                                  RDA5820_TX_SET2_ADC_GAIN,
                                  RDA5820_TX_SET2_PGA_GAIN);
}

RDA5820_Status_t RDA5820_FM_TX_Set2Gain(uint32_t carrier_khz,
                                        uint16_t deviation_khz,
                                        uint8_t adc_gain_0_3,
                                        uint8_t pga_gain_0_7)
{
    RDA5820_Status_t status;
    RDA5820_Band_t tx_band;

    if ((adc_gain_0_3 > 3U) || (pga_gain_0_7 > 7U))
    {
        return RDA5820_ERR_PARAM;
    }

    /* 1. 函数作用：按 Set2 思路启动 TX，但允许现场指定 ADC/PGA 输入增益。
     * 2. 参数语义：adc_gain_0_3 写入 0x68[9:8]，pga_gain_0_7 写入 0x68[12:10]。
     * 3. 关键动作：PA 固定为 Set2 中等值 32，MONO 强制打开，只改变基带输入灵敏度。
     * 4. 边界保护：ADC 只允许 0~3，PGA 只允许 0~7，超范围直接返回参数错误。
     */
    status = RDA5820_Init();
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_ForceMono();
    if (status != RDA5820_OK)
    {
        return status;
    }

    tx_band = RDA5820_SelectBandForFrequencyKHz(carrier_khz);
    status = RDA5820_SetBandSpaceInternal(tx_band, RDA5820_SPACE_100K);
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_SetTxMode();
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_SetTxPaGainOnly(RDA5820_TX_SET2_PA_GAIN);
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_SetTxInputGainAndDeviation(adc_gain_0_3,
                                                pga_gain_0_7,
                                                deviation_khz);
    if (status != RDA5820_OK)
    {
        return status;
    }

    return RDA5820_SetFrequencyKHz(carrier_khz);
}

RDA5820_Status_t RDA5820_FM_TX_Stop(void)
{
    uint16_t pa_reg;
    RDA5820_Status_t status;

    /* 1. 函数作用：真正停止 RDA5820 FM TX 输出，而不是只停止外部 AD9959 调制信号。
     * 2. 执行顺序：先把 PA 降到最低，再退出 TX 工作模式，最后清 0x02[0] ENABLE。
     * 3. 边界处理：任一步 I2C 失败都返回错误；成功关闭后清 initialized，下次 TX_Set 会重新初始化。
     */
    status = RDA5820_ReadReg(RDA5820_REG_TX_PA_GAIN, &pa_reg);
    if (status != RDA5820_OK)
    {
        return status;
    }

    pa_reg &= 0xFFC0U;
    status = RDA5820_WriteReg(RDA5820_REG_TX_PA_GAIN, pa_reg);
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_UpdateBits(RDA5820_REG_WORK_MODE,
                                RDA5820_WORK_MODE_MASK,
                                (uint16_t)RDA5820_MODE_IDLE);
    if (status != RDA5820_OK)
    {
        return status;
    }

    status = RDA5820_WriteReg(RDA5820_REG_POWER, RDA5820_POWER_DISABLE);
    if (status != RDA5820_OK)
    {
        return status;
    }

    g_rda5820_initialized = 0U;
    return RDA5820_OK;
}
