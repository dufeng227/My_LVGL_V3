//
// Created by 24016 on 2023/7/29.
//
//#include "main.h"
#include "ads_app.h"
#include "ads131a0x.h"
#include <stdint.h>
#include <stdlib.h>
#include "stdio.h"
#include "tim.h"
//#include "dac.h"
//#include "my_dsp.h"

#define ADS_BUF_LEN 1024U

static float y=0;
const float k=0.5;
ADS_obj my_ads;
ADS_state my_ads_state=ADS_Init_WAIT;

//uint32_t filter[2400];
int32_t buf1[ADS_BUF_LEN];
int32_t buf2[ADS_BUF_LEN];


float ads_mv_ch1[ADS_BUF_LEN];
float ads_mv_ch2[ADS_BUF_LEN];
/* --------------------------------------------------------------------------
 * ADS131A04 码值换算说明（基于当前工程配置）
 * 1) 本工程在上电时配置了内部参考约 4V（见 ADS131A04_REF_SET(1,1)）。
 * 2) 24bit 双极性输出码范围可近似看成 [-8388608, +8388607]。
 * 3) 电压换算使用你工程里已经沿用的满量程常数 3.9935V：
 *      voltage = code / 8388607.0 * 3.9935
 * -------------------------------------------------------------------------- */
#define ADS_CODE_FS_24BIT      (8388607.0f)
#define ADS_FULL_SCALE_VOLTAGE (3.9935f)
#define ADS_PRINT_STRIDE       (1U)
/* 电压换算微调系数（默认 1.0 不缩放）。
 * 如果你后续用标准源标定后发现“整体偏大/偏小”，可只改这个系数。 */
#define ADS_MV_SCALE_K          (1.0f)

/* 交流幅值线性标定系数（只做线性缩放，不做截断/折线修正）。
 * 你反馈“原先约 +69/-69mV，希望接近 +50/-50mV”，
 * 因此先给一个经验值：50 / 69 ≈ 0.7246。后续可微调。 */
#define ADS_AC_GAIN_K           (0.7246f)

/* 平均值去直流窗口长度（越大越平稳，响应越慢） */
#define ADS_DC_AVG_WIN          (128U)

/* 把 SPI 读回的 32bit 字数据还原为 24bit 有符号码值。
 * 当前数据格式按“高 24bit 为 ADC 码，低 8bit 为填充/状态位”处理。 */
static int32_t ADS_Decode24bFromWord(int32_t spi_word)
{
    uint32_t raw24 = ((uint32_t)spi_word >> 8) & 0x00FFFFFFU;
    if ((raw24 & 0x00800000U) != 0U) {
        raw24 |= 0xFF000000U; /* 24bit 负数做符号扩展到 32bit */
    }
    return (int32_t)raw24;
}

/* 把 ADC 原始码值换算为输入电压（单位：V） */
static float ADS_CodeToVoltage(int32_t code)
{
    return ((float)code / ADS_CODE_FS_24BIT) * ADS_FULL_SCALE_VOLTAGE;
}

/* 运行时“平均值去直流”状态（CH1/CH2 各一套） */
static float g_ads_dc_buf_ch1[ADS_DC_AVG_WIN] = {0.0f};
static float g_ads_dc_buf_ch2[ADS_DC_AVG_WIN] = {0.0f};
static float g_ads_dc_sum_ch1 = 0.0f;
static float g_ads_dc_sum_ch2 = 0.0f;
static uint16_t g_ads_dc_idx = 0U;
static uint16_t g_ads_dc_count = 0U;

/* 平均值去直流：
 * 输入：当前采样值（mV）
 * 输出：去直流后的交流分量（mV，围绕 0） */
static void ADS_RemoveDC_ByAverage(float ch1_mv, float ch2_mv, float *ch1_ac_mv, float *ch2_ac_mv)
{
    float old1 = g_ads_dc_buf_ch1[g_ads_dc_idx];
    float old2 = g_ads_dc_buf_ch2[g_ads_dc_idx];

    if (g_ads_dc_count < ADS_DC_AVG_WIN) {
        g_ads_dc_count++;
    }

    g_ads_dc_sum_ch1 -= old1;
    g_ads_dc_sum_ch2 -= old2;
    g_ads_dc_buf_ch1[g_ads_dc_idx] = ch1_mv;
    g_ads_dc_buf_ch2[g_ads_dc_idx] = ch2_mv;
    g_ads_dc_sum_ch1 += ch1_mv;
    g_ads_dc_sum_ch2 += ch2_mv;

    g_ads_dc_idx++;
    if (g_ads_dc_idx >= ADS_DC_AVG_WIN) {
        g_ads_dc_idx = 0U;
    }

    {
        float dc1 = g_ads_dc_sum_ch1 / (float)g_ads_dc_count;
        float dc2 = g_ads_dc_sum_ch2 / (float)g_ads_dc_count;
        *ch1_ac_mv = ch1_mv - dc1;
        *ch2_ac_mv = ch2_mv - dc2;
    }
}


/*-------------------------应用层函数-------------------------*/

//#define MY_IIR_NUM_SOS 4
//float const MY_IIR_SOS_CONST[MY_IIR_NUM_SOS*6]={1.000000000000000e+00,2.000000000000000e+00,1.000000000000000e+00,1.000000000000000e+00,1.860028624534607e+00,-9.128817319869995e-01,1.000000000000000e+00,2.000000000000000e+00,1.000000000000000e+00,1.000000000000000e+00,1.721472859382629e+00,-7.703889012336731e-01,1.000000000000000e+00,2.000000000000000e+00,1.000000000000000e+00,1.000000000000000e+00,1.628620266914368e+00,-6.748977899551392e-01,1.000000000000000e+00,2.000000000000000e+00,1.000000000000000e+00,1.000000000000000e+00,1.582427620887756e+00,-6.273925900459290e-01};
//float const MY_IIR_SCALE_CONST[MY_IIR_NUM_SOS]={1.321326848119497e-02,1.222899649292231e-02,1.156939007341862e-02,1.156939007341862e-02};
//static DSP_iir_obj my_iir;

ADS_res ADS_Fill_Data(int32_t *data)
{
    if(my_ads.ads_ch_en&0x1){
        my_ads.ads_buff_ch1[my_ads.ads_index]=*(data+1);
    }
    if(my_ads.ads_ch_en&0x2){
        my_ads.ads_buff_ch2[my_ads.ads_index]=*(data+2);
    }
    if(my_ads.ads_ch_en&0x4){
        my_ads.ads_buff_ch3[my_ads.ads_index]=*(data+3);
    }
    if(my_ads.ads_ch_en&0x8){
        my_ads.ads_buff_ch4[my_ads.ads_index]=*(data+4);
    }
//往四个通道塞数据
//    y=k*(float)(my_ads.ads_buff_ch1[my_ads.ads_index])+(1-k)*y;
//    filter[my_ads.ads_index]=(uint32_t)((y+531585)/250.0);
//    y = DSP_iir_run_once(&my_iir,(float)my_ads.ads_buff_ch1[my_ads.ads_index]);
//    filter[my_ads.ads_index]=(uint32_t)((y+531585)/250.0);
    my_ads.ads_index++;
    if(my_ads.ads_index==my_ads.n){
#if ADS_PP_ENALE==0//如果不是乒乓模式
        my_ads.ads_index=0;
        my_ads.ads_buff_half_int=0;
        ADS_Stop();
//        ADS_FullPP_Callback();
    }
		//是乒乓，用下面这个
#else
		
        my_ads.ads_buff_half_int=1;
    }
    else if(my_ads.ads_index==my_ads.n*2){
        my_ads.ads_buff_half_int=0;
        my_ads.ads_index=0;
    }
#endif
    return ADS_OK;
}

ADS_res ADS_Start(){
	  ADS131_finish=0;
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);//中断使能
    my_ads_state=ADS_START;//使能数据就绪引脚
    return ADS_OK;
}
ADS_res ADS_Stop(){
		ADS131_finish=1;
    HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);
    my_ads_state=ADS_Init_OK;
    return ADS_OK;
}


void ADS_rfft_fill(int32_t * ori , float * res,uint16_t ori_n,uint16_t fft_n)
{
    int32_t max = 0;
    int32_t min = 65535.0;
    for (uint16_t i = 0; i < ori_n; i++)
    {
        if (ori[i] > max)
            max = ori[i];
        else if (ori[i] < min)
            min = ori[i];
    }
    uint16_t dc = (max + min) / 2;

    for (uint32_t i = 0; i < fft_n; i++)
    {
        res[i] = (float)ori[i] - (float)dc;
    }
}//去直流函数
/*-------------------------初始化函数-------------------------*/
ADS_res ADS_Set_n(uint16_t n)
{
    my_ads.n=n;                 //设置数组长度
    return ADS_OK;
}

ADS_res ADS_Set_CH_Enable(uint8_t ch)
{

    if(ch&0x1){
#if ADS_PP_ENALE
        my_ads.ads_buff_ch1=malloc((my_ads.n)*2 * sizeof(int32_t));//开辟空间
#else
//        free(my_ads.ads_buff_ch1);
//        my_ads.ads_buff_ch1=malloc((my_ads.n) * sizeof(int32_t));//开辟空间
        my_ads.ads_buff_ch1 = &buf1[0];
#endif
    }
    if(ch&0x2){
#if ADS_PP_ENALE
        my_ads.ads_buff_ch2=malloc((my_ads.n)*2 * sizeof(int32_t));//开辟空间
#else
//        free(my_ads.ads_buff_ch2);
//        my_ads.ads_buff_ch2=malloc((my_ads.n) * sizeof(int32_t));//开辟空间
        my_ads.ads_buff_ch2 = &buf2[0];
#endif
    }
    if(ch&0x4){
#if ADS_PP_ENALE
        my_ads.ads_buff_ch3=malloc((my_ads.n)*2 * sizeof(int32_t));//开辟空间
#else
        free(my_ads.ads_buff_ch3);
        my_ads.ads_buff_ch3=malloc((my_ads.n) * sizeof(int32_t));//开辟空间
#endif
    }
    if(ch&0x8){
#if ADS_PP_ENALE
        my_ads.ads_buff_ch3=malloc((my_ads.n)*2 * sizeof(uint32_t));//开辟空间
#else
        free(my_ads.ads_buff_ch4);
        my_ads.ads_buff_ch4=malloc((my_ads.n) * sizeof(uint32_t));//开辟空间
#endif
    }
    if(ch<=15){
        my_ads.ads_ch_en=ch;
        return ADS_OK;
    }
    else
        return ADS_ERROR;

}

ADS_res ADS131A04_Init(void){
    if(ADS131A04_Power_Up()==ADS_OK)
        my_ads_state=ADS_Init_OK;
//    ADS_Set_n(1200);
    my_ads.ads_index=0;
    my_ads.ads_buff_half_int=3;
//    ADS_Set_CH_Enable(0b0011);//使能通道并且为之分配内存

    return ADS_OK;
}


/*-------------------------中断回调-------------------------*/

volatile uint16_t ADS131_NUM = 0;
volatile uint8_t  ADS131_finish = 0;

/* 打印通道选择：1=CH1，2=CH2 */
uint8_t ADS_Print_CH = 1;
/* 打印模式选择：
 * 1 = 打印原始 ADC 码值（buf1/buf2）
 * 2 = 打印转换后电压（ads_mv_ch1/ads_mv_ch2，单位 mV） */
uint8_t ADS_Print_Mode = 1;

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    /* 1) 只响应 ADS_DRDY 引脚 */
    if (GPIO_Pin != ADS131A04_DRDY_Pin) {
        return;
    }

    /* 2) 只有 ADS 已启动时才采样 */
    if ((my_ads_state != ADS_START) && (my_ads_state != ADS_Init_OK)) {
        return;
    }

    /* 3) 上一批 1024 点还没处理完，就先不继续采样（避免覆盖缓冲） */
    if (ADS131_finish) {
        return;
    }
	
	/* 4) 保持你原来的 SPI 调用形式不变（你要求这行不改） */
    int32_t send_Data[5] = {ADS_NULL, 0, 0, 0, 0};
    int32_t rev_Data[5]  = {0, 0, 0, 0, 0};
    HAL_SPI_TransmitReceive(&hspi2, send_Data, rev_Data, 5, 300);

    /* 5) 提取 CH1/CH2 的 24bit 数据（保留你当前逻辑） */
    rev_Data[1] = rev_Data[1] >> 8;
    rev_Data[2] = rev_Data[2] >> 8;

    /* 6) 只存 raw 到 1024 缓冲（中断里不做浮点运算） */
    buf1[ADS131_NUM] = rev_Data[1];
    buf2[ADS131_NUM] = rev_Data[2];

    ADS131_NUM++;
    if (ADS131_NUM >= ADS_BUF_LEN) {
        ADS131_NUM = 0;
        ADS_Stop();        /* 满 1024 点后先停采样 */
        ADS131_finish = 1; /* 通知主循环：可以批处理+打印 */
    }
//    /* 这里保持你原来的 SPI 调用形式不变 */
//    int32_t send_Data[5] = {ADS_NULL, 0, 0, 0, 0};
//    int32_t rev_Data[5]  = {0, 0, 0, 0, 0};
//    HAL_SPI_TransmitReceive(&hspi2, send_Data, rev_Data, 5, 300);

//    /* 24bit 数据取出（与你当前逻辑一致） */
//    rev_Data[1] = rev_Data[1] >> 8;
//    rev_Data[2] = rev_Data[2] >> 8;

//    /* 码值 -> 电压 -> mV */
//    float ch1_v  = (rev_Data[1] / 16777216.0f) * 4.0f;
//    float ch2_v  = (rev_Data[2] / 16777216.0f) * 4.0f;
//    float ch1_mv = ch1_v * 1000.0f;
//    float ch2_mv = ch2_v * 1000.0f;
//	

//    /* 去直流 */
//    float ch1_ac_mv = 0.0f;
//    float ch2_ac_mv = 0.0f;
//    ADS_RemoveDC_ByAverage(ch1_mv, ch2_mv, &ch1_ac_mv, &ch2_ac_mv);

//    /* 存入 1024 缓冲（转换后数据） */
//    ads_mv_ch1[ADS131_NUM] = ch1_ac_mv * ADS_AC_GAIN_K;
//    ads_mv_ch2[ADS131_NUM] = ch2_ac_mv * ADS_AC_GAIN_K;

//    ADS131_NUM++;
//    if (ADS131_NUM >= ADS_BUF_LEN) {
//        ADS131_NUM = 0;
//        ADS_Stop();          /* 满 1024 点后停采样 */
//        ADS131_finish = 1;   /* 通知主循环：可以批量打印了 */
//    }
}

void ADS_PrintBatch_IfReady(void)
{
    uint16_t i;
    float sum_ch1_mv = 0.0f;
    float sum_ch2_mv = 0.0f;
    float dc_ch1_mv, dc_ch2_mv;

    /* 1) 没有新批次就直接返回 */
    if (ADS131_finish == 0) {
        return;
    }

    /* 2) 先清标志，避免重复进来处理同一批 */
    ADS131_finish = 0;

    /* 3) 第一遍：raw -> mV，并累计平均值（用于去直流） */
    for (i = 0; i < ADS_BUF_LEN; i++) {
        float ch1_mv = ((float)buf1[i] / 16777216.0f) * 4000.0f;
        float ch2_mv = ((float)buf2[i] / 16777216.0f) * 4000.0f;
        sum_ch1_mv += ch1_mv;
        sum_ch2_mv += ch2_mv;
    }

    dc_ch1_mv = sum_ch1_mv / (float)ADS_BUF_LEN;
    dc_ch2_mv = sum_ch2_mv / (float)ADS_BUF_LEN;

    /* 4) 第二遍：去直流 + 标定，写入转换数组 */
    for (i = 0; i < ADS_BUF_LEN; i++) {
        float ch1_mv = ((float)buf1[i] / 16777216.0f) * 4000.0f;
        float ch2_mv = ((float)buf2[i] / 16777216.0f) * 4000.0f;

        ads_mv_ch1[i] = (ch1_mv - dc_ch1_mv) * ADS_AC_GAIN_K;
        ads_mv_ch2[i] = (ch2_mv - dc_ch2_mv) * ADS_AC_GAIN_K;
    }

    /* 5) 打印开关：只留一段，其它注释掉就行 */
    if (ADS_Print_CH == 1) 
		{
        for (i = 0; i < ADS_BUF_LEN; i++) 
				{
            printf("%.3f\r\n", (double)ads_mv_ch1[i]);   /* CH1 转换后 mV */
        }
    } else if (ADS_Print_CH == 2) {
        for (i = 0; i < ADS_BUF_LEN; i++) {
            printf("%.3f\r\n", (double)ads_mv_ch2[i]);   /* CH2 转换后 mV */
        }
    }

    /* 6) 本批处理完成，重启下一批采样 */
    ADS_Start();
}
//int32_t adc_test_data[]={0,4095,0,4095};

void ADS_HalfPP_Callback(){
    my_ads.ads_buff_half_int=3;
    static uint8_t cnt=0;

    if(cnt==0) {
//        HAL_DAC_Start_DMA(&hdac1, DAC1_CHANNEL_2, filter, 2400, DAC_ALIGN_12B_R);
        cnt++;
    }


}

void ADS_FullPP_Callback(){
    my_ads.ads_buff_half_int=3;
    ADS_Stop();
}

float ADS_GetChannelDC(int32_t* data, uint16_t n) {
    if (data == NULL || n == 0) {
        return 0.0f;
    }
    
    int64_t sum = 0;
    for (uint16_t i = 0; i < n; i++) {
        sum += data[i];
    }
    
    return (float)sum / n;
}

// 打印所有使能通道的直流值
void ADS_PrintAllChannelsDC(void) {
    if (my_ads_state != ADS_START && my_ads_state != ADS_Init_OK) {
        printf("ADS not ready for reading DC values!\r\n");
        return;
    }
    
    printf("=== ADS131A04 DC Values ===\r\n");
    
    if (my_ads.ads_ch_en & 0x1 && my_ads.ads_buff_ch1 != NULL) {
        float dc1 = ADS_GetChannelDC(my_ads.ads_buff_ch1, my_ads.ads_index);
        printf("Channel 1 DC: %.2f (raw: %.2f)\r\n", ADS_TRANS(dc1), dc1);
    }
    
    if (my_ads.ads_ch_en & 0x2 && my_ads.ads_buff_ch2 != NULL) {
        float dc2 = ADS_GetChannelDC(my_ads.ads_buff_ch2, my_ads.ads_index);
        printf("Channel 2 DC: %.2f (raw: %.2f)\r\n", ADS_TRANS(dc2), dc2);
    }
    
    if (my_ads.ads_ch_en & 0x4 && my_ads.ads_buff_ch3 != NULL) {
        float dc3 = ADS_GetChannelDC(my_ads.ads_buff_ch3, my_ads.ads_index);
        printf("Channel 3 DC: %.2f (raw: %.2f)\r\n", ADS_TRANS(dc3), dc3);
    }
    
    if (my_ads.ads_ch_en & 0x8 && my_ads.ads_buff_ch4 != NULL) {
        float dc4 = ADS_GetChannelDC(my_ads.ads_buff_ch4, my_ads.ads_index);
        printf("Channel 4 DC: %.2f (raw: %.2f)\r\n", ADS_TRANS(dc4), dc4);
    }
    
    printf("===========================\r\n");
}
// 获取特定通道的直流值（供主函数调用）
float ADS_GetSpecificChannelDC(uint8_t channel) {
    switch (channel) {
        case 1:
            return (my_ads.ads_ch_en & 0x1 && my_ads.ads_buff_ch1 != NULL) ? 
                   ADS_GetChannelDC(my_ads.ads_buff_ch1, my_ads.ads_index) : 0.0f;
        case 2:
            return (my_ads.ads_ch_en & 0x2 && my_ads.ads_buff_ch2 != NULL) ? 
                   ADS_GetChannelDC(my_ads.ads_buff_ch2, my_ads.ads_index) : 0.0f;
        case 3:
            return (my_ads.ads_ch_en & 0x4 && my_ads.ads_buff_ch3 != NULL) ? 
                   ADS_GetChannelDC(my_ads.ads_buff_ch3, my_ads.ads_index) : 0.0f;
        case 4:
            return (my_ads.ads_ch_en & 0x8 && my_ads.ads_buff_ch4 != NULL) ? 
                   ADS_GetChannelDC(my_ads.ads_buff_ch4, my_ads.ads_index) : 0.0f;
        default:
            return 0.0f;
    }
}

void ADS_PrintBatch_IfReady_Lite(void)
{
    uint16_t i;
    float sum_ch1_mv = 0.0f;
    float sum_ch2_mv = 0.0f;
    float dc_ch1_mv;
    float dc_ch2_mv;

    /* 步骤1：只有“采满一批”后才处理。 */
    if (ADS131_finish == 0) {
        return;
    }

    /* 步骤2：先清标志，防止重复处理同一批。 */
    ADS131_finish = 0;

    /* 步骤3：先求 1024 点平均值（去直流偏置）。 */
    for (i = 0; i < ADS_BUF_LEN; i++) 
		{
        float ch1_mv = ((float)buf1[i] / 16777216.0f) * 4000.0f;
        float ch2_mv = ((float)buf2[i] / 16777216.0f) * 4000.0f;
        sum_ch1_mv += ch1_mv;
        sum_ch2_mv += ch2_mv;
    }

    dc_ch1_mv = sum_ch1_mv / (float)ADS_BUF_LEN;
    dc_ch2_mv = sum_ch2_mv / (float)ADS_BUF_LEN;

    /* 步骤4：再做去直流+标定，结果放入转换数组。 */
    for (i = 0; i < ADS_BUF_LEN; i++) {
        float ch1_mv = ((float)buf1[i] / 16777216.0f) * 4000.0f;
        float ch2_mv = ((float)buf2[i] / 16777216.0f) * 4000.0f;
        ads_mv_ch1[i] = (ch1_mv - dc_ch1_mv) * ADS_AC_GAIN_K;
        ads_mv_ch2[i] = (ch2_mv - dc_ch2_mv) * ADS_AC_GAIN_K;
    }

    /* 步骤5：轻量输出。
     * - 每 ADS_PRINT_STRIDE 点输出 1 点
     * - 默认输出整数 mV，减小串口带宽占用
     * - 保留 \r\n，兼容 VOFA FireWater
     */
    if (ADS_Print_CH == 1) {
        /* 这里按你的要求改成“全量逐点打印”：
         * i 从 0 到 1023 连续输出，不再跳点。 */
        for (i = 0; i < ADS_BUF_LEN; i++) {
            if (ADS_Print_Mode == 1) {
                /* 模式1：打印 CH1 原始码值（整数） */
                printf("%ld\r\n", (long)buf1[i]);
            } else {
                /* 模式2：打印 CH1 转换后电压（mV） */
                printf("%.3f\r\n", (double)ads_mv_ch1[i]);
            }
        }
    } else if (ADS_Print_CH == 2) {
        /* CH2 同样改成全量逐点打印。 */
        for (i = 0; i < ADS_BUF_LEN; i++) {
            if (ADS_Print_Mode == 1) {
                /* 模式1：打印 CH2 原始码值（整数） */
                printf("%ld\r\n", (long)buf2[i]);
            } else {
                /* 模式2：打印 CH2 转换后电压（mV） */
                printf("%.3f\r\n", (double)ads_mv_ch2[i]);
            }
        }
    }

    /* 步骤6：打印完成后继续下一批采样。 */
    ADS_Start();
}
