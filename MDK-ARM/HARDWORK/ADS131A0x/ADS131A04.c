#include "ADS131A04_EVB.h"
#include "delay.h"
#include "main.h"
#include "stdio.h"
#include "string.h"
#include "spi.h"
#include "tim.h"
#include "arm_math.h"

/* ADS131A04 驱动说明
 * - 底层通信使用硬件 SPI2，按 32bit 设备字收发。
 * - 采样调度使用 TIM4 中断，每个节拍采 1 点。
 * - 保留历史全局变量与接口名，兼容旧代码调用。 */

float ADS131A04_value[ADS_COUNT];              //最终采集数组
float ADSA_B[2][ADS_COUNT],ADSA_B2[2][ADS_COUNT];  
int CJ_flag=0;
int ADS131A04_flag=0,ADS131A04_flag2=0;
int number=0,number2=0;
float ADS131A04_Buf[4] = {0};
int AD_i = 0;


#define ADS131A04_FRAME_WORD_COUNT      6U
#define ADS131A04_FRAME_BYTE_COUNT      24U
#define ADS131A04_SPI_TIMEOUT_MS        30U
#define ADS131A04_POWERUP_TIMEOUT_MS    1000U
#define ADS131A04_COLLECT_TIMEOUT_MS    3000U
#define ADS131A04_DEBUG_RAW_FRAME_COUNT 6U

typedef struct
{
    float *target_buffer;    //目标输出数组首地址
    uint8_t target_channel;  //目标通道号
    uint16_t target_count;   //目标采样点数
    volatile uint16_t current_index; //当前已写入点数
    volatile uint8_t busy;   //采集任务进行中标志（1=正在采集，0=空闲）
    volatile uint8_t done;   //采集完成标志（1=已采满 target_count 点）。
    volatile uint8_t error;  //采集错误标志（1=异常退出，如参数错误/通信失败/超时）。
} ADS131A04_CollectContext;

static ADS131A04_CollectContext g_ads131a04_collect_ctx = {0};
static volatile uint8_t g_ads131a04_last_frame_ok = 1U;
static uint8_t recBuffer[ADS131A04_FRAME_BYTE_COUNT];
static uint32_t g_ads131a04_dummy_words[ADS131A04_FRAME_WORD_COUNT] = {0};
static uint32_t g_ads131a04_rx_words[ADS131A04_FRAME_WORD_COUNT] = {0};
//static uint8_t g_ads131a04_debug_frame_print_count = 0U; 
static float g_ads131a04_fft_in[ADS_COUNT * 2U];
static float g_ads131a04_fft_mag[ADS_COUNT / 2U];
static arm_cfft_radix4_instance_f32 g_ads131a04_fft_inst;

/* 发送 1 个 32bit 设备字，并接收 1 个 32bit 响应字。 */
static uint32_t ADS131A04_TransferWord(uint32_t tx_word)
{
	uint32_t rx_word = 0;


	ADS131A04_CS_L;
	if (HAL_SPI_TransmitReceive(&hspi2, (uint8_t *)&tx_word, (uint8_t *)&rx_word, 1, ADS131A04_SPI_TIMEOUT_MS) != HAL_OK)
	{
		ADS131A04_CS_H;
		return 0;
	}
	ADS131A04_CS_H;
	return rx_word;
}


/* 一次传输完整帧（由多个 32bit 设备字组成）。 */
static uint8_t ADS131A04_TransferWords(uint32_t *tx_words, uint32_t *rx_words, uint16_t word_count)
{
	ADS131A04_CS_L;
	if (HAL_SPI_TransmitReceive(&hspi2, (uint8_t *)tx_words, (uint8_t *)rx_words, word_count, ADS131A04_SPI_TIMEOUT_MS) != HAL_OK)
	{
		ADS131A04_CS_H;
		return 0U;
	}
	ADS131A04_CS_H;
	return 1U;
}


/* 将 32bit 字拆成 4 字节，兼容旧版解析流程。 */
static void ADS131A04_UnpackWordToBytes(uint32_t word, uint8_t *dst)
{
	dst[0] = (uint8_t)((word >> 24) & 0xFFU);
	dst[1] = (uint8_t)((word >> 16) & 0xFFU);
	dst[2] = (uint8_t)((word >> 8) & 0xFFU);
	dst[3] = (uint8_t)(word & 0xFFU);
}


void START()
{
    number=0;
		ADS131A04_flag=0;
}
void START2()
{
    number2=0;
		ADS131A04_flag2=0;
}


void ADS131A0X_Init(void)
{
	ADS131A0X_soft_spi();
}

void ADS131A0X_Delay(void)
{
	uint32_t i;
	for (i = 0; i < 1; i++)
		__NOP();
}

unsigned char ADS13_SPI(unsigned char com)
{
	return (ADS131A0X_SendRecive_8Bit(com));
}

uint16_t ADS13_WRITE_CMD(uint16_t command)
{
	uint32_t rx_word = 0;
	uint32_t tx_word = ((uint32_t)command) << 16;


	rx_word = ADS131A04_TransferWord(tx_word);
	return (uint16_t)((rx_word >> 16) & 0xFFFFU);
}

uint16_t ADS13_REG(unsigned char com, unsigned data)
{
	uint16_t temp = 0X0000;
	uint32_t tx_word = ((uint32_t)com << 24) | ((uint32_t)data << 16);

	if ((com & READ_CMD) == READ_CMD) 
	{
		ADS13_WRITE_CMD(com);
		temp = ADS13_WRITE_CMD(ADS131A04_NULL_COMMAND);
	}
	else
	{

		(void)ADS131A04_TransferWord(tx_word);
	}

	return temp;
}

/* 读取单个寄存器，返回原始 16bit 响应值。 */
static uint16_t ADS13_ReadRegRaw(uint8_t reg_addr)
{
	uint16_t cmd = ((uint16_t)(0x20U | reg_addr)) << 8;


	/* 读寄存器固定两拍：先发读命令，再发 NULL 取返回。 */
	(void)ADS13_WRITE_CMD(cmd);
	return ADS13_WRITE_CMD(ADS131A04_NULL_COMMAND);
}

int Dev_ID;
/* 一键采集接口使用的主初始化路径。 */
void ADS13_PowerOnInit(void)
{
	uint16_t RECEIVE = 0X0000; //接收 ADS 返回字
	uint16_t reg_a_sys = 0U;   
	uint16_t reg_d_sys = 0U;   
	uint16_t reg_clk1 = 0U;     
	uint16_t reg_clk2 = 0U;    
	uint16_t reg_adc_ena = 0U;
	uint32_t start_tick = 0U; //起始时间 轮询超时保护

	ADS131A0X_Init();         //SPI初始化
	//delay_ms(20);
	start_tick = HAL_GetTick();

	do
	{
		ADS13_WRITE_CMD(ADS131A04_RESET_COMMAND);  //让芯片回到上电默认状态
		RECEIVE = ADS13_WRITE_CMD(ADS131A04_NULL_COMMAND);
		//printf("receive data is : %X...\n", RECEIVE);
		if (RECEIVE == ADS131A04_READY || RECEIVE == 0xFF02) //判断ADS是否已经就绪
		{
			printf("ADS131A02 is ready!\n  Configuring Registers...\n");
			break;
		}
		//delay_ms(5);
		if ((HAL_GetTick() - start_tick) > ADS131A04_POWERUP_TIMEOUT_MS)
		{
			printf("ADS131A04 init timeout!\r\n");
			return;
		}
	} while (1);

	Dev_ID = RECEIVE & 0x000F;
	ADS13_WRITE_CMD(ADS131A04_UNCLOCK_COMMAND);  //解锁寄存器写保护
	RECEIVE = ADS13_WRITE_CMD(ADS131A04_NULL_COMMAND);

	ADS13_WRITE_CMD(0x2000);
	RECEIVE = ADS13_WRITE_CMD(ADS131A04_NULL_COMMAND);

	ADS13_WRITE_CMD(0x2100);
	RECEIVE = ADS13_WRITE_CMD(ADS131A04_NULL_COMMAND);

	ADS13_REG(WRITE_CMD | A_SYS_CFG, ADS_A_SYS_INT_REF);
	ADS13_REG(WRITE_CMD | D_SYS_CFG, ADS_D_SYS_6WORD_FRAME_NOCRC);
	ADS13_REG(WRITE_CMD | CLK1, ADS_CLK1_DEFAULT);
	ADS13_REG(WRITE_CMD | CLK2, ADS_CLK2_DEFAULT);
	ADS13_REG(WRITE_CMD | ADC_ENA, ADC_ALL_ENABLE);

	reg_a_sys = ADS13_ReadRegRaw(A_SYS_CFG);
	reg_d_sys = ADS13_ReadRegRaw(D_SYS_CFG);
	reg_clk1 = ADS13_ReadRegRaw(CLK1);
	reg_clk2 = ADS13_ReadRegRaw(CLK2);
	reg_adc_ena = ADS13_ReadRegRaw(ADC_ENA);
	printf("ADS REG raw: A_SYS=%04X D_SYS=%04X CLK1=%04X CLK2=%04X ADC_ENA=%04X\r\n",
	       reg_a_sys, reg_d_sys, reg_clk1, reg_clk2, reg_adc_ena); //把刚写入的寄存器回读并打印，确认配置真正生效

	ADS13_WRITE_CMD(ADS131A04_WAKEUP_COMMAND);
	RECEIVE = ADS13_WRITE_CMD(ADS131A04_NULL_COMMAND);  //让器件进入正常工作

}


/* 从 ADC 读取一帧完整 24 字节数据。 */
static void Read_ADS131A0X_BUFFER_DATA(void)
{
	uint8_t i = 0;


	memset(g_ads131a04_rx_words, 0, sizeof(g_ads131a04_rx_words));
	g_ads131a04_last_frame_ok = ADS131A04_TransferWords(g_ads131a04_dummy_words, g_ads131a04_rx_words, ADS131A04_FRAME_WORD_COUNT);
	if (g_ads131a04_last_frame_ok == 0U)
	{
		memset(recBuffer, 0, sizeof(recBuffer));
		return;
	}

	for (i = 0; i < ADS131A04_FRAME_WORD_COUNT; i++)
	{
		ADS131A04_UnpackWordToBytes(g_ads131a04_rx_words[i], &recBuffer[i * 4U]);
	}
}


/* 读取一次 4 通道数据并换算成电压值。 */
unsigned long Read_ADS131A0X_Value(float ADS[])
{
	union
	{
		unsigned long voltage;
		struct
		{
			unsigned char LSB;
			unsigned char NSB;
			unsigned char MSB;
			unsigned char d;
		} byte;
	} volt0, volt1, volt2, volt3;


	while (READ_ADS131A04_DRDY); // 等待转换完成

	Read_ADS131A0X_BUFFER_DATA();
	if (g_ads131a04_last_frame_ok == 0U)
	{
		return 0UL;
	}

	//ADS131A04_DebugPrintRawFrame();

	volt0.byte.MSB = recBuffer[4];
	volt0.byte.NSB = recBuffer[5];
	volt0.byte.LSB = recBuffer[6];
	volt0.byte.d = recBuffer[7];

	volt1.byte.MSB = recBuffer[8];
	volt1.byte.NSB = recBuffer[9];
	volt1.byte.LSB = recBuffer[10];
	volt1.byte.d = recBuffer[11];

	volt2.byte.MSB = recBuffer[12];
	volt2.byte.NSB = recBuffer[13];
	volt2.byte.LSB = recBuffer[14];
	volt2.byte.d = recBuffer[15];

	volt3.byte.MSB = recBuffer[16];
	volt3.byte.NSB = recBuffer[17];
	volt3.byte.LSB = recBuffer[18];
	volt3.byte.d = recBuffer[19];

	ADS[0] = (float)DataFormatting(volt0.voltage,  3.139f , 1);                       //  2.5f * 2.0f
	ADS[1] = (float)DataFormatting(volt1.voltage,  3.139f , 1);                       //  2.5f * 2.0f
	ADS[2] = (float)DataFormatting(volt2.voltage,  3.139f , 1) * 465.95f / 473.20f;   //  2.5f * 2.0f
	ADS[3] = (float)DataFormatting(volt3.voltage,  3.139f , 1);                       //  2.5f * 2.0f
	return 1UL;
}

/* TIM4 中断回调：DRDY 就绪后每个节拍采 1 点。 */
void ADS131A04_TIM4_Callback(void)
{
	if (g_ads131a04_collect_ctx.busy == 0U) //没有采集任务就直接退出
	{
		return;
	}


	if ((g_ads131a04_collect_ctx.target_buffer == NULL) ||
	    (g_ads131a04_collect_ctx.target_count == 0U) ||
	    (g_ads131a04_collect_ctx.target_channel > 3U))     //任务参数自检（防呆）
	{
		g_ads131a04_collect_ctx.error = 1U;
		g_ads131a04_collect_ctx.busy = 0U;
		HAL_TIM_Base_Stop_IT(&htim4);
		return;
	}


	if (READ_ADS131A04_DRDY != 0U) //DRDY 未就绪就跳过本次 tick
	{
		return;
	}

	if (Read_ADS131A0X_Value(ADS131A04_Buf) == 0UL)
	{
		g_ads131a04_collect_ctx.error = 1U;
		g_ads131a04_collect_ctx.busy = 0U;
		HAL_TIM_Base_Stop_IT(&htim4);
		return;
	}

	g_ads131a04_collect_ctx.target_buffer[g_ads131a04_collect_ctx.current_index] =
		ADS131A04_Buf[g_ads131a04_collect_ctx.target_channel];  //存数据
	g_ads131a04_collect_ctx.current_index++;                  //准备下一个点

	if (g_ads131a04_collect_ctx.current_index >= g_ads131a04_collect_ctx.target_count) //循环
	{
		g_ads131a04_collect_ctx.done = 1U;
		g_ads131a04_collect_ctx.busy = 0U;
		HAL_TIM_Base_Stop_IT(&htim4);
	}
}


/* 阻塞采集接口：采满 sample_count 点写入调用方缓冲区。 */
ADS_res ADS131A04_CollectChannelArray(uint8_t channel, float *buffer, uint16_t sample_count)
{
	uint32_t start_tick = 0U;


	if ((buffer == NULL) || (sample_count == 0U) || (channel > 3U)) 
	{
		return ADS_ERROR;
	}

	if (g_ads131a04_collect_ctx.busy != 0U) //如过不空闲
	{
		return ADS_ERROR;
	}
		
	memset(buffer, 0, sizeof(float) * sample_count);
//	g_ads131a04_debug_frame_print_count = 0U; //调试
	g_ads131a04_collect_ctx.target_buffer = buffer;
	g_ads131a04_collect_ctx.target_channel = channel;
	g_ads131a04_collect_ctx.target_count = sample_count;
	g_ads131a04_collect_ctx.current_index = 0U;
	g_ads131a04_collect_ctx.done = 0U;
	g_ads131a04_collect_ctx.error = 0U;
	g_ads131a04_collect_ctx.busy = 1U;     //不空闲开始工作

	__HAL_TIM_SET_COUNTER(&htim4, 0U);
	__HAL_TIM_CLEAR_FLAG(&htim4, TIM_FLAG_UPDATE);
	if (HAL_TIM_Base_Start_IT(&htim4) != HAL_OK) //定时器开启
	{
		g_ads131a04_collect_ctx.busy = 0U;
		g_ads131a04_collect_ctx.error = 1U;
		return ADS_ERROR;
	}
	start_tick = HAL_GetTick();
	while ((g_ads131a04_collect_ctx.done == 0U) && (g_ads131a04_collect_ctx.error == 0U)) //等待完成 TIM4中断回调
	{
		if ((HAL_GetTick() - start_tick) > ADS131A04_COLLECT_TIMEOUT_MS)
		{
			g_ads131a04_collect_ctx.error = 1U;
			break;
		}
	}

	HAL_TIM_Base_Stop_IT(&htim4);
	__HAL_TIM_CLEAR_FLAG(&htim4, TIM_FLAG_UPDATE);
	g_ads131a04_collect_ctx.busy = 0U;              //采集完成，空闲

	if ((g_ads131a04_collect_ctx.error != 0U) || (g_ads131a04_collect_ctx.done == 0U))
	{
		return ADS_ERROR;
	}

	return ADS_OK;
}


/* 阻塞采集 + 打印接口：采满后按固定格式逐点打印。 */
ADS_res ADS131A04_CollectChannelArrayAndPrint(uint8_t channel, float *buffer, uint16_t sample_count)
{
	uint16_t i = 0U;
	ADS_res result;


	result = ADS131A04_CollectChannelArray(channel, buffer, sample_count);
	if (result != ADS_OK)
	{
		return ADS_ERROR;
	}

	for (i = 0U; i < sample_count; i++)
	{
		printf("%.6f\r\n", (double)buffer[i]);
	}

	return ADS_OK;
}

/* 无窗 FFT 主频计算：跳过直流，从最大幅值 bin 换算为 Hz */
float ADS131A04_CalcDominantFreqHz(const float *samples, uint16_t sample_count)
{
    uint16_t i = 0U;
    uint16_t max_bin = 1U;
    float max_mag = 0.0f;
    arm_status fft_status = ARM_MATH_ARGUMENT_ERROR;

    if ((samples == NULL) || (sample_count != ADS_COUNT))
    {
        return 0.0f;
    }

    for (i = 0U; i < ADS_COUNT; i++)
    {
        g_ads131a04_fft_in[i * 2U] = samples[i];
        g_ads131a04_fft_in[i * 2U + 1U] = 0.0f;
    }

    fft_status = arm_cfft_radix4_init_f32(&g_ads131a04_fft_inst, ADS_COUNT, 0U, 1U);
    if (fft_status != ARM_MATH_SUCCESS)
    {
        return 0.0f;
    }

    arm_cfft_radix4_f32(&g_ads131a04_fft_inst, g_ads131a04_fft_in);
    arm_cmplx_mag_f32(g_ads131a04_fft_in, g_ads131a04_fft_mag, ADS_COUNT / 2U);

    for (i = 1U; i < (ADS_COUNT / 2U); i++)
    {
        if (g_ads131a04_fft_mag[i] > max_mag)
        {
            max_mag = g_ads131a04_fft_mag[i];
            max_bin = i;
        }
    }

    return ((float)max_bin * ADS_FFT_BIN_HZ);
}
void swap(float *a, float *b)
{
	float c;
	c = *a;
	*a = *b;
	*b = c;
}
float GetAverage(float *dat, uint16_t leng)
{
	float Average = 0;
	uint16_t i, j;

	for (i = 0; i < leng; i++)
	{
		for (j = i + 1; j < leng; j++)
		{
			if (dat[i] > dat[j])
			{
				swap(&dat[i], &dat[j]);
			}
		}
	}

	Average = dat[leng / 2];

	return Average;
}


/* 将 24bit 二补码转换为电压。 */
double DataFormatting(uint32_t Data, double Vref, uint8_t PGA)
{

	double ReadVoltage;
	if (Data & 0x00800000)
	{
		Data = (~Data) & 0x00FFFFFF;
		ReadVoltage = -(((double)Data) / 8388607) * ((Vref) / ((double)PGA));
	}
	else
		ReadVoltage = (((double)Data) / 8388607) * ((Vref) / ((double)PGA));

	return (ReadVoltage);
}


