#ifndef __MY_IQ_FFT_H
#define __MY_IQ_FFT_H
#include <math.h>
#include <string.h>
#include "arm_math.h"
#include <stdio.h>
#include <stdarg.h>
#include "arm_const_structs.h"

#define ADCDataLength 4096
//#define lg10    2.30258512f
#define BaseVol 3.281f

//ADC
/* 双 ADC 同步模式下，每个 32bit word 同时包含：
 * 低 16 位 ADC1，高 16 位 ADC2，因此长度按 ADCDataLength 即可。 */
extern uint32_t ADCData_double[ADCDataLength];      // 定义同步采集数据存放数组
extern uint16_t adc1[ADCDataLength];
extern uint16_t adc2[ADCDataLength];
extern float amp[ADCDataLength];                    //幅值
extern float VOL_ADC1[ADCDataLength];               //时域电压值 
extern float VOL_ADC2[ADCDataLength];               //时域电压值 

//IQ
extern float IQ_Plural_in[8192];//IQ信号复数填充数组
extern float IQ_Module_Value[4096];//IQ信号模值数组
extern float IQ_Phase_angle[4096];//正常IQ信号相角
extern float IQ_Phase_angle_Quan[4096];//正常IQ信号相角加圈
extern int   Quan;								//正常IQ信号圈数
extern float IQ_Ph;								//频率偏差

//FFT
extern float adc1_fft_out[400];//ADC1FFT输出信号
extern float adc2_fft_out[400];//ADC2FFT输出信号	
extern float mod_fft_out[1024];//模值FFT输出信号	
extern float ang_fft_out[350];//相角FFT输出信号
extern float ang_quan_fft_out[512];//正常信号相角加圈FFT输出信号
extern float PSK_Quan_FFT[350];//PSK信号原始相角FFT输出函数
extern float PSK_ang_FFT[350];//PSK信号加圈相角FFT输出函数
extern float QPSK_ang_FFT[350];

//S11
extern float Sao_A0[203];
extern float S11_Quan;

extern float S11_ZC_A[203];//S11测量采样A
extern float S11_ZC_B[203];//S11测量采样B
extern float S11_Plural_in[406];//S11测量采样复数数组
extern float S11_Module_Value[203];//S11测量采样幅值模值
extern float S11_Module_Value_dB[203];//S11测量采样dB模值
extern float S11_ang_Value[203];//S11测量采样相角数组

extern float S11_JZ_OPEN_A[203];//S11开路校准采样A
extern float S11_JZ_OPEN_B[203];//S11开路校准采样B
extern float S11_JZ_OPEN_Plural_in[406];//S11开路校准复数数组
extern float S11_JZ_OPEN_Module_Value[203];//S11开路校准幅值模值
extern float S11_JZ_OPEN_Module_Value_dB[203];//S11开路校准幅值DB
extern float S11_JZ_OPEN_ang_Value[203];//S11开路校准相角数组

extern float S11_JZ_SHORT_A[203];//S11短路校准采样A
extern float S11_JZ_SHORT_B[203];//S11短路校准采样B
extern float S11_JZ_SHORT_Plural_in[406];//S11短路校准复数数组
extern float S11_JZ_SHORT_Module_Value[203];//S11短路校准幅值模值
extern float S11_JZ_SHORT_Module_Value_dB[203];//S11短路校准幅值DB
extern float S11_JZ_SHORT_ang_Value[203];//S11短路校准相角数组

extern float S11_JZ_LOAD_A[203];//S11 50欧校准采样A
extern float S11_JZ_LOAD_B[203];//S11 50欧校准采样B
extern float S11_JZ_LOAD_Plural_in[406];//S11 50欧校准复数数组
extern float S11_JZ_LOAD_Module_Value[203];//S11 50欧校准幅值模值
extern float S11_JZ_LOAD_Module_Value_dB[203];//S11 50欧校准幅值DB
extern float S11_JZ_LOAD_ang_Value[203];//S11 50欧校准相角数组


//S21
extern float S21_ZC_A[203];//S21测量采样A
extern float S21_ZC_B[203];//S21测量采样B
extern float S21_Plural_in[406];//S21测量采样复数数组
extern float S21_Module_Value[203];//S21测量采样幅值模值
extern float S21_Module_Value_dB[203];//S21测量采样dB模值
extern float S21_ang_Value[203];//S21测量采样相角数组
extern float S21_ang_Value_Quan[203];//S21测量采样相角加圈数组

extern float S21_JZ_THROUGH_A[203];//S21直通校准采样A
extern float S21_JZ_THROUGH_B[203];//S21直通校准采样B
extern float S21_JZ_THROUGH_Plural_in[406];//S21直通校准采样复数数组
extern float S21_JZ_THROUGH_Module_Value[203];//S21直通校准采样幅值模值
extern float S21_JZ_THROUGH_ang_Value[203];//S21直通校准采样相角数组
extern float S21_JZ_THROUGH_ang_Value_Quan[203];//S21直通校准采样相角加圈数组

extern float S21_JZ1_THROUGH_A[203];//S21直通校准1采样A
extern float S21_JZ1_THROUGH_B[203];//S21直通校准1采样B
extern float S21_JZ1_THROUGH_Plural_in[406];//S21直通校准1采样复数数组
extern float S21_JZ1_THROUGH_Module_Value[203];//S21直通校准1采样幅值模值
extern float S21_JZ1_THROUGH_ang_Value[203];//S21直通校准1采样相角数组
extern float S21_JZ1_THROUGH_ang_Value_Quan[203];//S21直通校准1采样相角加圈数组

extern float S21_JZ1_ZC_Module_Value[203];//正常与校准
extern float S21_JZ1_ZC_Module_Value_dB[203];//正常与校准2的dB


extern uint32_t SI_Fre_0;  
extern uint32_t SI_Fre_1;
extern uint32_t SI_Fre_2;


extern uint32_t AD_Fre_0;
extern uint32_t AD_Fre_1;
extern uint32_t AD_Fre_2;
extern uint32_t AD_Fre_3;

extern uint32_t AD_Val_0;
extern uint32_t AD_Val_1;
extern uint32_t AD_Val_2;
extern uint32_t AD_Val_3;

extern uint32_t AD_Ang_0;
extern uint32_t AD_Ang_1;
extern uint32_t AD_Ang_2;
extern uint32_t AD_Ang_3;

/* AD9959 扫频边界（单位 Hz）：
 * - SAO_MIM：扫频最小频率
 * - SAO_MAX：扫频最大频率
 * 扫频界面会把它们换算成 kHz 用于输入框边界钳位。 */
extern uint32_t AD9959_SAO_MIM;
extern uint32_t AD9959_SAO_MAX;
// 扫频时间参数
extern uint8_t Sao_time;
// 扫频计数
//extern uint32_t Sao_count2;	  // TIM2
extern uint32_t Sao_count7;   // TIM7
//extern uint16_t Fre_flag2;		     // TIM2
/* TIM7 扫频触发标志（计数型）：
 * 旧逻辑是 0/1 标志位，任务调度慢时会丢步，导致扫频总时长变长。
 * 现在改为“待处理步数计数器”，每次 TIM7 到期就 +1，任务里按数量消费。 */
extern volatile uint16_t Fre_flag7; // TIM7
extern int Swe_flag;

#endif
