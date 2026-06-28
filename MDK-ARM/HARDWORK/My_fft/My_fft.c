#include "My_fft.h"
#include "MY_IQ_FFT.h"
#include "MY_IQ.h"
#include "adc.h"
#include "AD9959.h"
#include "arm_math.h"
#include "arm_const_structs.h"
#include "usart.h"
#include "si5351.h"
#include <stdio.h>
#include <string.h>

/* FFT 高频数据专用段：
 * .dtcm_fast 位于 DTCM（0x20000000），CPU 访问延迟更低，适合纯运算、非 DMA 的大数组。 */
#define DTCM_FAST_ATTR  __attribute__((section(".dtcm_fast"), aligned(32)))

arm_cfft_radix4_instance_f32 scfft;
static arm_cfft_radix4_instance_f32 adc1_wave_fft;
static uint8_t adc1_wave_fft_inited = 0;

/* 该缓冲区用于波形页“每通道独立 FFT 分析”。
 * 和 data_ADC1/data_ADC2 分开，避免与其他 FFT 流程互相覆盖。 */
DTCM_FAST_ATTR static float wave_fft_buffer[ADCDataLength * 2];

#define WINDOW_SIZE 7 // 奇数窗口

float data_ADC1[ADCDataLength*2];                 //存放复数 (有实部和虚部)
/* 频谱幅值数组在主峰检测中会被频繁遍历，放 DTCM 可降低遍历延时。 */
DTCM_FAST_ATTR float Fre_data_ADC1[ADCDataLength/2];             //半边频谱幅值
float Fre_Sam = 1024000;                       			//单片机的初始采集频率
volatile uint8_t ADC_Sign = 0;                        //标志位 0未完成 1采集完成

//ADC2
float data_ADC2[ADCDataLength*2];                 //存放复数 (有实部和虚部)
DTCM_FAST_ATTR float Fre_data_ADC2[ADCDataLength/2];             //半边频谱幅值
uint16_t index_MAX_ADC2;                         //频谱图最幅值对应的频谱的系敿


uint8_t detectLocalPeaks_ADC1(PeakInfo *peaks, float max , float threshold ,uint8_t Count);


void My_fft__radix4_init(void)
{
  arm_cfft_radix4_init_f32(&scfft,ADCDataLength,0,1);//初始化一个单精度浮点型的基4快速傅里叶变换（FFT）结构体 scfft
}

static void MY_InitADC1WaveFFT(void)
{
  if (adc1_wave_fft_inited == 0)
  {
    // 波形页固定分析 4096 点 ADC1 数据，这里只初始化一次 FFT 实例。
    arm_cfft_radix4_init_f32(&adc1_wave_fft, ADCDataLength, 0, 1);
    adc1_wave_fft_inited = 1;
  }
}

/* USER CODE BEGIN 1 */
///////////////////////////////////////////时域范围///////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////
// 将所有AD数据转换成电压数据
uint32_t i=0;
uint32_t j=0;

double a1=0,a2=0,v1=0,v2=0;


//获取ADC原始值
///////////////////////////// 
/////////////////////////////
void MY_Get_Vol_double_ADC()
{
	HAL_StatusTypeDef adc_start_status;
	uint32_t wait_tick_start;
	uint16_t raw_adc1_min = 0xFFFFu;
	uint16_t raw_adc1_max = 0u;
	uint16_t raw_adc2_min = 0xFFFFu;
	uint16_t raw_adc2_max = 0u;

	/* 每次采样前清标志，避免上一轮状态残留。 */
	ADC_Sign = 0;

	/* 双 ADC 同步 DMA：长度单位是 32bit word，每个 word 同时包含 ADC1+ADC2。 */
	adc_start_status = HAL_ADCEx_MultiModeStart_DMA(&hadc1, ADCData_double, ADCDataLength);
	if (adc_start_status != HAL_OK)
	{
		printf("ADC DMA start failed:%d\r\n", (int)adc_start_status);
		return;
	}

	/* 等待 DMA 完成回调，加入超时保护，防止异常时卡死在 while(1)。 */
	wait_tick_start = HAL_GetTick();
	while (ADC_Sign != 2u) /* 2 来自 HAL_ADC_ConvCpltCallback */
	{
		if ((HAL_GetTick() - wait_tick_start) > 100u)
		{
			printf("ADC DMA wait timeout, sign=%u\r\n", (unsigned int)ADC_Sign);
			(void)HAL_ADCEx_MultiModeStop_DMA(&hadc1);
			return;
		}
	}
	ADC_Sign = 0;

	for(i=0;i<ADCDataLength;i++)
	{
		uint16_t raw_adc1 = (uint16_t)(ADCData_double[i] & 0x0000ffffu);
		uint16_t raw_adc2 = (uint16_t)((ADCData_double[i] >> 16) & 0x0000ffffu);

		if (raw_adc1 < raw_adc1_min) raw_adc1_min = raw_adc1;
		if (raw_adc1 > raw_adc1_max) raw_adc1_max = raw_adc1;
		if (raw_adc2 < raw_adc2_min) raw_adc2_min = raw_adc2;
		if (raw_adc2 > raw_adc2_max) raw_adc2_max = raw_adc2;

		VOL_ADC1[i]=(float)raw_adc1 / 65535 * BaseVol; 
		VOL_ADC2[i]=(float)raw_adc2 / 65535 * BaseVol;   //直流
	}

	for(i=0;i<4096;i++)
	{
		a1=a1+VOL_ADC1[i];
		a2=a2+VOL_ADC2[i];
	}
	v1=a1/4096.0;            //直流分量
	v2=a2/4096.0;
	for(i=0;i<4096;i++)
	{
		VOL_ADC1[i]=VOL_ADC1[i]-v1;    //去直流之后
		VOL_ADC2[i]=VOL_ADC2[i]-v2;
	}
	a1=0;
	a2=0;
	v1=0;
	v2=0;
}

//设定的期望采样率
float MY_GetSamplingFrequency(void) 
{
  /* 本函数已按“纯理论采样率法”回退：
   * Fs = SI5351 CLK0 实际设置频率 / TIM3 分频系数。
   * 不再使用 DWT 实测采样率，目的是优先保证显示稳定性和可复现性。 */
  if (clk_freq[SI5351_CLK0] != 0ULL)
  {
    // 实际硬件连接是：SI5351 CLK0 -> TIM3_CH1(PB4) -> TIM3 更新事件 -> ADC 触发。
    // 所以 ADC 的真实采样率必须从 CLK0 的输出频率推导，而不是 CLK1。
    const float clk0_hz = (float)(clk_freq[SI5351_CLK0] / SI5351_FREQ_MULT);
    const float timer_divider = (float)((htim3.Init.Prescaler + 1U) * (htim3.Init.Period + 1U));

    if (timer_divider > 0.0f)
    {
      Fre_Sam = clk0_hz / timer_divider;
    }
  }
	
  return Fre_Sam;
}

void MY_AnalyzeADC1Wave(float *vpp, float *freq_hz)
{
  float local_max = VOL_ADC1[0];
  float local_min = VOL_ADC1[0];
  float max_mag = 0.0f;
  uint16_t max_index = 0;
  float peak_delta = 0.0f;
  const float sampling_frequency = MY_GetSamplingFrequency();

  MY_InitADC1WaveFFT();

  for (uint16_t index = 0; index < ADCDataLength; index++)
  {
    const float sample = VOL_ADC1[index];
//    const float window_phase = (2.0f * PI * (float)index) / (float)(ADCDataLength - 1U); //窗相位
//    const float hann_window = 0.5f - 0.5f * arm_cos_f32(window_phase);                   //汉宁窗

    if (sample > local_max)
    {
      local_max = sample;
    }
    if (sample < local_min)
    {
      local_min = sample;
    }

    // 先乘 Hann 窗，再送入 FFT。
    // 这样做可以减轻频谱泄漏，让 1000Hz 这种不正好落在整数 bin 上的信号更容易被精确估计。
    wave_fft_buffer[index * 2] = sample; // * hann_window;
    wave_fft_buffer[index * 2 + 1] = 0.0f;
  }

  arm_cfft_radix4_f32(&adc1_wave_fft, wave_fft_buffer);
  arm_cmplx_mag_f32(wave_fft_buffer, Fre_data_ADC1, ADCDataLength / 2);

  // 跳过直流分量，从第 1 个 bin 开始寻找主峰。
  for (uint16_t index = 1; index < ADCDataLength / 2; index++)
  {
    if (Fre_data_ADC1[index] > max_mag)
    {
      max_mag = Fre_data_ADC1[index];
      max_index = index;
    }
  }

  if ((max_index > 1U) && (max_index < ((ADCDataLength / 2U) - 1U)))
  {
    const float left_mag = Fre_data_ADC1[max_index - 1U];
    const float center_mag = Fre_data_ADC1[max_index];
    const float right_mag = Fre_data_ADC1[max_index + 1U];
    const float denominator = left_mag - (2.0f * center_mag) + right_mag;

    if ((denominator > 1e-12f) || (denominator < -1e-12f))
    {
      // 使用三点抛物线插值，把“整数 bin 位置”修正到“子 bin 位置”。
      peak_delta = 0.5f * (left_mag - right_mag) / denominator;

      if (peak_delta > 0.5f)
      {
        peak_delta = 0.5f;
      }
      else if (peak_delta < -0.5f)
      {
        peak_delta = -0.5f;
      }
    }
  }

  if (vpp != NULL)
  {
    *vpp = local_max - local_min;
  }

  if (freq_hz != NULL)
  {
    *freq_hz = (((float)max_index + peak_delta) * sampling_frequency) / (float)ADCDataLength;
  }
}

void MY_AnalyzeADC2Wave(float *vpp, float *freq_hz)
{
  float local_max = VOL_ADC2[0];
  float local_min = VOL_ADC2[0];
  float max_mag = 0.0f;
  uint16_t max_index = 0;
  float peak_delta = 0.0f;
  const float sampling_frequency = MY_GetSamplingFrequency();

  MY_InitADC1WaveFFT();

  for (uint16_t index = 0; index < ADCDataLength; index++)
  {
    const float sample = VOL_ADC2[index];
//    const float window_phase = (2.0f * PI * (float)index) / (float)(ADCDataLength - 1U);
//    const float hann_window = 0.5f - 0.5f * arm_cos_f32(window_phase);

    if (sample > local_max)
    {
      local_max = sample;
    }
    if (sample < local_min)
    {
      local_min = sample;
    }

    // 先乘 Hann 窗，再送入 FFT。
    // 这样做可以减轻频谱泄漏，让 1000Hz 这种不正好落在整数 bin 上的信号更容易被精确估计。
    wave_fft_buffer[index * 2] = sample; // * hann_window;
    wave_fft_buffer[index * 2 + 1] = 0.0f;
  }

  arm_cfft_radix4_f32(&adc1_wave_fft, wave_fft_buffer);
  arm_cmplx_mag_f32(wave_fft_buffer, Fre_data_ADC2, ADCDataLength / 2);

  // 跳过直流分量，从第 1 个 bin 开始寻找主峰。
  for (uint16_t index = 1; index < ADCDataLength / 2; index++)
  {
    if (Fre_data_ADC2[index] > max_mag)
    {
      max_mag = Fre_data_ADC2[index];
      max_index = index;
    }
  }

  if ((max_index > 1U) && (max_index < ((ADCDataLength / 2U) - 1U)))
  {
    const float left_mag = Fre_data_ADC2[max_index - 1U];
    const float center_mag = Fre_data_ADC2[max_index];
    const float right_mag = Fre_data_ADC2[max_index + 1U];
    const float denominator = left_mag - (2.0f * center_mag) + right_mag;

    if ((denominator > 1e-12f) || (denominator < -1e-12f))
    {
      // 使用三点抛物线插值，把“整数 bin 位置”修正到“子 bin 位置”。
      peak_delta = 0.5f * (left_mag - right_mag) / denominator;

      if (peak_delta > 0.5f)
      {
        peak_delta = 0.5f;
      }
      else if (peak_delta < -0.5f)
      {
        peak_delta = -0.5f;
      }
    }
  }

  if (vpp != NULL)
  {
    *vpp = local_max - local_min;
  }

  if (freq_hz != NULL)
  {
    *freq_hz = (((float)max_index + peak_delta) * sampling_frequency) / (float)ADCDataLength;
  }
}

void Get_IQ_Plural_in()
{

		//实部填充			
		 for(i=0;i<4096;i++)
		{		
			IQ_Plural_in[i*2]=VOL_ADC1[i];				
		}
		//虚部填充
		for(i=0;i<4096;i++)
		{		
			j=i*2+1;
			IQ_Plural_in[j]=VOL_ADC2[i];
		}
		
}

//DMA 采集完成回调函数  (要用记得配置)

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{	
	if(hadc->Instance==ADC1)
	{
		ADC_Sign = 2;//采集完成标志
	}

}

//ADC半传输回调函数
//adc端口
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
	if(hadc->Instance==ADC1)
	{
		ADC_Sign = 1;//采集完成标志
	}
}

//////////////////////////////////////////////FFT//////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////////////

//获取原始信号FFT函数
void ADC12_FFT_Process(void)
{
	int i,j;	
		for(i=0;i<4096;i++)	
	{
		data_ADC1[i*2]=VOL_ADC1[i];
		data_ADC2[i*2]=VOL_ADC2[i];
		data_ADC1[i*2+1]=0;
		data_ADC2[i*2+1]=0;
	}	
		
		arm_cfft_radix4_instance_f32 scfft1;
		arm_cfft_radix4_instance_f32 scfft2;

		arm_cfft_radix4_init_f32 (&scfft1,4096,0,1);
		arm_cfft_radix4_init_f32 (&scfft2,4096,0,1);
	
		arm_cfft_radix4_f32(&scfft1, data_ADC1);
		arm_cfft_radix4_f32(&scfft2, data_ADC2);
		arm_cmplx_mag_f32(data_ADC1,adc1_fft_out,400);	
		arm_cmplx_mag_f32(data_ADC2,adc2_fft_out,400);
		
}

//获取正常IQ信号模值及相角FFT函数
void IQ_Mod_ang_FFT_Process(void)
{
	int i,j;
	
		for(i=0;i<4096;i++)	
	{
		data_ADC1[i*2]=IQ_Module_Value[i]; //IQ模值
		data_ADC1[i*2+1] = 0;
		data_ADC2[i*2]=IQ_Phase_angle[i];  //IQ相角未加圈
		data_ADC2[i*2+1] = 0;
	}	
		
	
		arm_cfft_radix4_instance_f32 scfft1;
		arm_cfft_radix4_instance_f32 scfft2;


	
		arm_cfft_radix4_init_f32 (&scfft1,4096,0,1);
		arm_cfft_radix4_init_f32 (&scfft2,4096,0,1);
	
		arm_cfft_radix4_f32(&scfft1, data_ADC1);
		arm_cfft_radix4_f32(&scfft2, data_ADC2);
		arm_cmplx_mag_f32(data_ADC1,mod_fft_out,350);	
		arm_cmplx_mag_f32(data_ADC2,ang_fft_out,350);
		
}

//获取正常IQ信号模值FFT函数
void IQ_Mod_FFT_Process(void)
{
	int i,j;
	
		for(i=0;i<4096;i++)	
	{
		data_ADC1[i*2]=IQ_Module_Value[i];
	}	
		
		for(i=0;i<4096;i++)	
	{
		j=i*2+1;
		data_ADC1[j]=0;
	}		
	
		arm_cfft_radix4_instance_f32 scfft1;
		arm_cfft_radix4_init_f32 (&scfft1,4096,0,1);
	
		arm_cfft_radix4_f32(&scfft1, data_ADC1);
		arm_cmplx_mag_f32(data_ADC1,mod_fft_out,1024);	
		
}

//获取IQ信号相角FFT函数
void IQ_ang_FFT_Process(void)
{
	int i,j;
	
		for(i=0;i<4096;i++)	
	{
		data_ADC1[i*2]=IQ_Phase_angle[i];
	}	
		
		for(i=0;i<4096;i++)	
	{
		j=i*2+1;
		data_ADC1[j]=0;
	}		
	
		arm_cfft_radix4_instance_f32 scfft1;

		arm_cfft_radix4_init_f32 (&scfft1,4096,0,1);
	
		arm_cfft_radix4_f32(&scfft1, data_ADC1);
		arm_cmplx_mag_f32(data_ADC1,ang_fft_out,350);	
		
}
//获取IQ信号相角加圈FFT函数
void IQ_ang_Quan_FFT_Process(void)
{
	int i,j;
	
		for(i=0;i<4096;i++)	
	{
		data_ADC1[i*2]=IQ_Phase_angle_Quan[i];
	}	
		
		for(i=0;i<4096;i++)	
	{
		j=i*2+1;
		data_ADC1[j]=0;
	}		
	
		arm_cfft_radix4_instance_f32 scfft1;

		arm_cfft_radix4_init_f32 (&scfft1,4096,0,1);
	
		arm_cfft_radix4_f32(&scfft1, data_ADC1);
		arm_cmplx_mag_f32(data_ADC1,ang_quan_fft_out,512);	
		
}

//原始信号频谱查找最大值位置
uint16_t find_adc1_fft_out_Fre()
{
	uint16_t i,sorted;
	float max=0;
      for(i=1;i<400;i++)
		{
       if(adc1_fft_out[i]>max)
			 {
				 max=adc1_fft_out[i];
				 sorted=i;
			 }
		}
		return sorted;	
}

//原始信号频谱查找大于阈值的个数
uint16_t find_adc1_fft_out_count()
{
	uint16_t i;
	uint16_t count;
		for(i=1;i<350;i++)	
		{
			if(adc1_fft_out[i]>20)
			{
				count=count+1;
			}
		}
		return count;
}

//原始信号模值频谱查找最大值
float find_mod_fft_out_max()
{
	uint16_t i;
	float max=0;
      for(i=1;i<350;i++)
		{
       if(mod_fft_out[i]>max)
			 {
				 max=mod_fft_out[i];
			 }
		}
		return max;	
}

//原始信号模值频谱查找最大值位置
int find_mod_fft_out_max_sorted()
{
	int i,sorted;
	float max=0;
      for(i=1;i<350;i++)
		{
       if(mod_fft_out[i]>max)
			 {
				 max=mod_fft_out[i];
				 sorted=i;
			 }

		}
		return sorted;	
}

//获取模值的直流分量
float get_mod_fft_out_0()
{
	float mod_fft_out_0=0;
	mod_fft_out_0=mod_fft_out[0];
		
	return mod_fft_out_0;
}

//获取正弦判别值
float get_sin_jud_value()
{
	float sin_jud_value=0;
	uint16_t i=0,sorted=0;
	float max=0;
      for(i=1;i<350;i++)
			{
				 if(mod_fft_out[i]>max)
				 {
					 max=mod_fft_out[i];
					 sorted=i;
				 }
			}
sin_jud_value=mod_fft_out[sorted]*mod_fft_out[sorted]/mod_fft_out[sorted*3]/
								mod_fft_out[sorted*5]/mod_fft_out[sorted*7];
	
return sin_jud_value;

}


//////////////////////////////////////////AM//////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////
// 获取符合AM信号特征的三个频率（返回1成功，0失败）



//==========================================================================================================
// 冒泡排序函数（升序）显示用到了
void bubble_sort(uint16_t arr[], int size)
{
  for (int i = 0; i < size - 1; i++)
  {
    for (int j = 0; j < size - i - 1; j++)
    {
      if (arr[j] > arr[j + 1])
      {
        uint16_t temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
      }
    }
  }
}

// 中值滤波函数
void median_filter(uint32_t input[], uint16_t output[], int data_len)
{
  int half_win = WINDOW_SIZE / 2; // 窗口半宽（如5→2）

  for (int i = 0; i < data_len; i++)
  {
    uint16_t window[WINDOW_SIZE];
    int valid_count = 0;

    // 填充窗口（处理边界）
    for (int j = -half_win; j <= half_win; j++)
    {
      int index = i + j;
      if (index < 0)
        index = 0;
      else if (index >= data_len)
        index = data_len - 1;
      window[valid_count++] = (input[index] & 0x0000ffff);
    }

    // 排序并取中值
    bubble_sort(window, WINDOW_SIZE);
    output[i] = window[half_win];
  }
}


