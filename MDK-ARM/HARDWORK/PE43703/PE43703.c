#include "PE43703.h"
#include "delay.h"

#define PE43703_ATTEN_MAX_CODE       127u
#define PE43703_DEFAULT_ADDR         0x00u
#define PE43703_SERIAL_FRAME_BITS    16u
#define PE43703_SERIAL_DELAY_US      1u

static uint8_t PE43703_last_code = 0u;
static uint8_t PE43703_last_code_valid = 0u;

static void PE43703_SerialDelay(void)
{
	/* 步骤1：给 PE43703 的 DATA/CLK/LE 留出稳定时间。
	 * 1. 当前工程使用 H750，GPIO 翻转速度很快，直接连续翻转可能让衰减器采到边沿毛刺。
	 * 2. 这里先使用 1us 保守延时，目标是优先保证衰减值锁存稳定。
	 * 3. 后续如果逻辑分析仪确认时序裕量足够，可以把 PE43703_SERIAL_DELAY_US 调小。 */
	delay_us(PE43703_SERIAL_DELAY_US);
}

void PE43703_GPIO_Init(void)
{
	/* 函数作用：
	 * 1. 初始化 PE43703 三线串行接口的空闲电平。
	 * 2. 本函数不重新配置 GPIO 模式，GPIO 模式仍由 CubeMX 生成代码负责。
	 * 3. 清除衰减值缓存，确保初始化后第一次写入一定会真正下发到硬件。 */
	PE43703_LE_0();
	PE_CLK_0();
	PE_DAT_0();
	PE43703_last_code_valid = 0u;
}

void PE43703Set(u8 addr, unsigned char db)
{
	uint8_t i;
	uint16_t frame;

	/* 步骤1：组 16 bit 串行帧。
	 * 1. PE43703 串行地址模式按 LSB first 移位。
	 * 2. 低 7 bit 是衰减控制码，addr 放到高 8 bit，避免旧代码用 8 bit 变量导致地址位丢失。
	 * 3. 当前硬件默认地址为 0x00，所以地址位保持为 0。 */
	frame = ((uint16_t)addr << 8) | ((uint16_t)db & PE43703_ATTEN_MAX_CODE);

	/* 步骤2：移位前固定 LE=0、CLK=0。
	 * 1. LE 低电平期间只负责移位，不锁存输出。
	 * 2. 这样可以避免旧代码在移位过程中 LE 为高，导致衰减器误锁存中间码。 */
	PE43703_LE_0();
	PE_CLK_0();
	PE43703_SerialDelay();

	for(i = 0u; i < PE43703_SERIAL_FRAME_BITS; i++)
	{
		/* 步骤3：先稳定 DATA，再给 CLK 上升沿。
		 * 1. frame 的最低位先发，符合 LSB first。
		 * 2. DATA 在 CLK 上升沿前已经稳定，降低高速 GPIO 下的采样错误风险。 */
		if((frame & 0x0001u) != 0u)
		{
			PE_DAT_1();
		}
		else
		{
			PE_DAT_0();
		}
		PE43703_SerialDelay();

		PE_CLK_1();
		PE43703_SerialDelay();

		PE_CLK_0();
		PE43703_SerialDelay();

		frame >>= 1;
	}

	/* 步骤4：完整 16 bit 发完以后再锁存。
	 * 1. LE 高脉冲只出现在完整帧结束后，PE43703 才把新衰减码更新到输出。
	 * 2. 锁存后重新拉低 LE，防止后续 DATA/CLK 抖动被误认为新的锁存动作。 */
	PE_DAT_0();
	PE43703_SerialDelay();
	PE43703_LE_1();
	PE43703_SerialDelay();
	PE43703_LE_0();
}

void PE43703A_SET(u8 temp)
{
	/* 函数作用：
	 * 1. 兼容旧接口，输入 temp 为 0~127 的衰减控制码。
	 * 2. 当前硬件三片地址都按 0x00 处理，所以固定使用 PE43703_DEFAULT_ADDR。
	 * 3. 实际串行时序统一交给 PE43703Set()，避免多个入口出现不一致锁存时序。 */
	if(temp > PE43703_ATTEN_MAX_CODE)
	{
		temp = PE43703_ATTEN_MAX_CODE;
	}
	PE43703Set(PE43703_DEFAULT_ADDR, temp);
}


//void PE43703_WriteDouble(double d_db)
//{
//	unsigned char db;
//	
//	if(d_db < 0)	d_db = 0;
//	if(d_db > 31.75)	d_db = 31.75;
//	
//	db = (unsigned char)(d_db/0.25);
//	PE43703A_SET(db);
//	
//}

void PE43703_WriteDouble(uint8_t d_db)
{
	/* 函数作用：
	 * 1. 写入 PE43703 衰减控制码，范围为 0~127。
	 * 2. 同一个衰减码重复写入时直接返回，避免扫频热路径反复锁存 PE43703 造成 RF 毛刺。
	 * 3. 初始化函数会清空缓存，因此上电或重新初始化后的第一次写入不会被跳过。 */
	if(d_db > PE43703_ATTEN_MAX_CODE)
	{
		d_db = PE43703_ATTEN_MAX_CODE;
	}

	if((PE43703_last_code_valid != 0u) && (PE43703_last_code == d_db))
	{
		return;
	}

	PE43703A_SET(d_db);
	PE43703_last_code = d_db;
	PE43703_last_code_valid = 1u;
}

/**********************************************************
* 函数功能：设置衰减值
* 入口参数：db(衰减值)：  范围（0~31.75）
* 返回数值：无
* 其他：
**********************************************************/
void PE43703_Set_db(float db)
{
	uint8_t temp = 0u;

	/* 步骤1：限制 dB 输入范围。
	 * 1. PE43703 的常用衰减范围按 0~31.75dB 处理。
	 * 2. 低于 0dB 按 0dB 输出，高于 31.75dB 按最大衰减输出。
	 * 3. 这样可以避免浮点输入异常时产生越界控制码。 */
	if(db < 0.0f)
	{
		db = 0.0f;
	}
	if(db > 31.75f)
	{
		db = 31.75f;
	}

	/* 步骤2：把 dB 值换算为 0~127 控制码。
	 * 1. 0.25dB 对应 1 个控制码。
	 * 2. 加 0.5f 是为了四舍五入，减少手动输入小数时的档位偏差。
	 * 3. 最终仍走 PE43703_WriteDouble()，继续复用重复写入保护。 */
	temp = (uint8_t)((db * 4.0f) + 0.5f);
	PE43703_WriteDouble(temp);
}
