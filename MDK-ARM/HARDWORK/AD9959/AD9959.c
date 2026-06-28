
/************************************************************
                    AD9959 驱动程序
//AD9959.c
//康威电子工作室
//说明：本程序基于硬件的外接晶振为25MHZ
**************************************************************/

#include "AD9959.h"
#include "main.h"
#include "tim.h"
#include "DELAY/delay.h"
uint8_t FR1_DATA[3] = {0xD0,0x00,0x00};//VCO gain control[23]=1系统时钟高于255Mhz; PLL[22:18]=10100,20倍频,20*25M=500MHZ; Charge pump control = 75uA 


uint8_t FR2_DATA[2] = {0x00,0x00};	// 双方向扫描，即从起始值扫到结束值后，又从结束值扫到起始值
//uint8_t FR2_DATA[2] = {0x80,0x00};// 单方向扫描，即从起始值扫到结束值后，又从起始值扫到结束值，以此类推


double ACC_FRE_FACTOR = 8.589934592;	//频率因子8.589934592=(2^32)/500000000 其中500M=25M*20(倍频数可编程)

uint8_t CFR_DATA[3] = {0x00,0x03,0x02};//default Value = 0x000302	   //通道功能寄存器

/* 题目补充 1 二进制键控调制公共参数。
 * 1. 本组封装固定服务 110MHz~130MHz 射频信号源，默认使用 CH0 与 P0 做 2 电平键控。
 * 2. TIM2 已由 CubeMX/用户配置成 10kHz，因此每次 TIM2 中断代表 1 个 10kbps 码元。
 * 3. 这里不新增大数组，只保存 8bit 当前码型，便于由调制页面按钮直接改变数字调制序列。 */
#define AD9959_MOD_CHANNEL              CH0
#define AD9959_MOD_FREQ_MIN_HZ          110000000u
#define AD9959_MOD_FREQ_MAX_HZ          130000000u
#define AD9959_MOD_FSK_DELTA_HZ         20000u
#define AD9959_MOD_AMP_FULL             1023u
#define AD9959_MOD_PHASE_0              0u
#define AD9959_MOD_PHASE_180            8192u
#define AD9959_MOD_PHASE_FULL_SCALE     16384u
#define AD9959_MOD_PROFILE_COUNT        16u
#define AD9959_MOD_TEST_BIT_COUNT       8u
#define AD9959_MOD_DEFAULT_SYMBOL_RATE_HZ 10000u
#define AD9959_MOD_MODE_NONE            0u
#define AD9959_MOD_MODE_DIGITAL         1u
#define AD9959_MOD_MODE_AM_DIRECT       2u
#define AD9959_MOD_MODE_FM_DIRECT       3u
#define AD9959_DIRECT_TABLE_COUNT       40u
#define AD9959_DIRECT_TIM2_RATE_MULTIPLE 40u
#define AD9959_DIRECT_TIM2_PERIOD_COUNT 24u
#define AD9959_AM_AMP_CENTER            682u
#define AD9959_FM_DEVIATION_HZ          75000L
#define AD9959_SYSCLK_HZ                500000000ULL

/* 数字调制码型缓冲。
 * 1. 默认仍保留 10101010，保证不操作界面按钮时也有一个可观察的交替码型。
 * 2. ASK/FSK/PSK 页面点击“确认”前会通过 AD9959_SetModBits() 覆盖这里的 8bit。
 * 3. TIM2 中断只读取本数组，不在中断里解析 LVGL 文本，避免界面逻辑和高速调制逻辑混在一起。 */
static uint8_t g_ad9959_mod_bits[AD9959_MOD_TEST_BIT_COUNT] = {1u, 0u, 1u, 0u, 1u, 0u, 1u, 0u};

/* 40点直接AM幅度表。
 * 1. 本表固定服务“100kHz载波、10kHz调制”的示波器验证场景，TIM2每400kHz更新一个点。
 * 2. 表值按50%调幅深度计算，中心约682，最低341，最高1023，避免超过AD9959的10bit幅度上限。
 * 3. 40个点组成1个10kHz包络周期，阶梯感比原先10点表更轻，但仍不是连续模拟乘法调制。 */
static const uint16_t AD9959_AM_DIRECT_AMP_TABLE[AD9959_DIRECT_TABLE_COUNT] =
{
	1023u, 1019u, 1006u, 986u, 958u, 923u, 882u, 837u,
	787u, 735u, 682u, 629u, 577u, 527u, 482u, 441u,
	406u, 378u, 358u, 345u, 341u, 345u, 358u, 378u,
	406u, 441u, 482u, 527u, 577u, 629u, 682u, 735u,
	787u, 837u, 882u, 923u, 958u, 986u, 1006u, 1019u
};

/* 40点直接FM频偏表。
 * 1. 本表固定服务题目补充1的10kHz调制频率，TIM2每400kHz更新一个频率点。
 * 2. 表值是75kHz频偏的余弦采样；carrier=100kHz时，瞬时频率约25kHz~175kHz。
 * 3. 40个点组成1个10kHz频偏周期，保持题目75kHz频偏要求，只改善频率阶梯细腻度。 */
static const int32_t AD9959_FM_DIRECT_OFFSET_TABLE[AD9959_DIRECT_TABLE_COUNT] =
{
	AD9959_FM_DEVIATION_HZ, 74077L, 71329L, 66825L, 60676L, 53033L, 44084L, 34049L,
	23176L, 11733L, 0L, -11733L, -23176L, -34049L, -44084L, -53033L,
	-60676L, -66825L, -71329L, -74077L, -AD9959_FM_DEVIATION_HZ, -74077L, -71329L, -66825L,
	-60676L, -53033L, -44084L, -34049L, -23176L, -11733L, 0L, 11733L,
	23176L, 34049L, 44084L, 53033L, 60676L, 66825L, 71329L, 74077L
};

/* TIM2 中断与普通业务函数共享的轻量状态。
 * 1. running 由 Start/Stop 函数置位或清零，TIM2 tick 只读取它决定是否推进调制状态。
 * 2. mode 区分2ASK/2FSK/2PSK数字调制、直接AM和直接FM，避免不同调制路径互相误用。
 * 3. bit_index 在数字调制下表示当前码型 bit 下标，在直接AM/FM下表示下一次要预写的40点表下标。
 * 4. 使用 volatile 是为了告诉编译器这些变量会在中断和主流程之间共享，不做错误优化。 */
static volatile uint8_t g_ad9959_mod_running = 0u;
static volatile uint8_t g_ad9959_mod_mode = AD9959_MOD_MODE_NONE;
static volatile uint8_t g_ad9959_mod_bit_index = 0u;

/************************************************************
** 函数名称 ：void AD9959_SetModBits(const uint8_t bits[8])
** 函数作用 ：设置 ASK/FSK/PSK 数字调制循环输出的 8bit 码型。
** 输入输出 ：bits[0] 是第一个输出 bit，非 0 统一当作 1；无返回值。
** 状态语义 ：复制完成后把 bit_index 清 0，下一次启动或下一轮输出从第 0 bit 开始。
**************************************************************/
void AD9959_SetModBits(const uint8_t bits[8])
{
	uint8_t i;
	uint32_t primask;

	/* 步骤1：保护空指针，避免界面对象异常时写入随机码型。 */
	if(bits == NULL)
	{
		return;
	}

	/* 步骤2：复制 8bit 时短暂关中断，避免 TIM2 正在读数组时读到半新半旧的数据。 */
	primask = __get_PRIMASK();
	__disable_irq();
	for(i=0u; i<AD9959_MOD_TEST_BIT_COUNT; i++)
	{
		g_ad9959_mod_bits[i] = (bits[i] == 0u) ? 0u : 1u;
	}

	/* 步骤3：新码型从第 0bit 开始输出，方便示波器观察“确认后”的第一位。 */
	g_ad9959_mod_bit_index = 0u;
	__set_PRIMASK(primask);
}

/* 直接AM/FM寄存器字节缓存。
 * 1. ACR表保存40个幅度点对应的3字节ACR写入数据，FM表保存40个频点对应的4字节CFTW0写入数据。
 * 2. 这些缓存很小，不属于大数组，也不改变内存布局；目的是让400kHz中断里不做浮点、不算频率字。
 * 3. carrier保存当前直接AM/FM的中心载波，Stop时用它恢复未调制输出。 */
static uint8_t g_ad9959_am_direct_acr_table[AD9959_DIRECT_TABLE_COUNT][3];
static uint8_t g_ad9959_fm_direct_cftw_table[AD9959_DIRECT_TABLE_COUNT][4];
static uint32_t g_ad9959_direct_carrier_hz = 100000u;

/* TIM2 默认节拍保存区。
 * 1. 首次启动调制前记录CubeMX/用户配置好的TIM2参数，当前工程该参数对应10kHz。
 * 2. 直接AM/FM运行时会临时把TIM2切到400kHz；停止AM/FM或启动数字调制时，用这里保存的值恢复10kHz。
 * 3. 这里只保存PSC和ARR，不修改.ioc，也不改变其他定时器配置。 */
static uint32_t g_ad9959_tim2_default_prescaler = 0u;
static uint32_t g_ad9959_tim2_default_period = 0u;
static uint8_t g_ad9959_tim2_default_saved = 0u;
																
/************************************************************
** 函数名称 ：void AD9959_Init(void)  
** 函数功能 ：初始化控制AD9959需要用到的IO口,及寄存器
** 入口参数 ：无
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void AD9959_Init(void)  
{ 	
	Intserve();  //IO口电平状态初始化
  IntReset();  //AD9959复位  
	
	//初始化功能寄存器
  AD9959_WriteData(FR1_ADD,3,FR1_DATA);//写功能寄存器1
  AD9959_WriteData(FR2_ADD,2,FR2_DATA);//
} 

//延时
void delay1 (uint32_t length)
{
	length = length*500;
   while(length--);
}
/************************************************************
** 函数名称 ：void Intserve(void)		   
** 函数功能 ：IO口电平状态初始化
**************************************************************/
void Intserve(void)		   
{   
		AD9959_PDC_L;
    AD9959_CS_H;
    AD9959_SCLK_L;
    AD9959_UP_L;
    AD9959_P0_L;
    AD9959_P1_L;
    AD9959_P2_L;
    AD9959_P3_L;
    AD9959_SD0_L;
    AD9959_SD1_L;
    AD9959_SD2_L;
    AD9959_SD3_L;
}

/************************************************************
** 函数名称 ：void IntReset(void)		   
** 函数功能 ：AD9959复位
**************************************************************/
void IntReset(void)	  
{
  AD9959_REST_L;
	delay_us(2);
	AD9959_REST_H;
	delay_us(2);
  AD9959_REST_L;
}

/************************************************************
** 函数名称 void IO_Update(void)  
** 函数功能 ： AD9959更新数据
**************************************************************/
void IO_Update(void)  
{
	AD9959_UP_L;
	delay_us(4);
	AD9959_UP_H;
	delay_us(8);
	AD9959_UP_L;
}

/************************************************************
** 函数名称 ：static void AD9959_IO_Update_Fast(void)
** 函数作用 ：为400kHz直接AM/FM中断更新提供快速IO_UPDATE脉冲。
** 输入输出 ：无参数、无返回值；只翻转AD9959_UP，不调用delay_us。
** 状态语义 ：在直接AM/FM中断入口锁存上一拍预写的ACR/CFTW0，避免模拟SPI写入耗时影响真正生效时刻。
**************************************************************/
static void AD9959_IO_Update_Fast(void)
{
	/* 步骤1：先拉低UP，确保本次更新脉冲从确定的低电平开始。 */
	AD9959_UP_L;

	/* 步骤2：拉高UP并插入少量CPU空操作，给AD9959留下可识别的更新脉冲宽度。 */
	AD9959_UP_H;
	__NOP();
	__NOP();
	__NOP();
	__NOP();

	/* 步骤3：拉低UP结束本次锁存；本tick后半段会预写下一点，等待下一次中断入口锁存。 */
	AD9959_UP_L;
}

/************************************************************
** 函数名称 ：static void AD9959_BuildACRBytes(uint16_t ampli,uint8_t *acr_bytes)
** 函数作用 ：把10bit幅度值预转换成AD9959 ACR寄存器写入字节。
** 输入输出 ：ampli为0~1023幅度控制字，acr_bytes输出3字节ACR数据。
** 状态语义 ：StartAM()阶段调用，TIM2中断只发送预生成字节，避免中断里重复做边界和格式处理。
**************************************************************/
static void AD9959_BuildACRBytes(uint16_t ampli,uint8_t *acr_bytes)
{
	uint16_t a_temp;

	/* 步骤1：幅度超过AD9959 10bit上限时钳位到1023，防止写入非法幅度字。 */
	if(ampli > AD9959_MOD_AMP_FULL)
	{
		ampli = AD9959_MOD_AMP_FULL;
	}

	/* 步骤2：设置ACR幅度使能位0x1000，并按现有Write_ACR()格式拆成3字节。 */
	a_temp = (uint16_t)(ampli | 0x1000u);
	acr_bytes[0] = 0x00u;
	acr_bytes[1] = (uint8_t)(a_temp >> 8);
	acr_bytes[2] = (uint8_t)a_temp;
}

/************************************************************
** 函数名称 ：static void AD9959_BuildCFTWBytes(uint32_t freq_hz,uint8_t *cftw_bytes)
** 函数作用 ：把频率Hz预转换成AD9959 CFTW0寄存器写入字节。
** 输入输出 ：freq_hz为目标输出频率，cftw_bytes输出4字节频率控制字。
** 状态语义 ：StartFM()阶段调用，TIM2中断只发送预生成字节，避免中断里做64位除法或浮点换算。
**************************************************************/
static void AD9959_BuildCFTWBytes(uint32_t freq_hz,uint8_t *cftw_bytes)
{
	uint32_t ftw;

	/* 步骤1：使用整数公式FTW=fout*2^32/SYSCLK，避免旧double因子在中断路径中出现。 */
	ftw = (uint32_t)(((uint64_t)freq_hz << 32) / AD9959_SYSCLK_HZ);

	/* 步骤2：AD9959寄存器高字节在前，按Write_CFTW0()一致的顺序保存4字节。 */
	cftw_bytes[0] = (uint8_t)(ftw >> 24);
	cftw_bytes[1] = (uint8_t)(ftw >> 16);
	cftw_bytes[2] = (uint8_t)(ftw >> 8);
	cftw_bytes[3] = (uint8_t)ftw;
}

/************************************************************
** 函数名称 ：static void AD9959_DirectPreloadACRIndex(uint8_t index)
** 函数作用 ：按表下标把一个AM幅度点预写入CH0 ACR，但不立即IO_UPDATE。
** 输入输出 ：index为0~9表下标；无返回值，越界时自动回到0号点。
** 状态语义 ：TIM2 400kHz中断后半段调用；真正生效动作留给下一次中断入口的快速IO_UPDATE。
**************************************************************/
static void AD9959_DirectPreloadACRIndex(uint8_t index)
{
	/* 步骤1：异常下标回到0号点，防止中断状态被意外写坏后数组越界。 */
	if(index >= AD9959_DIRECT_TABLE_COUNT)
	{
		index = 0u;
	}

	/* 步骤2：只写入预生成ACR字节，不拉UP；下一次TIM2中断入口会把它锁存到输出端。 */
	AD9959_WriteData(ACR_ADD,3,g_ad9959_am_direct_acr_table[index]);
}

/************************************************************
** 函数名称 ：static void AD9959_DirectPreloadCFTWIndex(uint8_t index)
** 函数作用 ：按表下标把一个FM瞬时频率点预写入CH0 CFTW0，但不立即IO_UPDATE。
** 输入输出 ：index为0~9表下标；无返回值，越界时自动回到0号点。
** 状态语义 ：TIM2 400kHz中断后半段调用；真正生效动作留给下一次中断入口的快速IO_UPDATE。
**************************************************************/
static void AD9959_DirectPreloadCFTWIndex(uint8_t index)
{
	/* 步骤1：异常下标回到0号点，防止中断状态被意外写坏后数组越界。 */
	if(index >= AD9959_DIRECT_TABLE_COUNT)
	{
		index = 0u;
	}

	/* 步骤2：只写入预生成CFTW0字节，不拉UP；下一次TIM2中断入口会把它锁存到输出端。 */
	AD9959_WriteData(CFTW0_ADD,4,g_ad9959_fm_direct_cftw_table[index]);
}

/************************************************************
** 函数名称 ：void AD9959_WriteData(u8 RegisterAddress, u8 NumberofRegisters, u8 *RegisterData)
** 函数功能 ：使用模拟SPI向AD9959写数据
** 入口参数 ：RegisterAddress: 寄存器地址
						NumberofRegisters: 要写入的字节数
						*RegisterData: 数据起始地址
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void AD9959_WriteData(uint8_t RegisterAddress, uint8_t NumberofRegisters, uint8_t *RegisterData)
{
	uint8_t	ControlValue = 0;
	uint8_t	ValueToWrite = 0;
	uint8_t	RegisterIndex = 0;
	uint8_t	i = 0;

	ControlValue = RegisterAddress;
//写入地址
	AD9959_SCLK_L;
	AD9959_CS_L;	 
	for(i=0; i<8; i++)
	{
		AD9959_SCLK_L;
		if(0x80 == (ControlValue & 0x80))
		AD9959_SD0_H;	  
		else
		AD9959_SD0_L;	  
		AD9959_SCLK_H;
		ControlValue <<= 1;
	}
	AD9959_SCLK_L;
//写入数据
	for (RegisterIndex=0; RegisterIndex<NumberofRegisters; RegisterIndex++)
	{
		ValueToWrite = RegisterData[RegisterIndex];
		for (i=0; i<8; i++)
		{
			AD9959_SCLK_L;
			if(0x80 == (ValueToWrite & 0x80))
			AD9959_SD0_H;	  
			else
			AD9959_SD0_L;	  
			AD9959_SCLK_H;
			ValueToWrite <<= 1;
		}
		AD9959_SCLK_L;		
	}	
  AD9959_CS_H;
} 

/************************************************************
** 函数名称 ：void Write_CFTW0(uint32_t fre)
** 函数功能 ：写CFTW0通道频率转换字寄存器
** 入口参数 ： Freq:	写入频率，范围0~200 000 000 Hz
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_CFTW0(uint32_t fre)
{
		uint8_t CFTW0_DATA[4] ={0x00,0x00,0x00,0x00};	//中间变量
	  uint32_t Temp;            
	  Temp=(uint32_t)fre*ACC_FRE_FACTOR;	 
	  CFTW0_DATA[3]=(uint8_t)Temp;
	  CFTW0_DATA[2]=(uint8_t)(Temp>>8);
	  CFTW0_DATA[1]=(uint8_t)(Temp>>16);
	  CFTW0_DATA[0]=(uint8_t)(Temp>>24);		
		AD9959_WriteData(CFTW0_ADD,4,CFTW0_DATA);//CTW0 address 0x04
}

/************************************************************
** 函数名称 ：void Write_ACR(uint16_t Ampli)
** 函数功能 ：写ACR通道幅度转换字寄存器
** 入口参数 ：Ampli:    输出幅度,范围0~1023，控制值0~1023对应输出幅度0~500mVpp左右
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_ACR(uint16_t Ampli)
{ 
	uint32_t A_temp=0;
	uint8_t ACR_DATA[3] = {0x00,0x00,0x00};//default Value = 0x--0000 Rest = 18.91/Iout 
  A_temp=Ampli|0x1000;
	
	ACR_DATA[1] = (uint8_t)(A_temp>>8); //高位数据
	ACR_DATA[2] = (uint8_t)A_temp;  //低位数据
  AD9959_WriteData(ACR_ADD,3,ACR_DATA); //ACR address 0x06.CHn设定幅度
}

/************************************************************
** 函数名称 ：void Write_CPOW0(uint16_t Phase)
** 函数功能 ：写CPOW0通道相位转换字寄存器
** 入口参数 ：Phase:		输出相位,范围：0~16383(对应角度：0°~360°)
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_CPOW0(uint16_t Phase)
{
	uint8_t CPOW0_data[2] = {0x00,0x00};
	CPOW0_data[1]=(uint8_t)Phase;
	CPOW0_data[0]=(uint8_t)(Phase>>8);

	AD9959_WriteData(CPOW0_ADD,2,CPOW0_data);//CPOW0 address 0x05.CHn设定相位
}

/************************************************************
** 函数名称 ：void Write_LSRR(uint8_t rsrr,uint8_t fsrr)
** 函数功能 ：写LSRR线性扫描斜率寄存器
** 入口参数 ：	rsrr:	上升斜率,范围：0~255
							fsrr:	下降斜率,范围：0~255
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_LSRR(uint8_t rsrr,uint8_t fsrr)
{
	uint8_t LSRR_data[2]={0x00,0x00};

	LSRR_data[1]=rsrr;	
	LSRR_data[0]=fsrr;//高8位下降斜率

	AD9959_WriteData(LSRR_ADD,2,LSRR_data);
}

/************************************************************
** 函数名称 ：void Write_RDW(uint32_t r_delta)
** 函数功能 ：写RDW上升增量寄存器
** 入口参数 ：r_delta:上升增量,0-4294967295
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_RDW(uint32_t r_delta)
{
		uint8_t RDW_data[4] ={0x00,0x00,0x00,0x00};	//中间变量          
 
	  RDW_data[3]=(uint8_t)r_delta;
	  RDW_data[2]=(uint8_t)(r_delta>>8);
	  RDW_data[1]=(uint8_t)(r_delta>>16);
	  RDW_data[0]=(uint8_t)(r_delta>>24);		
		AD9959_WriteData(RDW_ADD,4,RDW_data);
}

/************************************************************
** 函数名称 ：void Write_FDW(uint32_t f_delta)
** 函数功能 ：写FDW下降增量寄存器
** 入口参数 ：f_delta:下降增量,0-4294967295
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_FDW(uint32_t f_delta)
{
		uint8_t FDW_data[4] ={0x00,0x00,0x00,0x00};	//中间变量          
 
	  FDW_data[3]=(uint8_t)f_delta;
	  FDW_data[2]=(uint8_t)(f_delta>>8);
	  FDW_data[1]=(uint8_t)(f_delta>>16);
	  FDW_data[0]=(uint8_t)(f_delta>>24);		
		AD9959_WriteData(FDW_ADD,4,FDW_data);
}

/************************************************************
** 函数名称 ：void Write_Profile_Fre(uint8_t profile,uint32_t data)
** 函数功能 ：写Profile寄存器
** 入口参数 ：profile:	profile号(0~14)
							data:	写入频率，范围0~200 000 000 Hz
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_Profile_Fre(uint8_t profile,uint32_t data)
{
		uint8_t profileAddr;
		uint8_t Profile_data[4] ={0x00,0x00,0x00,0x00};	//中间变量
	  uint32_t Temp;            
	  Temp=(uint32_t)data*ACC_FRE_FACTOR;	   //将输入频率因子分为四个字节  4.294967296=(2^32)/500000000
	  Profile_data[3]=(uint8_t)Temp;
	  Profile_data[2]=(uint8_t)(Temp>>8);
	  Profile_data[1]=(uint8_t)(Temp>>16);
	  Profile_data[0]=(uint8_t)(Temp>>24);
		profileAddr = PROFILE_ADDR_BASE + profile;
		
		AD9959_WriteData(profileAddr,4,Profile_data);
}
/************************************************************
** 函数名称 ：void Write_Profile_Ampli(uint8_t profile,uint16_t data)
** 函数功能 ：写Profile寄存器
** 入口参数 ：profile:	profile号(0~14)
							data:	 写入幅度,范围0~1023，
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_Profile_Ampli(uint8_t profile,uint16_t data)
{
		uint8_t profileAddr;
		uint8_t Profile_data[4] ={0x00,0x00,0x00,0x00};	//中间变量

		//为幅度调制时幅度数据为[31:22]位
	  Profile_data[1]=(uint8_t)(data<<6);//[23:22]
	  Profile_data[0]=(uint8_t)(data>>2);//[31:24]
		
		profileAddr = PROFILE_ADDR_BASE + profile;
		
		AD9959_WriteData(profileAddr,4,Profile_data);//写入32位数据
}
/************************************************************
** 函数名称 ：void Write_Profile_Phase(uint8_t profile,uint16_t data)
** 函数功能 ：写Profile寄存器
** 入口参数 ：profile:	profile号(0~14)
							data:	 写入相位,范围：0~16383
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void Write_Profile_Phase(uint8_t profile,uint16_t data)
{
		uint8_t profileAddr;
		uint8_t Profile_data[4] ={0x00,0x00,0x00,0x00};	//中间变量

		//为相位调制时相位数据为[31:18]位
	  Profile_data[1]=(uint8_t)(data<<2);//[23:18]
	  Profile_data[0]=(uint8_t)(data>>6);//[31:24]
		
		profileAddr = PROFILE_ADDR_BASE + profile;
		
		AD9959_WriteData(profileAddr,4,Profile_data);//写入32位数据
}



/************************************************************
** 函数名称 ：void AD9959_Set_Fre(uint8_t Channel,uint32_t Freq)
** 函数功能 ：设置通道的输出频率
** 入口参数 ：Channel:  输出通道  CH0-CH3
						 Freq:     输出频率，范围0~200 000 000 Hz
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void AD9959_Set_Fre(uint8_t Channel,uint32_t Freq)
{	 
		uint8_t CHANNEL[1] = {0x00};
		
		CHANNEL[0]=Channel;
		AD9959_WriteData(CSR_ADD,1,CHANNEL);//控制寄存器写入CHn通道，选择CHn
    Write_CFTW0(Freq);//输出CHn设定频率																																			 
} 

/************************************************************
** 函数名称 ：void AD9959_Set_Amp(uint8_t Channel, uint16_t Ampli)
** 函数功能 ：设置通道的输出幅度
** 入口参数 ：Channel:  输出通道 CH0-CH3
							Ampli:    输出幅度,范围0~1023，控制值0~1023对应输出幅度0~500mVpp左右
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void AD9959_Set_Amp(uint8_t Channel, uint16_t Ampli)
{ 
	uint8_t CHANNEL[1] = {0x00};

	CHANNEL[0]=Channel;
	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn
	Write_ACR(Ampli);							//	CHn设定幅度
}

/************************************************************
** 函数名称 ：void AD9959_Set_Phase(uint8_t Channel,uint16_t Phase)
** 函数功能 ：设置通道的输出相位
** 入口参数 ：Channel:  输出通道 CH0-CH3
							Phase:		输出相位,范围：0~16383(对应角度：0°~360°)
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void AD9959_Set_Phase(uint8_t Channel,uint16_t Phase)
{
	uint8_t CHANNEL[1] = {0x00};
	CHANNEL[0]=Channel;

	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn
	Write_CPOW0(Phase);//CHn设定相位
}

/************************************************************
** 函数名称 ：void AD9959_Modulation_Init(uint8_t Channel,uint8_t Modulation,uint8_t Sweep_en,uint8_t Nlevel)
** 函数功能 ：设置各个通道的调制模式。
** 入口参数 ： Channel:  	输出通道 CH0-CH3
							Modulation:	调制模式DISABLE_Mod，ASK，FSK，PSK
							Sweep_en:		线性扫描模式 SWEEP_ENABLE启用、SWEEP_DISABLE不启用；启用时Nlevel只能是LEVEL_MOD_2
							Nlevel：		调制电平选择 LEVEL_MOD_2、4、8、16
** 出口参数 ：无
** 函数说明 ：如将调制电平设置为2电平调制时，对应的P0-P3引脚上的高低电平分别控制CH0-CH3通道(如果对应通道开启的话)
							如将调制电平设置为4电平调制时，对应的P0，P1和P2,P3引脚上的高低电平分别控制CH0-CH1通道(如果对应通道开启的话)
							由于AD9959只有P0-P3,4个用于调制控制的引脚，因此输出在4电平调制时，只能有2个通道同时设置为调制输出；
							8电平和16电平调制时，只能有1个通道同时设置为调制输出。请适当设置几电平调制以满足应用需求。

**注意！！！：设置成4电平调制时，输出通道只能选择CH0-1
							设置成8,16电平调制时，输出通道只能选择CH0
							本函数未做任意通道兼容，具体方法请参考AD9959芯片手册22-23页，操作FR1[14:12]为对应值。
**************************************************************/
void AD9959_Modulation_Init(uint8_t Channel,uint8_t Modulation,uint8_t Sweep_en,uint8_t Nlevel)
{
	uint8_t i=0;
	uint8_t CHANNEL[1]={0x00};
	uint8_t FR1_data[3];
	uint8_t FR2_data[2];
	uint8_t CFR_data[3];
	for(i=0;i<3;i++)//设置默认值
	{
		FR1_data[i]=FR1_DATA[i];
		CFR_data[i]=CFR_DATA[i];
	}
	FR2_data[0]=FR2_DATA[0];
	FR2_data[1]=FR2_DATA[1];
		
	CHANNEL[0]=Channel;
	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn；以下设置均针对CHn
	
	FR1_data[1]=Nlevel;
	CFR_data[0]=Modulation;
	CFR_data[1]|=Sweep_en;
	CFR_data[2]=0x00;

	if(Channel!=0)//有通道被使能
	{
		AD9959_WriteData(FR1_ADD,3,FR1_data);//写功能寄存器1
		AD9959_WriteData(FR2_ADD,2,FR2_data);//写功能寄存器1
		AD9959_WriteData(CFR_ADD,3,CFR_data);//写通道功能寄存器
	}
}


/************************************************************
** 函数名称 ：void AD9959_SetFSK(uint8_t Channel, uint32_t *data,uint16_t Phase)
** 函数功能 ：设置FSK调制的参数
** 入口参数 ：Channel:  输出通道 CH0-CH3
							*data:	调整频率数据的起始地址
							Phase:	输出相位,范围：0~16383(对应角度：0°~360°)
** 出口参数 ：无
** 函数说明 ：FSK时信号幅度默认为最大
**************************************************************/
void AD9959_SetFSK(uint8_t Channel, uint32_t *data,uint16_t Phase)
{
	uint8_t i=0;
	uint8_t CHANNEL[1]={0x00};	
	
	CHANNEL[0]=Channel;
	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn；以下设置均针对CHn
	Write_CPOW0(Phase);//设置相位
	
	Write_CFTW0(data[0]);
	for(i=0;i<15;i++)
		Write_Profile_Fre(i, data[i+1]);	
}

/************************************************************
** 函数名称 ：void AD9959_SetASK(uint8_t Channel, uint32_t *data,uint32_t fre,uint16_t Phase)
** 函数功能 ：设置ASK调制的参数
** 入口参数 ：Channel:  输出通道 CH0-CH3
							*data:  调整幅度数据的起始地址
							Freq:		输出频率，范围0~200 000 000 Hz
							Phase:	输出相位,范围：0~16383(对应角度：0°~360°)
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void AD9959_SetASK(uint8_t Channel, uint16_t *data,uint32_t fre,uint16_t Phase)
{
	uint8_t i=0;
	uint8_t CHANNEL[1]={0x00};	
	
	CHANNEL[0]=Channel;
	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn；以下设置均针对CHn
	Write_CFTW0(fre);//设置频率
	Write_CPOW0(Phase);//设置相位
	
	Write_ACR(data[0]);
	for(i=0;i<15;i++)
		Write_Profile_Ampli(i, data[i+1]);	
}

/************************************************************
** 函数名称 ：void AD9959_SetPSK(uint8_t Channel, uint16_t *data,uint32_t fre,uint16_t Phase)
** 函数功能 ：设置PSK调制的参数
** 入口参数 ：Channel:  输出通道 CH0-CH3
							*data:	调整相位数据的起始地址
							Freq:		输出频率，范围0~200 000 000 Hz
** 出口参数 ：无
** 函数说明 ：无
**************************************************************/
void AD9959_SetPSK(uint8_t Channel, uint16_t *data,uint32_t Freq)
{
	uint8_t i=0;
	uint8_t CHANNEL[1]={0x00};	
	
	CHANNEL[0]=Channel;
	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn；以下设置均针对CHn
	Write_CFTW0(Freq);
	
	Write_CPOW0(data[0]);
	for(i=0;i<15;i++)
		Write_Profile_Phase(i, data[i+1]);	
}

/************************************************************
** 函数名称 ：static uint32_t AD9959_ModulationClampCarrier(uint32_t carrier_hz)
** 函数作用 ：把二进制调制载波频率限制在题目要求的110MHz~130MHz范围内。
** 输入输出 ：carrier_hz为调用者希望设置的载波频率，单位Hz；返回值为钳位后的安全频率。
** 状态语义 ：本函数不访问硬件，只做边界保护，避免后续写入AD9959时生成越界频点。
**************************************************************/
static uint32_t AD9959_ModulationClampCarrier(uint32_t carrier_hz)
{
	/* 步骤1：低于题目下限时钳位到110MHz，避免出现接收机搜索范围外的载波。 */
	if(carrier_hz < AD9959_MOD_FREQ_MIN_HZ)
	{
		carrier_hz = AD9959_MOD_FREQ_MIN_HZ;
	}

	/* 步骤2：高于题目上限时钳位到130MHz，保证所有封装函数都满足赛题频率范围。 */
	if(carrier_hz > AD9959_MOD_FREQ_MAX_HZ)
	{
		carrier_hz = AD9959_MOD_FREQ_MAX_HZ;
	}

	return carrier_hz;
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationRememberTim2Default(void)
** 函数作用 ：保存TIM2的默认10kHz配置，供直接AM/FM临时改频后恢复使用。
** 输入输出 ：无参数、无返回值；只在首次调用时读取htim2.Init中的PSC和ARR。
** 状态语义 ：Start函数会先调用本函数，保证直接AM/FM把TIM2切到400kHz前已经记住原始10kHz节拍。
**************************************************************/
static void AD9959_ModulationRememberTim2Default(void)
{
	/* 步骤1：如果已经保存过默认配置，直接返回，避免直接AM/FM运行时把400kHz误保存成默认值。 */
	if(g_ad9959_tim2_default_saved != 0u)
	{
		return;
	}

	/* 步骤2：记录CubeMX/用户当前配置好的TIM2参数；本工程当前配置对应10kHz数字码元节拍。 */
	g_ad9959_tim2_default_prescaler = htim2.Init.Prescaler;
	g_ad9959_tim2_default_period = htim2.Init.Period;
	g_ad9959_tim2_default_saved = 1u;
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationApplyTim2Config(uint32_t prescaler,uint32_t period)
** 函数作用 ：在不修改.ioc的前提下，运行时切换TIM2的PSC和ARR。
** 输入输出 ：prescaler为TIM2预分频寄存器值，period为自动重装载寄存器值；无返回值。
** 状态语义 ：调用前TIM2应已停止；调用后清零计数器和更新标志，让下一次Start从新节拍开始。
**************************************************************/
static void AD9959_ModulationApplyTim2Config(uint32_t prescaler,uint32_t period)
{
	/* 步骤1：同步HAL句柄中的参数，便于后续调试时看到当前TIM2运行配置。 */
	htim2.Init.Prescaler = prescaler;
	htim2.Init.Period = period;

	/* 步骤2：直接写硬件PSC/ARR/CNT，避免重新执行CubeMX初始化函数造成额外副作用。 */
	__HAL_TIM_SET_PRESCALER(&htim2, prescaler);
	__HAL_TIM_SET_AUTORELOAD(&htim2, period);
	__HAL_TIM_SET_COUNTER(&htim2, 0u);

	/* 步骤3：产生一次更新事件装载新PSC/ARR，再清掉更新标志，防止启动后立刻误进一次中断。 */
	htim2.Instance->EGR = TIM_EGR_UG;
	__HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_UPDATE);
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationRestoreTim2Default(void)
** 函数作用 ：把TIM2恢复到默认10kHz节拍，保证2ASK/2FSK/2PSK码速率仍为10kbps。
** 输入输出 ：无参数、无返回值；内部使用首次启动调制时保存的PSC和ARR。
** 状态语义 ：AM停止、数字调制启动和异常保护都会调用本函数恢复节拍。
**************************************************************/
static void AD9959_ModulationRestoreTim2Default(void)
{
	/* 步骤1：确保默认值已保存；若尚未保存，则用当前htim2.Init作为恢复基准。 */
	AD9959_ModulationRememberTim2Default();

	/* 步骤2：恢复TIM2默认PSC/ARR，预期回到用户配置的10kHz中断节拍。 */
	AD9959_ModulationApplyTim2Config(g_ad9959_tim2_default_prescaler, g_ad9959_tim2_default_period);
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationApplyDigitalTimer(uint32_t symbol_rate_hz)
** 函数作用 ：按屏幕设置的码元速率运行时切换 TIM2，不修改 CubeMX 生成配置。
** 输入输出 ：symbol_rate_hz 为 ASK/FSK/PSK 每秒发送的码元数；0 会自动回退到 10kHz。
** 状态语义 ：数字调制启动前调用；停止调制时仍由 AD9959_ModulationRestoreTim2Default() 恢复默认节拍。
**************************************************************/
static void AD9959_ModulationApplyDigitalTimer(uint32_t symbol_rate_hz)
{
	uint64_t default_tick_count;
	uint64_t digital_tick_count;
	uint32_t period_count;
	uint32_t prescaler_count;

	/* 步骤1：先保存默认10kHz配置，后续所有倍率换算都以这个用户配置为基准。 */
	AD9959_ModulationRememberTim2Default();

	/* 步骤2：码元速率为0时回退到默认10kHz，避免除零并保证异常输入仍可输出。 */
	if(symbol_rate_hz == 0u)
	{
		symbol_rate_hz = AD9959_MOD_DEFAULT_SYMBOL_RATE_HZ;
	}

	/* 步骤3：默认10kHz直接恢复原始PSC/ARR，不做近似换算，避免默认场景出现额外误差。 */
	if(symbol_rate_hz == AD9959_MOD_DEFAULT_SYMBOL_RATE_HZ)
	{
		AD9959_ModulationRestoreTim2Default();
		return;
	}

	/* 步骤4：用64位计算总分频系数，防止低码元速率时乘法溢出。 */
	default_tick_count = ((uint64_t)g_ad9959_tim2_default_prescaler + 1ULL) * ((uint64_t)g_ad9959_tim2_default_period + 1ULL);
	digital_tick_count = (default_tick_count * (uint64_t)AD9959_MOD_DEFAULT_SYMBOL_RATE_HZ + ((uint64_t)symbol_rate_hz / 2ULL)) / (uint64_t)symbol_rate_hz;
	if(digital_tick_count == 0ULL)
	{
		digital_tick_count = 1ULL;
	}
	if(digital_tick_count > 0xFFFFFFFFULL)
	{
		digital_tick_count = 0xFFFFFFFFULL;
	}

	/* 步骤5：优先沿用默认ARR计数值，只调整PSC；若目标总分频更小，则缩小ARR保证寄存器有效。 */
	period_count = g_ad9959_tim2_default_period + 1u;
	if(period_count == 0u)
	{
		period_count = 1u;
	}
	if((uint64_t)period_count > digital_tick_count)
	{
		period_count = (uint32_t)digital_tick_count;
	}
	if(period_count == 0u)
	{
		period_count = 1u;
	}

	/* 步骤6：按四舍五入反推PSC计数值；最小保持1，避免写入-1这类无效寄存器值。 */
	prescaler_count = (uint32_t)((digital_tick_count + ((uint64_t)period_count / 2ULL)) / (uint64_t)period_count);
	if(prescaler_count == 0u)
	{
		prescaler_count = 1u;
	}

	/* 步骤7：实际写入TIM2寄存器，寄存器值等于计数值减1。 */
	AD9959_ModulationApplyTim2Config(prescaler_count - 1u, period_count - 1u);
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationApplyDirectTimer(void)
** 函数作用 ：把TIM2从默认10kHz临时切到400kHz，给直接AM/FM提供40点正弦更新节拍。
** 输入输出 ：无参数、无返回值；根据默认10kHz配置计算40倍节拍。
** 状态语义 ：只在直接AM/FM启动前调用，停止AM/FM时必须恢复默认10kHz节拍。
**************************************************************/
static void AD9959_ModulationApplyDirectTimer(void)
{
	uint32_t default_tick_count;
	uint32_t direct_tick_count;
	uint32_t period_count;
	uint32_t prescaler_count;

	/* 步骤1：先保存默认10kHz参数，作为计算400kHz节拍和后续恢复的共同基准。 */
	AD9959_ModulationRememberTim2Default();

	/* 步骤2：按“40点组成1个10kHz调制周期”计算总分频系数；默认10kHz乘40得到400kHz。 */
	default_tick_count = (g_ad9959_tim2_default_prescaler + 1u) * (g_ad9959_tim2_default_period + 1u);
	direct_tick_count = default_tick_count / AD9959_DIRECT_TIM2_RATE_MULTIPLE;
	if(direct_tick_count == 0u)
	{
		direct_tick_count = 1u;
	}

	/* 步骤3：优先保持ARR计数为24，当前工程会得到PSC=24、ARR=23，即约400kHz。 */
	period_count = AD9959_DIRECT_TIM2_PERIOD_COUNT;
	if(period_count > direct_tick_count)
	{
		period_count = direct_tick_count;
	}
	if(period_count == 0u)
	{
		period_count = 1u;
	}

	/* 步骤4：根据总分频系数反推PSC；若不能整除，会四舍五入到最接近的节拍。 */
	prescaler_count = (direct_tick_count + (period_count / 2u)) / period_count;
	if(prescaler_count == 0u)
	{
		prescaler_count = 1u;
	}

	/* 步骤5：写入运行时配置；寄存器值等于计数值减1。 */
	AD9959_ModulationApplyTim2Config(prescaler_count - 1u, period_count - 1u);
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationProfilePinsLow(void)
** 函数作用 ：把P0~P3全部拉低，让AD9959 profile选择回到0号状态。
** 输入输出 ：无参数、无返回值；只操作GPIO，不写AD9959寄存器。
** 状态语义 ：Start/Stop/异常保护都会调用，保证调制控制脚不会停在随机状态。
**************************************************************/
static void AD9959_ModulationProfilePinsLow(void)
{
	/* 步骤1：P0~P3全部置0；在二进制调制中代表低电平状态，在直接AM/FM中只是安全复位控制脚。 */
	AD9959_P0_L;
	AD9959_P1_L;
	AD9959_P2_L;
	AD9959_P3_L;
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationDisableAllChannels(void)
** 函数作用 ：把 CH0~CH3 的 CFR 调制选择全部清回 DISABLE_Mod。
** 输入输出 ：无参数、无返回值；只预写 AD9959 寄存器，不在内部执行 IO_Update。
** 状态语义 ：ASK/FSK/PSK 启动后会把 CH0 置为数字调制模式；若停止时只停 TIM2 而不清 CFR，
**            后续 CH2/CH3 普通正弦输出可能继续被 DDS 内部 profile/modulation 状态影响。
**************************************************************/
static void AD9959_ModulationDisableAllChannels(void)
{
	uint8_t i;
	const uint8_t channels[4] = {CH0, CH1, CH2, CH3};

	/* 步骤1：逐通道写回“无调制”状态，彻底断开 ASK/FSK/PSK 留下的 profile 选择关系。
	 * 步骤2：不在循环里 IO_Update，避免四个通道分别锁存造成中间态输出。
	 * 步骤3：调用者统一 IO_Update，一次性让所有通道回到普通正弦寄存器路径。 */
	for(i=0u; i<4u; i++)
	{
		AD9959_Modulation_Init(channels[i], DISABLE_Mod, SWEEP_DISABLE, LEVEL_MOD_2);
	}
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationPrepareStart(void)
** 函数作用 ：为2ASK/2FSK/2PSK/直接AM/直接FM启动前准备统一的安全状态。
** 输入输出 ：无参数、无返回值；内部停止TIM2并清理P0~P3与调制下标。
** 状态语义 ：Stop函数和Start函数都通过这里保证“先停调制节拍，再改AD9959寄存器”，避免配置过程中控制脚乱跳。
**************************************************************/
static void AD9959_ModulationPrepareStart(void)
{
	/* 步骤1：记录TIM2默认10kHz参数，便于直接AM/FM临时切到400kHz后恢复。 */
	AD9959_ModulationRememberTim2Default();

	/* 步骤2：先停止TIM2，避免正在配置profile时中断继续翻转P0~P3导致瞬态错误码元。 */
	HAL_TIM_Base_Stop_IT(&htim2);

	/* 步骤3：清除运行标志、模式和下标，让下一次启动从固定初始状态开始。 */
	g_ad9959_mod_running = 0u;
	g_ad9959_mod_mode = AD9959_MOD_MODE_NONE;
	g_ad9959_mod_bit_index = 0u;

	/* 步骤4：把P0~P3全部拉低，使AD9959在配置期间固定选择profile 0。 */
	AD9959_ModulationProfilePinsLow();
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationArmTimerWithRate(uint8_t mode,uint32_t symbol_rate_hz)
** 函数作用 ：配置完成后按目标模式和目标码元速率启动 TIM2 调制节拍。
** 输入输出 ：mode 指定数字调制、直接 AM 或直接 FM；symbol_rate_hz 只在数字调制时生效。
** 状态语义 ：数字调制按屏幕码元速率运行；直接 AM/FM 仍使用 400kHz 表点更新节拍。
**************************************************************/
static void AD9959_ModulationArmTimerWithRate(uint8_t mode,uint32_t symbol_rate_hz)
{
	/* 步骤1：根据目标模式切换TIM2节拍；直接AM/FM需要400kHz更新，数字调制使用传入码元速率。 */
	if((mode == AD9959_MOD_MODE_AM_DIRECT) || (mode == AD9959_MOD_MODE_FM_DIRECT))
	{
		AD9959_ModulationApplyDirectTimer();
	}
	else
	{
		AD9959_ModulationApplyDigitalTimer(symbol_rate_hz);
	}

	/* 步骤2：先置模式和运行标志，再启动TIM2；若中断立刻到来，也能按正确模式输出。 */
	g_ad9959_mod_mode = mode;
	g_ad9959_mod_running = 1u;

	/* 步骤3：启动定时器中断；若HAL返回失败，立即清状态、拉低P0~P3，并恢复默认10kHz。 */
	if(HAL_TIM_Base_Start_IT(&htim2) != HAL_OK)
	{
		g_ad9959_mod_running = 0u;
		g_ad9959_mod_mode = AD9959_MOD_MODE_NONE;
		g_ad9959_mod_bit_index = 0u;
		AD9959_ModulationProfilePinsLow();
		AD9959_ModulationRestoreTim2Default();
	}
}

/************************************************************
** 函数名称 ：static void AD9959_ModulationArmTimer(uint8_t mode)
** 函数作用 ：兼容旧启动函数的定时器启动入口，数字调制固定回到默认 10kHz。
** 输入输出 ：mode 指定调制模式；无返回值，启动失败时内部清状态并恢复默认 TIM2。
** 状态语义 ：旧 AD9959_Start2ASK/FSK/PSK 继续走 10kHz，避免已有调用因为新参数化接口改变行为。
**************************************************************/
static void AD9959_ModulationArmTimer(uint8_t mode)
{
	/* 步骤1：旧接口不传速率，因此统一使用默认 10kHz 码元节拍。 */
	AD9959_ModulationArmTimerWithRate(mode, AD9959_MOD_DEFAULT_SYMBOL_RATE_HZ);
}

/************************************************************
** 函数名称 ：void AD9959_Start2ASK_Config(uint32_t carrier_hz,uint16_t zero_amp_percent,uint32_t symbol_rate_hz)
** 函数作用 ：按屏幕参数配置 2ASK，bit1 固定满幅，只改变 bit0 的相对幅度。
** 输入输出 ：carrier_hz 为载波 Hz；zero_amp_percent 为 bit0 幅度百分比；symbol_rate_hz 为码元速率 Hz。
** 状态语义 ：固定使用 CH0+P0；P0=0 输出 bit0 幅度，P0=1 输出满幅，TIM2 按传入速率循环发送当前 8bit 码型。
**************************************************************/
void AD9959_Start2ASK_Config(uint32_t carrier_hz, uint16_t zero_amp_percent, uint32_t symbol_rate_hz)
{
	uint8_t i;
	uint32_t zero_amp;
	uint16_t ask_data[AD9959_MOD_PROFILE_COUNT];

	/* 步骤1：先停TIM2并拉低P0，保证写profile期间不会输出半配置状态。 */
	AD9959_ModulationPrepareStart();

	/* 步骤2：只钳位低电平幅度比例；载波由屏幕输入决定，便于 100MHz/110MHz 等不同测试点复用。 */
	if(zero_amp_percent > 100u)
	{
		zero_amp_percent = 100u;
	}
	zero_amp = ((uint32_t)AD9959_MOD_AMP_FULL * (uint32_t)zero_amp_percent + 50u) / 100u;
	if(zero_amp > AD9959_MOD_AMP_FULL)
	{
		zero_amp = AD9959_MOD_AMP_FULL;
	}

	/* 步骤3：默认把所有profile写成满幅，未用profile即使被误选中也不会变成随机幅度。 */
	for(i=0u; i<AD9959_MOD_PROFILE_COUNT; i++)
	{
		ask_data[i] = AD9959_MOD_AMP_FULL;
	}

	/* 步骤4：按你的定义设置两个状态；bit0 幅度可调，bit1 始终保持满幅1023。 */
	ask_data[0] = (uint16_t)zero_amp;
	ask_data[1] = AD9959_MOD_AMP_FULL;

	/* 步骤5：写入ASK幅度profile和调制模式，最后IO_Update一次性生效，避免中间态输出。 */
	AD9959_SetASK(AD9959_MOD_CHANNEL, ask_data, carrier_hz, AD9959_MOD_PHASE_0);
	AD9959_Modulation_Init(AD9959_MOD_CHANNEL, ASK, SWEEP_DISABLE, LEVEL_MOD_2);
	IO_Update();

	/* 步骤6：按屏幕码元速率启动TIM2；symbol_rate_hz 为0时内部会回退到默认10kHz。 */
	AD9959_ModulationArmTimerWithRate(AD9959_MOD_MODE_DIGITAL, symbol_rate_hz);
}

/************************************************************
** 函数名称 ：void AD9959_Start2ASK(uint32_t carrier_hz)
** 函数作用 ：兼容旧接口启动固定 2ASK，保持 0%/满幅和 10kHz 码元速率。
** 输入输出 ：carrier_hz 为载波频率，单位 Hz；无返回值。
** 状态语义 ：旧调用等价于屏幕 ASK 低幅度 0%、调制速率 10kHz。
**************************************************************/
void AD9959_Start2ASK(uint32_t carrier_hz)
{
	/* 步骤1：旧接口直接复用新参数化实现，避免两套ASK配置逻辑长期分叉。 */
	AD9959_Start2ASK_Config(carrier_hz, 0u, AD9959_MOD_DEFAULT_SYMBOL_RATE_HZ);
}

/************************************************************
** 函数名称 ：void AD9959_Start2FSK_Config(uint32_t carrier_hz,uint32_t hop_delta_hz,uint32_t symbol_rate_hz)
** 函数作用 ：按屏幕参数配置 2FSK，让跳频量和码元速率都可以由屏幕设置。
** 输入输出 ：carrier_hz 为载波 Hz；hop_delta_hz 为相对跳频 Hz；symbol_rate_hz 为码元速率 Hz。
** 状态语义 ：固定使用 CH0+P0；P0=0 输出载波，P0=1 输出跳频频点，越界时自动向下跳频。
**************************************************************/
void AD9959_Start2FSK_Config(uint32_t carrier_hz, uint32_t hop_delta_hz, uint32_t symbol_rate_hz)
{
	uint8_t i;
	uint32_t hop_hz;
	uint32_t fsk_data[AD9959_MOD_PROFILE_COUNT];

	/* 步骤1：先停TIM2并拉低P0，确保频率profile重写时P0不会继续切换。 */
	AD9959_ModulationPrepareStart();

	/* 步骤2：优先使用 carrier+delta；若加法溢出或超出题目常用上限，则尝试 carrier-delta。 */
	if((carrier_hz <= AD9959_MOD_FREQ_MAX_HZ) && (hop_delta_hz <= (AD9959_MOD_FREQ_MAX_HZ - carrier_hz)))
	{
		hop_hz = carrier_hz + hop_delta_hz;
	}
	else if((carrier_hz >= AD9959_MOD_FREQ_MIN_HZ) && (hop_delta_hz <= (carrier_hz - AD9959_MOD_FREQ_MIN_HZ)))
	{
		hop_hz = carrier_hz - hop_delta_hz;
	}
	else
	{
		/* 步骤3：上下都放不下时不硬改载波，只让两个profile同频，保证不会因无符号下溢写出异常频点。 */
		hop_hz = carrier_hz;
	}

	/* 步骤4：默认把所有profile写成载波频率，避免未用profile残留旧频率造成异常输出。 */
	for(i=0u; i<AD9959_MOD_PROFILE_COUNT; i++)
	{
		fsk_data[i] = carrier_hz;
	}

	/* 步骤5：设置二进制两个状态；data[0]对应P0低电平，data[1]对应P0高电平。 */
	fsk_data[0] = carrier_hz;
	fsk_data[1] = hop_hz;

	/* 步骤6：FSK不改幅度profile，先把CH0幅度设为满幅，再写频率profile与调制模式。 */
	AD9959_Set_Amp(AD9959_MOD_CHANNEL, AD9959_MOD_AMP_FULL);
	AD9959_SetFSK(AD9959_MOD_CHANNEL, fsk_data, AD9959_MOD_PHASE_0);
	AD9959_Modulation_Init(AD9959_MOD_CHANNEL, FSK, SWEEP_DISABLE, LEVEL_MOD_2);
	IO_Update();

	/* 步骤7：按屏幕码元速率启动TIM2；symbol_rate_hz 为0时内部会回退到默认10kHz。 */
	AD9959_ModulationArmTimerWithRate(AD9959_MOD_MODE_DIGITAL, symbol_rate_hz);
}

/************************************************************
** 函数名称 ：void AD9959_Start2FSK(uint32_t carrier_hz)
** 函数作用 ：兼容旧接口启动固定 2FSK，保持 20kHz 跳频和 10kHz 码元速率。
** 输入输出 ：carrier_hz 为载波频率，单位 Hz；无返回值。
** 状态语义 ：旧调用等价于屏幕 FSK 跳频 20kHz、调制速率 10kHz。
**************************************************************/
void AD9959_Start2FSK(uint32_t carrier_hz)
{
	/* 步骤1：旧接口直接复用新参数化实现，避免跳频越界保护出现两份不同逻辑。 */
	AD9959_Start2FSK_Config(carrier_hz, AD9959_MOD_FSK_DELTA_HZ, AD9959_MOD_DEFAULT_SYMBOL_RATE_HZ);
}

/************************************************************
** 函数名称 ：void AD9959_Start2PSK_Config(uint32_t carrier_hz,uint16_t phase_degree,uint32_t symbol_rate_hz)
** 函数作用 ：按屏幕参数配置 2PSK，让相位差和码元速率都可以由屏幕设置。
** 输入输出 ：carrier_hz 为载波 Hz；phase_degree 为 P0=1 的相位角；symbol_rate_hz 为码元速率 Hz。
** 状态语义 ：固定使用 CH0+P0；P0=0 输出 0°，P0=1 输出 phase_degree 对应相位。
**************************************************************/
void AD9959_Start2PSK_Config(uint32_t carrier_hz, uint16_t phase_degree, uint32_t symbol_rate_hz)
{
	uint8_t i;
	uint32_t phase_word;
	uint16_t psk_data[AD9959_MOD_PROFILE_COUNT];

	/* 步骤1：先停TIM2并拉低P0，确保相位profile重写期间没有错误相位跳变。 */
	AD9959_ModulationPrepareStart();

	/* 步骤2：把角度按360度循环，999这类输入也能落到合法相位。 */
	phase_degree = (uint16_t)(phase_degree % 360u);
	phase_word = ((uint32_t)phase_degree * AD9959_MOD_PHASE_FULL_SCALE + 180u) / 360u;
	if(phase_word >= AD9959_MOD_PHASE_FULL_SCALE)
	{
		phase_word = AD9959_MOD_PHASE_0;
	}

	/* 步骤3：默认把所有profile写成目标相位，避免未用profile残留旧相位。 */
	for(i=0u; i<AD9959_MOD_PROFILE_COUNT; i++)
	{
		psk_data[i] = (uint16_t)phase_word;
	}

	/* 步骤4：设置二进制两个状态；data[0]对应P0低电平0°，data[1]对应P0高电平目标相位。 */
	psk_data[0] = AD9959_MOD_PHASE_0;
	psk_data[1] = (uint16_t)phase_word;

	/* 步骤5：PSK不改幅度profile，先把CH0幅度设为满幅，再写相位profile与调制模式。 */
	AD9959_Set_Amp(AD9959_MOD_CHANNEL, AD9959_MOD_AMP_FULL);
	AD9959_SetPSK(AD9959_MOD_CHANNEL, psk_data, carrier_hz);
	AD9959_Modulation_Init(AD9959_MOD_CHANNEL, PSK, SWEEP_DISABLE, LEVEL_MOD_2);
	IO_Update();

	/* 步骤6：按屏幕码元速率启动TIM2；symbol_rate_hz 为0时内部会回退到默认10kHz。 */
	AD9959_ModulationArmTimerWithRate(AD9959_MOD_MODE_DIGITAL, symbol_rate_hz);
}

/************************************************************
** 函数名称 ：void AD9959_Start2PSK(uint32_t carrier_hz)
** 函数作用 ：兼容旧接口启动固定 2PSK，保持 180° 相位差和 10kHz 码元速率。
** 输入输出 ：carrier_hz 为载波频率，单位 Hz；无返回值。
** 状态语义 ：旧调用等价于屏幕 PSK 相位 180°、调制速率 10kHz。
**************************************************************/
void AD9959_Start2PSK(uint32_t carrier_hz)
{
	/* 步骤1：旧接口直接复用新参数化实现，保证旧测试入口和屏幕入口走同一套PSK配置。 */
	AD9959_Start2PSK_Config(carrier_hz, 180u, AD9959_MOD_DEFAULT_SYMBOL_RATE_HZ);
}

/************************************************************
** 函数名称 ：void AD9959_StartAM(uint32_t carrier_hz)
** 函数作用 ：按直接寄存器更新方式配置CH0正弦AM，载波默认用于100kHz低频观察。
** 输入输出 ：carrier_hz为CH0载波频率，单位Hz；函数无返回值，当前不强制钳位，便于100kHz联调。
** 状态语义 ：TIM2在AM_DIRECT模式下临时切到400kHz，每次tick先锁存上一拍ACR，再预写下一拍ACR。
**************************************************************/
void AD9959_StartAM(uint32_t carrier_hz)
{
	uint8_t i;
	uint8_t CHANNEL[1] = {AD9959_MOD_CHANNEL};

	/* 步骤1：先停TIM2并拉低P0~P3，确保切换到直接写寄存器模式时没有旧profile控制脚在跳变。 */
	AD9959_ModulationPrepareStart();

	/* 步骤2：记录中心载波，Stop时用它恢复未调制输出；AM本身只更新幅度，不更新频率。 */
	g_ad9959_direct_carrier_hz = carrier_hz;

	/* 步骤3：把40点AM幅度表预转换为ACR字节；TIM2中断里只发送字节，不再计算正弦或拆字节。 */
	for(i=0u; i<AD9959_DIRECT_TABLE_COUNT; i++)
	{
		AD9959_BuildACRBytes(AD9959_AM_DIRECT_AMP_TABLE[i], g_ad9959_am_direct_acr_table[i]);
	}

	/* 步骤4：选择CH0，写入载波频率和0°相位，并关闭AD9959内部调制选择，改由定时器直接更新ACR。 */
	AD9959_WriteData(CSR_ADD,1,CHANNEL);
	Write_CFTW0(carrier_hz);
	Write_CPOW0(AD9959_MOD_PHASE_0);
	AD9959_WriteData(ACR_ADD,3,g_ad9959_am_direct_acr_table[0]);
	AD9959_Modulation_Init(AD9959_MOD_CHANNEL, DISABLE_Mod, SWEEP_DISABLE, LEVEL_MOD_2);
	IO_Update();

	/* 步骤5：第0点已经生效后，先预写第1点但不锁存；下一次TIM2入口会立刻锁存第1点。 */
	AD9959_DirectPreloadACRIndex(1u);

	/* 步骤6：AM/FM模式下该下标表示“下一次要预写的表下标”；第1点已预写，所以从第2点开始。 */
	g_ad9959_mod_bit_index = 2u;

	/* 步骤7：按直接AM模式启动TIM2；400kHz/40点=10kHz，定时边界只做快速锁存。 */
	AD9959_ModulationArmTimer(AD9959_MOD_MODE_AM_DIRECT);
}

/************************************************************
** 函数名称 ：void AD9959_StartFM(uint32_t carrier_hz)
** 函数作用 ：按直接寄存器更新方式配置CH0正弦FM，默认10kHz调制频率、75kHz频偏。
** 输入输出 ：carrier_hz为CH0中心载波频率，单位Hz；函数无返回值，100kHz载波时频率约25kHz~175kHz。
** 状态语义 ：TIM2在FM_DIRECT模式下临时切到400kHz，每次tick先锁存上一拍CFTW0，再预写下一拍CFTW0。
**************************************************************/
void AD9959_StartFM(uint32_t carrier_hz)
{
	uint8_t i;
	uint8_t CHANNEL[1] = {AD9959_MOD_CHANNEL};
	int32_t signed_freq;
	uint32_t freq_hz;

	/* 步骤1：先停TIM2并拉低P0~P3，确保切换到直接写频率寄存器时没有旧profile控制脚在跳变。 */
	AD9959_ModulationPrepareStart();

	/* 步骤2：记录中心载波，Stop时用它恢复未调制输出。 */
	g_ad9959_direct_carrier_hz = carrier_hz;

	/* 步骤3：把40点FM频率表预转换为CFTW0字节；低于0Hz的异常点直接钳位到0Hz。 */
	for(i=0u; i<AD9959_DIRECT_TABLE_COUNT; i++)
	{
		signed_freq = (int32_t)carrier_hz + AD9959_FM_DIRECT_OFFSET_TABLE[i];
		if(signed_freq < 0)
		{
			freq_hz = 0u;
		}
		else
		{
			freq_hz = (uint32_t)signed_freq;
		}
		AD9959_BuildCFTWBytes(freq_hz, g_ad9959_fm_direct_cftw_table[i]);
	}

	/* 步骤4：选择CH0，写入满幅、0°相位和第0个FM频点，并关闭AD9959内部调制选择。 */
	AD9959_WriteData(CSR_ADD,1,CHANNEL);
	Write_ACR(AD9959_MOD_AMP_FULL);
	Write_CPOW0(AD9959_MOD_PHASE_0);
	AD9959_WriteData(CFTW0_ADD,4,g_ad9959_fm_direct_cftw_table[0]);
	AD9959_Modulation_Init(AD9959_MOD_CHANNEL, DISABLE_Mod, SWEEP_DISABLE, LEVEL_MOD_2);
	IO_Update();

	/* 步骤5：第0点已经生效后，先预写第1点但不锁存；下一次TIM2入口会立刻锁存第1点。 */
	AD9959_DirectPreloadCFTWIndex(1u);

	/* 步骤6：AM/FM模式下该下标表示“下一次要预写的表下标”；第1点已预写，所以从第2点开始。 */
	g_ad9959_mod_bit_index = 2u;

	/* 步骤7：按直接FM模式启动TIM2；400kHz/40点=10kHz，频偏仍保持题目要求的75kHz。 */
	AD9959_ModulationArmTimer(AD9959_MOD_MODE_FM_DIRECT);
}

/************************************************************
** 函数名称 ：void AD9959_StopModulation(void)
** 函数作用 ：停止2ASK/2FSK/2PSK/直接AM/直接FM调制，让P0~P3回到低电平安全状态。
** 输入输出 ：无参数、无返回值；函数停止TIM2并清状态，直接AM/FM会额外恢复未调制CH0输出。
** 状态语义 ：调用后TIM2不再推进调制；若之前是直接AM/FM，会把TIM2从400kHz恢复到默认10kHz。
**************************************************************/
void AD9959_StopModulation(void)
{
	uint8_t CHANNEL[1] = {AD9959_MOD_CHANNEL};
	uint8_t last_mode;

	/* 步骤1：记录停止前的模式，后续用它判断直接AM/FM是否需要恢复CH0中心输出。 */
	last_mode = g_ad9959_mod_mode;

	/* 步骤2：先停止TIM2，保证停止过程中不会再进入AD9959_ModulationTick_10kHz()推进调制。 */
	HAL_TIM_Base_Stop_IT(&htim2);

	/* 步骤3：清除运行状态、模式和下标，为下一次Start从固定初始状态重新开始做准备。 */
	g_ad9959_mod_running = 0u;
	g_ad9959_mod_mode = AD9959_MOD_MODE_NONE;
	g_ad9959_mod_bit_index = 0u;

	/* 步骤4：拉低P0~P3，停止后固定选择profile 0，便于示波器和逻辑分析仪确认。 */
	AD9959_ModulationProfilePinsLow();

	/* 步骤5：把 AD9959 内部通道调制模式全部清掉。
	 * 1. 这一步专门处理“点过 ASK/FSK/PSK 后，CH3 幅值不再受普通 ACR 写入控制”的残留问题。
	 * 2. 只停 TIM2 只能让 P0 不再翻转，不能自动清 DDS 的 CFR[23:22] 调制选择位。
	 * 3. 统一 IO_Update 后，后续 AM/FМ/CW 普通正弦输出会重新走 CFTW0/ACR/CPOW0 路径。 */
	AD9959_ModulationDisableAllChannels();
	IO_Update();

	/* 步骤6：恢复TIM2默认10kHz节拍，保证下一次启动2ASK/2FSK/2PSK时仍为10kbps。 */
	AD9959_ModulationRestoreTim2Default();

	/* 步骤7：若停止前是直接AM，恢复中心载波和中间幅度，避免输出停在某个调幅采样点。 */
	if(last_mode == AD9959_MOD_MODE_AM_DIRECT)
	{
		AD9959_WriteData(CSR_ADD,1,CHANNEL);
		Write_CFTW0(g_ad9959_direct_carrier_hz);
		Write_ACR(AD9959_AM_AMP_CENTER);
		AD9959_Modulation_Init(AD9959_MOD_CHANNEL, DISABLE_Mod, SWEEP_DISABLE, LEVEL_MOD_2);
		IO_Update();
	}

	/* 步骤8：若停止前是直接FM，恢复中心载波和满幅输出，避免输出停在某个偏移频点。 */
	if(last_mode == AD9959_MOD_MODE_FM_DIRECT)
	{
		AD9959_WriteData(CSR_ADD,1,CHANNEL);
		Write_CFTW0(g_ad9959_direct_carrier_hz);
		Write_ACR(AD9959_MOD_AMP_FULL);
		AD9959_Modulation_Init(AD9959_MOD_CHANNEL, DISABLE_Mod, SWEEP_DISABLE, LEVEL_MOD_2);
		IO_Update();
	}
}

/************************************************************
** 函数名称 ：void AD9959_ModulationTick_10kHz(void)
** 函数作用 ：TIM2调制中断专用tick，按当前模式输出数字码元或推进直接AM/FM双阶段更新。
** 输入输出 ：无参数、无返回值；数字调制只翻GPIO，直接AM/FM入口先锁存上一拍，再预写下一拍。
** 状态语义 ：数字调制下TIM2为10kHz；直接AM/FM下TIM2为400kHz，bit_index表示下一次要预写的表下标。
**************************************************************/
void AD9959_ModulationTick_10kHz(void)
{
	uint8_t bit_index;
	uint8_t bit_value;

	/* 步骤1：未启动调制时保持P0~P3低电平，避免TIM2误启动后产生无意义码元或AM档位。 */
	if(g_ad9959_mod_running == 0u)
	{
		AD9959_ModulationProfilePinsLow();
		return;
	}

	/* 步骤2：直接AM入口先快速锁存上一拍预写的ACR，让真正输出变化尽量贴近TIM2边界。 */
	if(g_ad9959_mod_mode == AD9959_MOD_MODE_AM_DIRECT)
	{
		AD9959_IO_Update_Fast();

		/* 步骤3：锁存完成后再预写下一拍ACR；这段模拟SPI耗时不会影响本拍已经生效的时刻。 */
		bit_index = g_ad9959_mod_bit_index;
		if(bit_index >= AD9959_DIRECT_TABLE_COUNT)
		{
			bit_index = 0u;
		}

		AD9959_DirectPreloadACRIndex(bit_index);

		bit_index++;
		if(bit_index >= AD9959_DIRECT_TABLE_COUNT)
		{
			bit_index = 0u;
		}
		g_ad9959_mod_bit_index = bit_index;
		return;
	}

	/* 步骤4：直接FM入口先快速锁存上一拍预写的CFTW0，频率切换时刻比原先更靠近TIM2边界。 */
	if(g_ad9959_mod_mode == AD9959_MOD_MODE_FM_DIRECT)
	{
		AD9959_IO_Update_Fast();

		/* 步骤5：锁存完成后再预写下一拍CFTW0；FM频偏仍由预生成75kHz表保证。 */
		bit_index = g_ad9959_mod_bit_index;
		if(bit_index >= AD9959_DIRECT_TABLE_COUNT)
		{
			bit_index = 0u;
		}

		AD9959_DirectPreloadCFTWIndex(bit_index);

		bit_index++;
		if(bit_index >= AD9959_DIRECT_TABLE_COUNT)
		{
			bit_index = 0u;
		}
		g_ad9959_mod_bit_index = bit_index;
		return;
	}

	/* 步骤6：数字调制模式读取并保护码元下标，防止异常值越过当前 8bit 码型边界。 */
	bit_index = g_ad9959_mod_bit_index;
	if(bit_index >= AD9959_MOD_TEST_BIT_COUNT)
	{
		bit_index = 0u;
	}

	/* 步骤7：按界面确认写入的当前 bit 直接翻转 P0；P1~P3 保持低电平，避免影响 2 电平调制的 profile 选择。 */
	bit_value = g_ad9959_mod_bits[bit_index];
	AD9959_P1_L;
	AD9959_P2_L;
	AD9959_P3_L;
	if(bit_value != 0u)
	{
		AD9959_P0_H;
	}
	else
	{
		AD9959_P0_L;
	}

	/* 步骤8：推进到下一个bit，8bit 当前码型发送完后自动回到第0bit。 */
	bit_index++;
	if(bit_index >= AD9959_MOD_TEST_BIT_COUNT)
	{
		bit_index = 0u;
	}
	g_ad9959_mod_bit_index = bit_index;
}

/************************************************************
** 函数名称 ：void AD9959_SetFre_Sweep(uint8_t Channel, uint32_t s_data,uint32_t e_data,uint8_t fsrr,uint8_t rsrr,uint32_t r_delta,uint32_t f_delta,uint16_t Phase)
** 函数功能 ：设置线性扫频的参数
** 入口参数 ：Channel:  输出通道 CH0-CH3
							s_data:	起始频率，范围0~200 000 000 Hz
							e_data:	结束频率，范围0~200 000 000 Hz
							r_delta:上升步长频率,0~200 000 000Hz
							f_delta:下降步长频率,0~200 000 000Hz

							rsrr:		上升斜率,范围：1~255，系统时钟为500Mhz时一个控制字约为8ns
							fsrr:		下降斜率,范围：1~255
							Ampli:	输出幅度,范围0~1023，控制值0~1023对应输出幅度0~500mVpp左右
							Phase:	输出相位,范围：0~16383(对应角度：0°~360°)
** 出口参数 ：无
** 函数说明 ：频点与频点间停留时间 dT = Xsrr*8 单位ns，扫描点数=(起始-结束)/步长
							扫频总时间=总扫描频点数*dT
**************************************************************/
void AD9959_SetFre_Sweep(uint8_t Channel, uint32_t s_data,uint32_t e_data,uint32_t r_delta,uint32_t f_delta,uint8_t rsrr,uint8_t fsrr,uint16_t Ampli,uint16_t Phase)
{
	uint8_t CHANNEL[1]={0x00};
	uint32_t Fer_data=0;            
	
	CHANNEL[0]=Channel;
	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn；以下设置均针对CHn
	
	Write_CPOW0(Phase);//设置相位
	Write_ACR(Ampli); //幅度设置
	
	Write_LSRR(rsrr,fsrr);//斜率
	
	Fer_data=(uint32_t)r_delta*ACC_FRE_FACTOR;	 //频率转换成控制字
	Write_RDW(Fer_data);//上升步长
	
	Fer_data=(uint32_t)f_delta*ACC_FRE_FACTOR;
	Write_FDW(Fer_data);//下降步长
	
	Write_CFTW0(s_data);//起始频率
	Write_Profile_Fre(0, e_data);//结束频率
}

/************************************************************
** 函数名称 ：void AD9959_SetAmp_Sweep(uint8_t Channel, uint32_t s_Ampli,uint16_t e_Ampli,uint32_t r_delta,uint32_t f_delta,uint8_t rsrr,uint8_t fsrr,uint32_t fre,uint16_t Phase)
** 函数功能 ：设置线性扫幅的参数
** 入口参数 ：Channel:  输出通道 CH0-CH3
							s_Ampli:	起始幅度，控制值0~1023对应输出幅度0~500mVpp左右
							e_Ampli:	结束幅度，
							
							r_delta:	上升步长幅度,0~1023
							f_delta:	下降步长幅度,0~1023

							rsrr:			上升斜率,范围：1~255，系统时钟为500Mhz时一个控制字约为8ns
							fsrr:			下降斜率,范围：1~255

							fre:			输出频率，范围0~200 000 000 Hz
							Phase:		输出相位,范围：0~16383(对应角度：0°~360°)
** 出口参数 ：无
** 函数说明 ：幅点与幅点间停留时间 dT = Xsrr*8 单位ns；扫描点数=(起始-结束)/步长
							扫幅总时间=总扫描幅点数*dT
**************************************************************/
void AD9959_SetAmp_Sweep(uint8_t Channel, uint32_t s_Ampli,uint16_t e_Ampli,uint32_t r_delta,uint32_t f_delta,uint8_t rsrr,uint8_t fsrr,uint32_t fre,uint16_t Phase)
{
	uint8_t CHANNEL[1]={0x00};
	uint8_t ACR_data[3] = {0x00,0x00,0x00};
		
	CHANNEL[0]=Channel;
	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn；以下设置均针对CHn
	
	Write_CFTW0(fre); //幅度频率
	Write_CPOW0(Phase);//设置相位
	
	Write_LSRR(rsrr,fsrr);//斜率
	
	Write_RDW(r_delta<<22);//上升步长
	
	Write_FDW(f_delta<<22);//下降步长

	ACR_data[1] = (uint8_t)(s_Ampli>>8); //高位数据
	ACR_data[2] = (uint8_t)s_Ampli;  //低位数据
  AD9959_WriteData(ACR_ADD,3,ACR_data); //ACR 设定起始幅度
					
	Write_Profile_Ampli(0, e_Ampli);//结束幅度
}


/************************************************************
** 函数名称 ：void AD9959_SetPhase_Sweep(uint8_t Channel, uint16_t s_data,uint16_t e_data,uint16_t r_delta,uint16_t f_delta,uint8_t rsrr,uint8_t fsrr,uint32_t fre,uint16_t Ampli)
** 函数功能 ：设置线性扫相的参数
** 入口参数 ：Channel:  输出通道 CH0-CH3
							s_data:	起始相位，范围：0~16383(对应角度：0°~360°)
							e_data:	结束相位，
							r_delta:上升步长,范围：0~16383(对应角度：0°~360°)
							f_delta:下降步长,

							rsrr:		上升斜率,范围：1~255，系统时钟为500Mhz时一个控制字约为8ns
							fsrr:		下降斜率,范围：1~255
							fre:		输出频率，范围0~200 000 000 Hz
							Ampli:	输出幅度,范围0~1023，控制值0~1023对应输出幅度0~500mVpp左右
** 出口参数 ：无
** 函数说明 ：频点与频点间停留时间 dT = Xsrr*8 单位ns；扫描点数=(起始-结束)/步长
							扫频总时间=总扫描频点数*dT
**************************************************************/
void AD9959_SetPhase_Sweep(uint8_t Channel, uint16_t s_data,uint16_t e_data,uint16_t r_delta,uint16_t f_delta,uint8_t rsrr,uint8_t fsrr,uint32_t fre,uint16_t Ampli)
{
	uint8_t CHANNEL[1]={0x00};
	
	CHANNEL[0]=Channel;
	AD9959_WriteData(CSR_ADD,1,CHANNEL); //控制寄存器写入CHn通道，选择CHn；以下设置均针对CHn
	
	Write_CFTW0(fre); //幅度频率
	Write_ACR(Ampli); //幅度设置
	
	Write_LSRR(rsrr,fsrr);//斜率
	
	Write_RDW(r_delta<<18);//上升步长
	
	Write_FDW(f_delta<<18);//下降步长
	
	Write_CPOW0(s_data);//起始相位
	Write_Profile_Phase(0, e_data);//结束相位
}

void AD9959_setsine(uint8_t Channel,uint32_t Freq,uint16_t Ampli,uint16_t Phase)
{
		/* 步骤1：普通正弦输出前先关闭目标通道调制模式。
		 * 1. ASK/FSK/PSK 会让 DDS 的通道 CFR 进入 profile 调制路径。
		 * 2. 如果不先恢复 DISABLE_Mod，后续只写 ACR 幅值可能仍被旧 profile 状态覆盖，看起来像幅值被锁死。
		 * 3. 这里每次 setsine 都主动清一次目标通道，保证 CH1/CH2/CH3 普通信号不继承数字调制状态。 */
		AD9959_Modulation_Init(Channel, DISABLE_Mod, SWEEP_DISABLE, LEVEL_MOD_2);

		/* 步骤2：把幅值限制在 AD9959 10bit ACR 的合法范围，避免误输入超过1023后写入异常幅值字。 */
		if(Ampli > AD9959_MOD_AMP_FULL)
		{
			Ampli = AD9959_MOD_AMP_FULL;
		}

		/* 步骤3：按普通正弦路径写频率、幅值和相位，最后统一 IO_Update 让三项同时生效。 */
    AD9959_Set_Fre(Channel, Freq);
    AD9959_Set_Amp(Channel, Ampli);
    AD9959_Set_Phase(Channel, Phase);
		IO_Update(); 

}





