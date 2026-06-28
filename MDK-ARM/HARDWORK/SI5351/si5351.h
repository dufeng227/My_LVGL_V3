#ifndef SI5351_H_
#define SI5351_H_

#include "main.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 1. 本文件保留 SI5351PROMAX 的公开接口，同时兼容本工程旧 si5351 调用。
 * 2. I2C 地址统一使用 7 位地址，底层 IIC_Write_OneByte() 会自行左移一位。
 * 3. 旧工程 main.c 里仍可继续使用 si5351_init()/my_si5351_set_freq() 过渡。 */
#define SI5351_I2C_ADDR_7BIT          0x61u
#define SI5351_FREQ_MULT              100ULL

#define SI5351_CRYSTAL_LOAD_0PF       (0u << 6)
#define SI5351_CRYSTAL_LOAD_6PF       (1u << 6)
#define SI5351_CRYSTAL_LOAD_8PF       (2u << 6)
#define SI5351_CRYSTAL_LOAD_10PF      (3u << 6)

struct SI5351_struct
{
    uint8_t Slv_Address;              /* 7 位 I2C 地址：当前板卡固定为 0x61。 */
};

extern struct SI5351_struct SI5351C;
extern uint64_t clk_freq[8];          /* 兼容旧 FFT 采样率计算：单位为 Hz * SI5351_FREQ_MULT。 */

typedef enum
{
    SI5351_SRC_XTAL  = 0x00,
    SI5351_SRC_CLKIN = 0x04,
    SI5351_SRC_MS    = 0x0C
} SI5351_Source_t;

typedef enum
{
    SI5351_DRIVE_2MA = 2,
    SI5351_DRIVE_4MA = 4,
    SI5351_DRIVE_6MA = 6,
    SI5351_DRIVE_8MA = 8
} SI5351_Drive_t;

typedef struct
{
    uint8_t status_reg0;
    uint8_t int_status_reg1;
    uint8_t sys_init_reg2;
    uint8_t output_enable_reg3;
    uint8_t pll_reset_reg177;
    uint8_t clk_enable_mask;
    uint8_t phase_reg[6];
} SI5351_Status;

enum si5351_clock
{
    SI5351_CLK0,
    SI5351_CLK1,
    SI5351_CLK2,
    SI5351_CLK3,
    SI5351_CLK4,
    SI5351_CLK5,
    SI5351_CLK6,
    SI5351_CLK7
};

enum si5351_pll
{
    SI5351_PLLA,
    SI5351_PLLB
};

void SI5351C_Init(void);
void SI5351_SetClockSource(uint8_t channel, SI5351_Source_t source);
void SI5351_SetPLLxSource(char PLLx, uint8_t use_CLKIN);
bool SI5351_IsExternalClockPresent(void);
void SI5351_SetFrequency(uint8_t channel, uint32_t freq_hz);
void SI5351_SetFrequency_CHOESE_PLL(uint8_t channel, uint32_t a, uint32_t P2, int force_pll);
void SI5351_SetChannelPLL(uint8_t channel, uint8_t use_pllb);

void SI5351_SetPhaseOffset(uint8_t channel, double degrees);
uint8_t SI5351_GetPhaseOffsetRaw(uint8_t channel);
double SI5351_GetPhaseOffsetDegrees(uint8_t channel);
void SI5351_SetPhaseAndEnable(uint8_t channel, double degrees);

void SI5351_SetDriveStrength(uint8_t channel, SI5351_Drive_t strength);
uint8_t SI5351_GetDriveStrength(uint8_t channel);

void SI5351_ReadStatus(SI5351_Status *status);
void SI5351_PrintStatus(void);

void SI5351_SetInvert(uint8_t channel, bool invert);
bool SI5351_GetInvert(uint8_t channel);

void SI5351_EnableChannel(uint8_t channel, bool enable);
uint8_t SI5351_GetClockControlReg(uint8_t channel);


void SI5351_CLKIN10M_Output25M(uint8_t channel);
/* 旧 si5351 驱动的最小兼容入口：只用于保持当前业务文件暂时不需要大改。 */
bool si5351_init(uint8_t xtal_load_c, uint32_t xo_freq, int32_t corr);
void si5351_set_ms_source(enum si5351_clock clk, enum si5351_pll pll);
uint8_t si5351_set_freq(uint64_t freq, enum si5351_clock clk);
int my_si5351_set_freq(float freq_mhz, enum si5351_clock clk);

#ifdef __cplusplus
}
#endif

#endif /* SI5351_H_ */
