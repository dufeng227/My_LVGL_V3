#ifndef MY_FFT_H
#define MY_FFT_H

#include "main.h"
#include "MY_IQ_FFT.h"
#include "tim.h"
#include <math.h>


// 定义存储峰值信息的结构体（频率+幅值）
typedef struct 
{
    float freq;    // 峰值频率
    float mag;     // 峰值幅值
		float phase;
} PeakInfo;



extern float VOL[ADCDataLength];             //时域电压值 
extern float data_ADC1[ADCDataLength*2];                 //存放复数 (有实部和虚部)
extern float Fre_data_ADC1[ADCDataLength/2];             //半边频谱幅值
//extern PeakInfo peaks_FW[5];                        //存储你的FM出来的信号
extern uint16_t ADCData[ADCDataLength]; 

void My_fft__radix4_init(void);
float Set_SamplingFre(float fs);
float Set_SamplingFre_TIM8(float fs);

                           //采集时域信号（含复数）
void ADC12_FFT_Process(void);                               //获取原始信号FFT函数 
void MY_Get_Vol_double_ADC();
void IQ_Mod_ang_FFT_Process(void);                          //获取正常IQ信号模值及相角FFT函数
void IQ_Mod_FFT_Process(void);                              //获取正常IQ信号模值FFT函数	
void IQ_ang_FFT_Process(void);                              //获取IQ信号相角FFT函数

void Obtain_Fre_test(float* Fre);
void Obtain_Fre(float* Fre);                                //获得单一频率
void Obtain_Fre_ADC12_Find_Max(void);                                //同步
void MY_AnalyzeADC1Wave(float *vpp, float *freq_hz);                 //分析 ADC1 波形的 Vpp 和主频
void MY_AnalyzeADC2Wave(float *vpp, float *freq_hz);                 //分析 ADC2 波形的 Vpp 和主频
float MY_GetSamplingFrequency(void);                                 //获取当前 ADC 采样频率

void Get_IQ_Plural_in();                                    //IQ复数获取


uint16_t find_adc1_fft_out_Fre();                           //原始信号频谱查找最大值
uint16_t find_adc1_fft_out_count();                         //原始信号频谱查找大于阈值的个数

float find_mod_fft_out_max();                               //原始信号模值频谱查找最大值
int find_mod_fft_out_max_sorted();                          //原始信号模值频谱查找最大值位置
float get_mod_fft_out_0();                                  //获取模值的直流分量

void bubble_sort(uint16_t arr[], int size);                 //冒泡排序函数（升序）
void median_filter(uint32_t input[], uint16_t output[], int data_len);// 中值滤波函数
	
#endif













