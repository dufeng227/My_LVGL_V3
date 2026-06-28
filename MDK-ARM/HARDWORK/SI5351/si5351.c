#include "si5351.h"
#include "MY_I2C.h"
#include "gpio.h"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

/* 设置相位一定要注意分频比，否则会出现相位设置不准的问题。
 * 最高移相为 128 个四分之一 VCO 周期；若分频等于 32，则约可覆盖 360 度。
 * 本文件的主体逻辑来自 SI5351PROMAX，只把 I2C 访问层适配到当前 H750 工程。 */

/* -------------------- 配置常量 -------------------- */
#define XTAL_FREQ                 25000000UL
#define PLL_FREQ                  600000000UL
#define CLKin_FREQ                10000000UL

#define PHASE_BASE_ADDR           165u
#define PHASE_MAX_CHANNEL         5u
#define PHASE_MASK                0x7Fu
#define DRIVE_MASK                0x03u

/* SI5351 常用寄存器地址：只列出 PROMAX 驱动实际访问到的部分。 */
#define SI5351_REG_STATUS         0u
#define SI5351_REG_INT_STATUS     1u
#define SI5351_REG_SYS_INIT       2u
#define SI5351_REG_OUTPUT_ENABLE  3u
#define SI5351_REG_PLL_SOURCE     15u
#define SI5351_REG_CLK_CTRL_BASE  16u
#define SI5351_REG_PLLA_BASE      26u
#define SI5351_REG_PLLB_BASE      34u
#define SI5351_REG_PLL_RESET      177u

/* 1. clk_enable_mask 与 SI5351 寄存器 3 对齐：1=关闭输出，0=打开输出。
 * 2. 初始化时全部关闭，设置某一路频率后再打开对应输出。
 * 3. 该变量只记录软件期望状态，最终状态以寄存器 3 为准。 */
static uint8_t clk_enable_mask = 0xFFu;

/* Multisynth 基地址表：CLK0..CLK7 每路 8 个寄存器。 */
static const uint8_t MS_BASE_ADDR[8] =
{
    42u, 50u, 58u, 66u, 74u, 82u, 90u, 98u
};

/* 1. 这里保留 PROMAX 的默认 PLL 分配：CLK0~CLK3 用 PLLA，CLK4~CLK7 用 PLLB。
 * 2. 为兼容旧 si5351_set_ms_source()，该表改成可写；旧业务代码可把 CLK1 切到 PLLB。
 * 3. SI5351_SetFrequency() 会根据该表决定控制寄存器 bit5。 */
static uint8_t pll_source_mask[8] =
{
    0u, 0u, 0u, 0u,
    1u, 1u, 1u, 1u
};

struct SI5351_struct SI5351C = { .Slv_Address = SI5351_I2C_ADDR_7BIT };
uint64_t clk_freq[8] = {0ULL};

static uint8_t SI5351P_WriteReg(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);
static uint8_t SI5351P_ReadReg(uint8_t dev_addr, uint8_t reg_addr);
static bool read_ms_regs_and_reconstruct(uint8_t baseAddr, uint32_t *out_a, uint32_t *out_P2, uint32_t *out_P3);
static uint8_t drive_ma_to_bits(uint8_t ma);
static uint8_t bits_to_drive_ma(uint8_t bits);

/* 1. 适配 PROMAX 原驱动中的 I2C2_Write_REG/I2C2_Read_REG 调用。
 * 2. 宏的参数保持原来的 dev_addr/reg_addr/data 形态，尽量少改原驱动正文。
 * 3. dev_addr 传入 7 位地址 0x61，底层 MY_I2C 会在发地址时再左移。 */
#define I2C2_Write_REG(dev_addr, reg_addr, data)  SI5351P_WriteReg((dev_addr), (reg_addr), (data))
#define I2C2_Read_REG(dev_addr, reg_addr)         SI5351P_ReadReg((dev_addr), (reg_addr))

/*
 * 函数作用：把 SI5351PROMAX 的单字节写寄存器请求接到当前工程软 IIC。
 * 输入输出：dev_addr 是 7 位 I2C 地址，reg_addr 是 SI5351 寄存器地址，data 是写入值。
 * 关键状态：本工程 MY_I2C 同时服务 SI5351 和 RDA5820，因此访问前后要恢复设备选择。
 */
static uint8_t SI5351P_WriteReg(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    IIC_Device_t previous_device;
    uint8_t result;

    /* 步骤1：保存当前软 IIC 目标，避免 SI5351 写寄存器破坏 RDA5820 的后续访问现场。 */
    previous_device = IIC_Get_Device();

    /* 步骤2：切到 SI5351 引脚；dev_addr 保持 7 位地址，底层发送时会自动左移。 */
    IIC_Select_Device(IIC_DEVICE_SI5351);
    result = IIC_Write_OneByte(dev_addr, reg_addr, data);

    /* 步骤3：恢复进入函数前的软 IIC 目标，让多设备共享总线逻辑保持可预期。 */
    IIC_Select_Device(previous_device);
    return result;
}

/*
 * 函数作用：把 SI5351PROMAX 的单字节读寄存器请求接到当前工程软 IIC。
 * 输入输出：dev_addr 是 7 位 I2C 地址，reg_addr 是 SI5351 寄存器地址，返回寄存器值。
 * 关键状态：当前 MY_I2C 读接口不返回 ACK 状态，因此这里保持 PROMAX 原来的直接读值风格。
 */
static uint8_t SI5351P_ReadReg(uint8_t dev_addr, uint8_t reg_addr)
{
    IIC_Device_t previous_device;
    uint8_t reg_value;

    /* 步骤1：保存当前设备选择，防止读寄存器后影响同一套软 IIC 上的其他器件。 */
    previous_device = IIC_Get_Device();

    /* 步骤2：切换到 SI5351 引脚并读取目标寄存器。 */
    IIC_Select_Device(IIC_DEVICE_SI5351);
    reg_value = IIC_Read_OneByte(dev_addr, reg_addr);

    /* 步骤3：恢复现场，并把读取值返回给 PROMAX 原驱动逻辑。 */
    IIC_Select_Device(previous_device);
    return reg_value;
}

/* ---------- 初始化函数 ---------- */
void SI5351C_Init(void)
{
    uint32_t mult;
    uint32_t P1;
    uint32_t P2;
    uint32_t P3;

    /* 步骤1：固定使用当前板卡的 SI5351C 7 位地址 0x61，避免外部误改为 8 位地址。 */
    SI5351C.Slv_Address = SI5351_I2C_ADDR_7BIT;

    /* 步骤2：复位 PLL 并关闭所有输出，保证后续重写 PLL/MS 寄存器时不会输出毛刺。 */
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLL_RESET, 0xACu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_OUTPUT_ENABLE, 0xFFu);
    clk_enable_mask = 0xFFu;

    /* 步骤3：清状态寄存器，沿用 PROMAX 原驱动的上电整理动作。 */
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_STATUS, 0x00u);

    /* 步骤4：配置 PLLA/PLLB 为固定 600MHz，保持 PROMAX 原算法的频率基准。 */
    mult = PLL_FREQ / XTAL_FREQ;
    P1 = 128u * mult - 512u;
    P2 = 0u;
    P3 = 1u;

    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLA_BASE + 0u, (P3 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLA_BASE + 1u, P3 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLA_BASE + 2u, (P1 >> 16) & 0x03u);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLA_BASE + 3u, (P1 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLA_BASE + 4u, P1 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLA_BASE + 5u, ((P3 >> 12) & 0xF0u) | ((P2 >> 16) & 0x0Fu));
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLA_BASE + 6u, (P2 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLA_BASE + 7u, P2 & 0xFFu);

    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLB_BASE + 0u, (P3 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLB_BASE + 1u, P3 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLB_BASE + 2u, (P1 >> 16) & 0x03u);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLB_BASE + 3u, (P1 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLB_BASE + 4u, P1 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLB_BASE + 5u, ((P3 >> 12) & 0xF0u) | ((P2 >> 16) & 0x0Fu));
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLB_BASE + 6u, (P2 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLLB_BASE + 7u, P2 & 0xFFu);

    /* 步骤5：初始化每一路输出控制寄存器，保留 PROMAX 默认的 MS 源和 8mA 驱动。 */
    for(uint8_t ch = 0u; ch < 8u; ch++)
    {
        uint8_t ctrl = 0x0Fu;

        if(pll_source_mask[ch] != 0u)
        {
            ctrl |= 0x20u;
        }
        I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_CLK_CTRL_BASE + ch, ctrl);
        clk_freq[ch] = 0ULL;
    }
}

void SI5351_SetClockSource(uint8_t channel, SI5351_Source_t source)
{
    uint8_t reg;
    uint8_t cur;
    uint8_t new_ctrl;

    if(channel > 7u)
    {
        return;
    }

    reg = SI5351_REG_CLK_CTRL_BASE + channel;
    cur = I2C2_Read_REG(SI5351C.Slv_Address, reg);

    /* 步骤1：只改 SRC[1:0] 位，保留 PDN/MS_INT/MS_SRC/INV/IDRV 等既有设置。 */
    new_ctrl = (uint8_t)((cur & (uint8_t)(~0x0Cu)) | ((uint8_t)source & 0x0Cu));
    I2C2_Write_REG(SI5351C.Slv_Address, reg, new_ctrl);
}

void SI5351_SetPLLxSource(char PLLx, uint8_t use_CLKIN)
{
    uint8_t cur;

    if((PLLx != 'A') && (PLLx != 'B'))
    {
        return;
    }

    cur = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_PLL_SOURCE);

    /* 步骤1：PLLA 使用 bit2，PLLB 使用 bit3；0=XTAL，1=CLKIN。 */
    if(PLLx == 'A')
    {
        cur &= (uint8_t)(~(1u << 2));
        if(use_CLKIN != 0u)
        {
            cur |= (uint8_t)(1u << 2);
        }
    }
    else
    {
        cur &= (uint8_t)(~(1u << 3));
        if(use_CLKIN != 0u)
        {
            cur |= (uint8_t)(1u << 3);
        }
    }

    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_PLL_SOURCE, cur);
}

bool SI5351_IsExternalClockPresent(void)
{
    uint8_t status;

    /* 步骤1：读取 REG0 的 LOS 位；PROMAX 原逻辑认为 bit4=1 表示外部时钟丢失。 */
    status = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_STATUS);
    if((status & 0x10u) != 0u)
    {
        return false;
    }
    return true;
}

void SI5351_SetFrequency(uint8_t channel, uint32_t freq_hz)
{
    uint8_t RDiv_bits = 0u;
    uint32_t target_freq = freq_hz;
    uint32_t input_freq = XTAL_FREQ;
    uint32_t pll_freq;
    double div_ratio;
    uint32_t a;
    uint32_t P1;
    uint32_t P2;
    uint32_t P3;
    uint8_t baseAddr;

    if((channel > 7u) || (freq_hz == 0u))
    {
        return;
    }

    /* 步骤1：低频输出时沿用 PROMAX 的 RDiv 自动选择，让 Multisynth 工作在更合适范围。 */
    if(freq_hz < 4000000UL)
    {
        const uint8_t rdiv_options[8] = {1u, 2u, 4u, 8u, 16u, 32u, 64u, 128u};

        for(uint8_t i = 0u; i < 8u; i++)
        {
            uint32_t f_test = freq_hz * (uint32_t)rdiv_options[i];

            if(f_test >= 4400000UL)
            {
                target_freq = f_test;
                RDiv_bits = (uint8_t)(i << 4);
                break;
            }
        }
    }

    /* 步骤2：根据当前通道选择的 PLL 输入源，决定 PLL 计算基准。 */
    if(pll_source_mask[channel] == 0u)
    {
        uint8_t reg15 = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_PLL_SOURCE);

        if((reg15 & (1u << 2)) != 0u)
        {
            input_freq = CLKin_FREQ;
        }
    }
    else
    {
        uint8_t reg15 = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_PLL_SOURCE);

        if((reg15 & (1u << 3)) != 0u)
        {
            input_freq = CLKin_FREQ;
        }
    }

    pll_freq = input_freq * 24u;

    /* 步骤3：按 PROMAX 原公式计算 Multisynth 的 a/P1/P2/P3 参数。 */
    div_ratio = (double)pll_freq / (double)target_freq;
    a = (uint32_t)div_ratio;
    if(a < 4u)
    {
        a = 4u;
    }
    if(a > 180u)
    {
        a = 180u;
    }

    if(fabs(div_ratio - (double)a) < 1e-6)
    {
        P1 = 128u * a - 512u;
        P2 = 0u;
        P3 = 1u;
    }
    else
    {
        double frac;

        P3 = 1048575u;
        frac = div_ratio - (double)a;
        if(frac < 0.0)
        {
            frac = 0.0;
        }
        P2 = (uint32_t)floor(frac * (double)P3);
        P1 = 128u * a + (128u * P2) / P3 - 512u;
    }

    baseAddr = MS_BASE_ADDR[channel];

    /* 步骤4：写入 Multisynth 寄存器块；RDiv_bits 写入 base+2 的高半字节。 */
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 0u, (P3 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 1u, P3 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 2u, ((P1 >> 16) & 0x03u) | RDiv_bits);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 3u, (P1 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 4u, P1 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 5u, ((P3 >> 12) & 0xF0u) | ((P2 >> 16) & 0x0Fu));
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 6u, (P2 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 7u, P2 & 0xFFu);

    /* 步骤5：写输出控制寄存器并打开该通道，最后记录旧 FFT 逻辑需要的频率缓存。 */
    SI5351_SetFrequency_CHOESE_PLL(channel, a, P2, -1);
    clk_freq[channel] = (uint64_t)freq_hz * SI5351_FREQ_MULT;
}

void SI5351_SetFrequency_CHOESE_PLL(uint8_t channel, uint32_t a, uint32_t P2, int force_pll)
{
    uint8_t ctrl = 0x0Fu;
    int pll_sel;

    if(channel > 7u)
    {
        return;
    }

    pll_sel = (force_pll >= 0) ? force_pll : (int)pll_source_mask[channel];
    if(pll_sel != 0)
    {
        ctrl |= 0x20u;
    }

    /* 步骤1：沿用 PROMAX 的 odd-integer 修正，整数奇数分频时置 MS_INT。 */
    if((P2 == 0u) && ((a % 2u) == 1u))
    {
        ctrl |= 0x40u;
    }

    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_CLK_CTRL_BASE + channel, ctrl);

    /* 步骤2：清寄存器 3 对应 bit 打开通道输出。 */
    clk_enable_mask &= (uint8_t)(~(1u << channel));
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_OUTPUT_ENABLE, clk_enable_mask);
}

void SI5351_SetChannelPLL(uint8_t channel, uint8_t use_pllb)
{
    uint8_t ctrl;

    if(channel > 7u)
    {
        return;
    }

    /* 步骤1：记录软件侧 PLL 分配，供下一次 SI5351_SetFrequency() 计算和写控制位使用。 */
    pll_source_mask[channel] = (use_pllb != 0u) ? 1u : 0u;

    /* 步骤2：同步更新硬件控制寄存器 bit5，保留其他输出控制位。 */
    ctrl = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_CLK_CTRL_BASE + channel);
    if(use_pllb != 0u)
    {
        ctrl |= 0x20u;
    }
    else
    {
        ctrl &= (uint8_t)(~0x20u);
    }
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_CLK_CTRL_BASE + channel, ctrl);
}

static bool read_ms_regs_and_reconstruct(uint8_t baseAddr, uint32_t *out_a, uint32_t *out_P2, uint32_t *out_P3)
{
    uint8_t r0;
    uint8_t r1;
    uint8_t r2;
    uint8_t r3;
    uint8_t r4;
    uint8_t r5;
    uint8_t r6;
    uint8_t r7;
    uint32_t P1;

    if((out_a == NULL) || (out_P2 == NULL) || (out_P3 == NULL))
    {
        return false;
    }

    r0 = I2C2_Read_REG(SI5351C.Slv_Address, baseAddr + 0u);
    r1 = I2C2_Read_REG(SI5351C.Slv_Address, baseAddr + 1u);
    r2 = I2C2_Read_REG(SI5351C.Slv_Address, baseAddr + 2u);
    r3 = I2C2_Read_REG(SI5351C.Slv_Address, baseAddr + 3u);
    r4 = I2C2_Read_REG(SI5351C.Slv_Address, baseAddr + 4u);
    r5 = I2C2_Read_REG(SI5351C.Slv_Address, baseAddr + 5u);
    r6 = I2C2_Read_REG(SI5351C.Slv_Address, baseAddr + 6u);
    r7 = I2C2_Read_REG(SI5351C.Slv_Address, baseAddr + 7u);

    /* 步骤1：按 Si5351 寄存器映射重构 P1/P2/P3。 */
    *out_P3 = ((uint32_t)r0 << 8) | (uint32_t)r1;
    P1 = (((uint32_t)(r2 & 0x03u) << 16) | ((uint32_t)r3 << 8) | (uint32_t)r4);
    *out_P2 = (((uint32_t)(r5 & 0x0Fu) << 16) | ((uint32_t)r6 << 8) | (uint32_t)r7);

    /* 步骤2：由 P1 近似反推整数分频 a，供 PROMAX 相位算法继续使用。 */
    *out_a = (P1 + 512u) / 128u;
    return true;
}

void SI5351_SetPhaseOffset(uint8_t channel, double degrees)
{
    uint8_t baseAddr;
    uint32_t ms_a = 0u;
    uint32_t ms_P2 = 0u;
    uint32_t ms_P3 = 1u;
    double ms_frac = 0.0;
    double ms_divider;
    double raw_val;
    uint32_t val;
    uint8_t reg;
    uint8_t write_val;

    if(channel > PHASE_MAX_CHANNEL)
    {
        return;
    }

    /* 步骤1：把角度规范到 [0,360)，避免负角度或大角度导致寄存器值异常。 */
    while(degrees < 0.0)
    {
        degrees += 360.0;
    }
    while(degrees >= 360.0)
    {
        degrees -= 360.0;
    }

    /* 步骤2：读取当前 Multisynth 分频比，PROMAX 相位算法依赖该分频比。 */
    baseAddr = MS_BASE_ADDR[channel];
    if(read_ms_regs_and_reconstruct(baseAddr, &ms_a, &ms_P2, &ms_P3) == false)
    {
        return;
    }

    if(ms_P3 != 0u)
    {
        ms_frac = (double)ms_P2 / (double)ms_P3;
    }
    ms_divider = (double)ms_a + ms_frac;

    /* 步骤3：沿用 PROMAX 的 7/6 微调系数，并把结果钳位到相位寄存器 0..127。 */
    raw_val = (degrees / 360.0) * 4.0 * ms_divider * 7.0 / 6.0;
    val = (uint32_t)floor(raw_val + 0.5);
    if(val > PHASE_MASK)
    {
        val = PHASE_MASK;
    }

    reg = PHASE_BASE_ADDR + channel;
    write_val = (uint8_t)(val & PHASE_MASK);
    I2C2_Write_REG(SI5351C.Slv_Address, reg, write_val);
}

uint8_t SI5351_GetPhaseOffsetRaw(uint8_t channel)
{
    uint8_t reg;
    uint8_t raw;

    if(channel > PHASE_MAX_CHANNEL)
    {
        return 0u;
    }

    reg = PHASE_BASE_ADDR + channel;
    raw = I2C2_Read_REG(SI5351C.Slv_Address, reg);
    return raw & PHASE_MASK;
}

double SI5351_GetPhaseOffsetDegrees(uint8_t channel)
{
    uint8_t raw = SI5351_GetPhaseOffsetRaw(channel);

    return ((double)raw) * 360.0 / 128.0;
}

void SI5351_SetPhaseAndEnable(uint8_t channel, double degrees)
{
    if(channel > PHASE_MAX_CHANNEL)
    {
        return;
    }

    /* 步骤1：先写相位，再沿用 PROMAX 原来的重新初始化和使能流程。 */
    SI5351_SetPhaseOffset(channel, degrees);
    SI5351C_Init();

    clk_enable_mask &= (uint8_t)(~(1u << channel));
    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_OUTPUT_ENABLE, clk_enable_mask);
}

static uint8_t drive_ma_to_bits(uint8_t ma)
{
    switch(ma)
    {
        case 2u:
            return 0x00u;
        case 4u:
            return 0x01u;
        case 6u:
            return 0x02u;
        case 8u:
            return 0x03u;
        default:
            return 0x03u;
    }
}

static uint8_t bits_to_drive_ma(uint8_t bits)
{
    bits &= DRIVE_MASK;

    switch(bits)
    {
        case 0x00u:
            return 2u;
        case 0x01u:
            return 4u;
        case 0x02u:
            return 6u;
        case 0x03u:
        default:
            return 8u;
    }
}

void SI5351_SetDriveStrength(uint8_t channel, SI5351_Drive_t strength)
{
    uint8_t reg;
    uint8_t cur;
    uint8_t new_bits;
    uint8_t new_ctrl;

    if(channel > 7u)
    {
        return;
    }

    reg = SI5351_REG_CLK_CTRL_BASE + channel;
    cur = I2C2_Read_REG(SI5351C.Slv_Address, reg);

    /* 步骤1：只替换低 2 位 IDRV，避免影响输出源、反相、PLL 选择等配置。 */
    new_bits = drive_ma_to_bits((uint8_t)strength);
    new_ctrl = (uint8_t)((cur & (uint8_t)(~DRIVE_MASK)) | (new_bits & DRIVE_MASK));
    I2C2_Write_REG(SI5351C.Slv_Address, reg, new_ctrl);
}

uint8_t SI5351_GetDriveStrength(uint8_t channel)
{
    uint8_t reg;
    uint8_t cur;

    if(channel > 7u)
    {
        return 0u;
    }

    reg = SI5351_REG_CLK_CTRL_BASE + channel;
    cur = I2C2_Read_REG(SI5351C.Slv_Address, reg);
    return bits_to_drive_ma(cur & DRIVE_MASK);
}

void SI5351_ReadStatus(SI5351_Status *status)
{
    if(status == NULL)
    {
        return;
    }

    /* 步骤1：集中读取常用调试寄存器，便于现场确认 PLL/输出/相位状态。 */
    status->status_reg0 = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_STATUS);
    status->int_status_reg1 = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_INT_STATUS);
    status->sys_init_reg2 = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_SYS_INIT);
    status->output_enable_reg3 = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_OUTPUT_ENABLE);
    status->pll_reset_reg177 = I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_PLL_RESET);
    status->clk_enable_mask = status->output_enable_reg3;

    for(uint8_t i = 0u; i < 6u; i++)
    {
        status->phase_reg[i] = I2C2_Read_REG(SI5351C.Slv_Address, PHASE_BASE_ADDR + i) & PHASE_MASK;
    }
}

void SI5351_SetInvert(uint8_t channel, bool invert)
{
    uint8_t reg;
    uint8_t cur;

    if(channel > 7u)
    {
        return;
    }

    reg = SI5351_REG_CLK_CTRL_BASE + channel;
    cur = I2C2_Read_REG(SI5351C.Slv_Address, reg);

    /* 步骤1：只改 INV 位；true=反相输出，false=正常输出。 */
    if(invert)
    {
        cur |= 0x10u;
    }
    else
    {
        cur &= (uint8_t)(~0x10u);
    }

    I2C2_Write_REG(SI5351C.Slv_Address, reg, cur);
}

bool SI5351_GetInvert(uint8_t channel)
{
    uint8_t reg;
    uint8_t cur;

    if(channel > 7u)
    {
        return false;
    }

    reg = SI5351_REG_CLK_CTRL_BASE + channel;
    cur = I2C2_Read_REG(SI5351C.Slv_Address, reg);
    return ((cur & 0x10u) != 0u) ? true : false;
}

void SI5351_PrintStatus(void)
{
#ifdef SI5351_DEBUG_PRINT
    extern void debug_printf(const char *fmt, ...);
    SI5351_Status st;

    SI5351_ReadStatus(&st);
    debug_printf("SI5351 STATUS: reg0=0x%02X reg1=0x%02X reg2=0x%02X reg3=0x%02X reg177=0x%02X\n",
                 st.status_reg0, st.int_status_reg1, st.sys_init_reg2, st.output_enable_reg3, st.pll_reset_reg177);
    debug_printf("Phase regs (REG165..170):");
    for(uint8_t i = 0u; i < 6u; i++)
    {
        debug_printf(" %02X", st.phase_reg[i]);
    }
    debug_printf("\n");
#else
    /* 步骤1：默认关闭调试打印；保留空函数，避免外部误调用时出现链接错误。 */
#endif
}

void SI5351_EnableChannel(uint8_t channel, bool enable)
{
    if(channel > 7u)
    {
        return;
    }

    /* 步骤1：REG3 对应位 0=使能，1=禁用；软件掩码和硬件寄存器同步更新。 */
    if(enable)
    {
        clk_enable_mask &= (uint8_t)(~(1u << channel));
    }
    else
    {
        clk_enable_mask |= (uint8_t)(1u << channel);
    }

    I2C2_Write_REG(SI5351C.Slv_Address, SI5351_REG_OUTPUT_ENABLE, clk_enable_mask);
}

uint8_t SI5351_GetClockControlReg(uint8_t channel)
{
    if(channel > 7u)
    {
        return 0xFFu;
    }

    return I2C2_Read_REG(SI5351C.Slv_Address, SI5351_REG_CLK_CTRL_BASE + channel);
}

bool si5351_init(uint8_t xtal_load_c, uint32_t xo_freq, int32_t corr)
{
    (void)xtal_load_c;
    (void)xo_freq;
    (void)corr;

    /* 步骤1：旧接口只做兼容入口，实际初始化走 PROMAX 的 SI5351C_Init()。 */
    SI5351C_Init();
    return true;
}

void si5351_set_ms_source(enum si5351_clock clk, enum si5351_pll pll)
{
    if((uint8_t)clk > 7u)
    {
        return;
    }

    /* 步骤1：把旧库的 PLLA/PLLB 枚举映射到 PROMAX 的通道 PLL 分配表。 */
    SI5351_SetChannelPLL((uint8_t)clk, (pll == SI5351_PLLB) ? 1u : 0u);
}

uint8_t si5351_set_freq(uint64_t freq, enum si5351_clock clk)
{
    uint32_t freq_hz;

    if((uint8_t)clk > 7u)
    {
        return 1u;
    }

    /* 步骤1：旧库频率单位为 Hz*100，PROMAX 接口单位为 Hz。 */
    freq_hz = (uint32_t)(freq / SI5351_FREQ_MULT);
    if(freq_hz == 0u)
    {
        return 1u;
    }

    SI5351_SetFrequency((uint8_t)clk, freq_hz);
    return 0u;
}

int my_si5351_set_freq(float freq_mhz, enum si5351_clock clk)
{
    uint32_t freq_hz;

    if((uint8_t)clk > 7u)
    {
        return -1;
    }

    if(freq_mhz <= 0.0f)
    {
        return -1;
    }

    /* 步骤1：旧业务传入 MHz，转换为 Hz 后调用 PROMAX 设置函数。 */
    freq_hz = (uint32_t)((double)freq_mhz * 1000000.0 + 0.5);
    SI5351_SetFrequency((uint8_t)clk, freq_hz);

    /* 步骤2：当前 PROMAX 适配层不做失锁重试，返回 0 表示已完成寄存器写入。 */
    return 0;
}


void SI5351_CLKIN10M_Output25M(uint8_t channel)
{
    uint32_t P1;
    uint32_t P2;
    uint32_t P3;
    uint8_t baseAddr;

    if(channel > 7u)
    {
        return;
    }

    /* 步骤1：先初始化 SI5351，关闭输出并整理基础寄存器。 */
    SI5351C_Init();

    /* 步骤2：把 PLLA 的输入源切到 CLKIN，也就是外部输入的 10MHz。 */
    SI5351_SetPLLxSource('A', 1u);

    /* 步骤3：配置 PLLA = 10MHz * 60 = 600MHz。 */
    P1 = 128u * 60u - 512u;
    P2 = 0u;
    P3 = 1u;

    I2C2_Write_REG(SI5351C.Slv_Address, 26u, (P3 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, 27u, P3 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, 28u, (P1 >> 16) & 0x03u);
    I2C2_Write_REG(SI5351C.Slv_Address, 29u, (P1 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, 30u, P1 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, 31u, ((P3 >> 12) & 0xF0u) | ((P2 >> 16) & 0x0Fu));
    I2C2_Write_REG(SI5351C.Slv_Address, 32u, (P2 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, 33u, P2 & 0xFFu);

    /* 步骤4：配置输出通道使用 PLLA。 */
    SI5351_SetChannelPLL(channel, 0u);

    /* 步骤5：配置 MultiSynth = 600MHz / 25MHz = 24。 */
    P1 = 128u * 24u - 512u;
    P2 = 0u;
    P3 = 1u;
    baseAddr = MS_BASE_ADDR[channel];

    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 0u, (P3 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 1u, P3 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 2u, (P1 >> 16) & 0x03u);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 3u, (P1 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 4u, P1 & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 5u, ((P3 >> 12) & 0xF0u) | ((P2 >> 16) & 0x0Fu));
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 6u, (P2 >> 8) & 0xFFu);
    I2C2_Write_REG(SI5351C.Slv_Address, baseAddr + 7u, P2 & 0xFFu);

    /* 步骤6：复位 PLLA 并打开该通道输出。 */
    I2C2_Write_REG(SI5351C.Slv_Address, 177u, 0x20u);
    I2C2_Write_REG(SI5351C.Slv_Address, 16u + channel, 0x0Fu);

    clk_enable_mask &= (uint8_t)(~(1u << channel));
    I2C2_Write_REG(SI5351C.Slv_Address, 3u, clk_enable_mask);

    clk_freq[channel] = 25000000ULL * SI5351_FREQ_MULT;
}
