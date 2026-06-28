#ifndef __MY_S_ANALY_H
#define __MY_S_ANALY_H

#include "stm32h7xx.h"                  // Device header

// 定义结果结构体
 typedef struct {
    float *values;    // 存储数据值的数组
    int *indices;     // 存储对应下标的数组
    int count;        // 符合条件的元素个数
} ResultStruct;

// 临时元素结构体，用于排序
 typedef struct {
    float value;
    int index;
} Element;
 
void set_frequency(uint8_t Channel,uint32_t freq);
void set_freq_amplitude(uint32_t freq, uint16_t amplitude);
void set_attenuation(int value);
void MY_S_Analy_SetSweepAd9959Amp(uint16_t amp);
uint16_t MY_S_Analy_GetSweepAd9959Amp(void);
uint16_t MY_S_Analy_NormalizeAMDepth(uint16_t depth_percent);
uint16_t MY_S_Analy_AMDepthToBasebandAmp(uint16_t depth_percent);
uint16_t MY_S_Analy_NormalizeFMDeviation(uint16_t deviation_khz);
uint16_t MY_S_Analy_FMDeviationToRdaSetValue(uint16_t deviation_khz);
int filter_and_sort(float *input, int size, float threshold, float (**result)[2]);

#endif

