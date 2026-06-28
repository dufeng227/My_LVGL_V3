#include "MY_IQ_FFT.h"
#include "main.h"

/* 内存段放置说明（与 scatter 文件配合）：
 * 1) .dma_buffer : 放到 0x24000000 起始的 64KB 非缓存 DMA 区，避免 DCache 一致性问题。
 * 2) .dtcm_fast  : 放到 0x20000000 DTCM，给 CPU 高频读写的算法数组提速（DTCM 不走 AXI 总线）。
 *
 * 下面的属性只影响变量放置地址，不改变原有算法流程和接口。 */
#define DMA_BUFFER_ATTR __attribute__((section(".dma_buffer"), aligned(32)))
#define DTCM_FAST_ATTR  __attribute__((section(".dtcm_fast"), aligned(32)))

//ADC
/* 双 ADC 同步模式下，一个 32bit 数据点 = ADC1(低16位) + ADC2(高16位)。
 * 该数组由 DMA 直接写入，必须放到非缓存区，避免出现“DMA 已更新但 CPU 读到旧值”的问题。 */
DMA_BUFFER_ATTR uint32_t ADCData_double[ADCDataLength];      // 定义同步采集数据存放数组
uint16_t adc1[ADCDataLength];
uint16_t adc2[ADCDataLength];
float amp[ADCDataLength];                    //幅值
/* 时域电压数组被 FFT 和界面高频访问，迁移到 DTCM 以减少总线竞争、提升实时性。 */
DTCM_FAST_ATTR float VOL_ADC1[ADCDataLength];                    //时域电压值 
DTCM_FAST_ATTR float VOL_ADC2[ADCDataLength];                    //时域电压值 

//IQ
float IQ_Plural_in[8192];//IQ信号复数填充数组
float IQ_Module_Value[4096];//IQ信号模值数组
float IQ_Phase_angle[4096];//正常IQ信号相角未加圈
float IQ_Phase_angle_Quan[4096];//正常IQ信号相角加圈
int   Quan;//正常IQ信号圈数
float IQ_Ph;								//频率偏差

//FFT
float adc1_fft_out[400];//ADC1FFT输出信号
float adc2_fft_out[400];//ADC2FFT输出信号	
float mod_fft_out[1024];//模值FFT输出信号	
float ang_fft_out[350];	//相角FFT输出信号
float ang_quan_fft_out[512];//正常信号相角加圈FFT输出信号
float PSK_Quan_FFT[350];//PSK信号原始相角FFT输出函数
float PSK_ang_FFT[350];	//PSK信号加圈相角FFT输出函数
float QPSK_ang_FFT[350];


//扫频参数
uint32_t AD9959_SAO_MAX = 130000000;       //扫频最大频率
uint32_t AD9959_SAO_MIM = 110000000;       //扫频最小频率
// 扫频时间参数
uint8_t Sao_time = 1;
// 扫频计数
//uint32_t Sao_count2;	 // TIM2
uint32_t Sao_count7;   // TIM7
//uint16_t Fre_flag2;		 // TIM2
/* TIM7 扫频触发标志（计数型）：
 * TIM7 每到一次时间阈值，就把这个计数 +1；
 * UI 任务读取后会“按计数逐步执行扫频”，避免丢步。 */
volatile uint16_t Fre_flag7; // TIM7
int Swe_flag = 0;      

//S11
float Sao_A0[203];
float S11_Quan;

float S11_ZC_A[203];			// S11测量采样A
float S11_ZC_B[203];			// S11测量采样B
float S11_Plural_in[406];		// S11测量采样复数数组
float S11_Module_Value[203];	// S11测量采样幅值模值
float S11_Module_Value_dB[203]; // S11测量采样dB模值
float S11_ang_Value[203];		// S11测量采样相角数组

float S11_JZ_OPEN_A[203];				// S11开路校准采样A
float S11_JZ_OPEN_B[203];				// S11开路校准采样B
float S11_JZ_OPEN_Plural_in[406];		// S11开路校准复数数组
float S11_JZ_OPEN_Module_Value[203];	// S11开路校准幅值模值
float S11_JZ_OPEN_Module_Value_dB[203]; // S11开路校准幅值DB
float S11_JZ_OPEN_ang_Value[203];		// S11开路校准相角数组

float S11_JZ_SHORT_A[203];				 // S11短路校准采样A
float S11_JZ_SHORT_B[203];				 // S11短路校准采样B
float S11_JZ_SHORT_Plural_in[406];		 // S11短路校准复数数组
float S11_JZ_SHORT_Module_Value[203];	 // S11短路校准幅值模值
float S11_JZ_SHORT_Module_Value_dB[203]; // S11短路校准幅值DB
float S11_JZ_SHORT_ang_Value[203];		 // S11短路校准相角数组

float S11_JZ_LOAD_A[203];				// S11 50欧校准采样A
float S11_JZ_LOAD_B[203];				// S11 50欧校准采样B
float S11_JZ_LOAD_Plural_in[406];		// S11 50欧校准复数数组
float S11_JZ_LOAD_Module_Value[203];	// S11 50欧校准幅值模值
float S11_JZ_LOAD_Module_Value_dB[203]; // S11 50欧校准幅值DB
float S11_JZ_LOAD_ang_Value[203];		// S11 50欧校准相角数组

//S21
float S21_ZC_A[203];			// S21测量采样A
float S21_ZC_B[203];			// S21测量采样B
float S21_Plural_in[406];		// S21测量采样复数数组
float S21_Module_Value[203];	// S21测量采样幅值模值
float S21_Module_Value_dB[203]; // S21测量采样dB模值
float S21_ang_Value[203];		// S21测量采样相角数组
float S21_ang_Value_Quan[203];	// S21测量采样相角加圈数组

float S21_JZ_THROUGH_A[203];			  // S21直通校准采样A
float S21_JZ_THROUGH_B[203];			  // S21直通校准采样B
float S21_JZ_THROUGH_Plural_in[406];	  // S21直通校准采样复数数组
float S21_JZ_THROUGH_Module_Value[203];	  // S21直通校准采样幅值模值
float S21_JZ_THROUGH_ang_Value[203];	  // S21直通校准采样相角数组
float S21_JZ_THROUGH_ang_Value_Quan[203]; // S21直通校准采样相角数组

float S21_JZ1_THROUGH_A[203];			   // S21直通校准1采样A
float S21_JZ1_THROUGH_B[203];			   // S21直通校准1采样B
float S21_JZ1_THROUGH_Plural_in[406];	   // S21直通校准1采样复数数组
float S21_JZ1_THROUGH_Module_Value[203];   // S21直通校准1采样幅值模值
float S21_JZ1_THROUGH_ang_Value[203];	   // S21直通校准1采样相角数组
float S21_JZ1_THROUGH_ang_Value_Quan[203]; // S21直通校准1采样相角数组

float S21_JZ1_ZC_Module_Value[203];	   // 正常与校准
float S21_JZ1_ZC_Module_Value_dB[203]; // 正常与校准2的dB

uint32_t SI_Fre_0;	// 5351频率0
uint32_t SI_Fre_1;	// 5351频率1
uint32_t SI_Fre_2; // 5351频率2



uint32_t AD_Fre_0 = 25000000; // 9959频率0
uint32_t AD_Fre_1 = 24900000; // 9959频率1
uint32_t AD_Fre_2 = 24900000; // 9959频率2
uint32_t AD_Fre_3 = 24900000; // 9959频率3

uint32_t AD_Val_0;            // 9959幅值
uint32_t AD_Val_1;
uint32_t AD_Val_2;
uint32_t AD_Val_3;

uint32_t AD_Ang_0;            // 9959相位
uint32_t AD_Ang_1;
uint32_t AD_Ang_2;
uint32_t AD_Ang_3;

uint8_t PE_0;                 /* PE43703 衰减控制值，范围通常 0~127，当前在用 */


