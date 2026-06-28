#ifndef _AD9959_H_
#define _AD9959_H_

#include "stdint.h"
#include "stm32h7xx_hal.h"

//AD9959管脚宏定义，基于寄存器操作
#define AD9959_CS_H    AD9959_CS_GPIO_Port->BSRR=AD9959_CS_Pin
#define AD9959_CS_L		 AD9959_CS_GPIO_Port->BSRR=AD9959_CS_Pin<<16

#define AD9959_SCLK_H    AD9959_SCLK_GPIO_Port->BSRR=AD9959_SCLK_Pin
#define AD9959_SCLK_L		 AD9959_SCLK_GPIO_Port->BSRR=AD9959_SCLK_Pin<<16

#define AD9959_UP_H    AD9959_UP_GPIO_Port->BSRR=AD9959_UP_Pin
#define AD9959_UP_L		 AD9959_UP_GPIO_Port->BSRR=AD9959_UP_Pin<<16

#define AD9959_P0_H    AD9959_P0_GPIO_Port->BSRR=AD9959_P0_Pin
#define AD9959_P0_L		 AD9959_P0_GPIO_Port->BSRR=AD9959_P0_Pin<<16

#define AD9959_P1_H    AD9959_P1_GPIO_Port->BSRR=AD9959_P1_Pin
#define AD9959_P1_L		 AD9959_P1_GPIO_Port->BSRR=AD9959_P1_Pin<<16

#define AD9959_P2_H    AD9959_P2_GPIO_Port->BSRR=AD9959_P2_Pin
#define AD9959_P2_L		 AD9959_P2_GPIO_Port->BSRR=AD9959_P2_Pin<<16

#define AD9959_P3_H    AD9959_P3_GPIO_Port->BSRR=AD9959_P3_Pin
#define AD9959_P3_L		 AD9959_P3_GPIO_Port->BSRR=AD9959_P3_Pin<<16

#define AD9959_SD0_H     AD9959_SD0_GPIO_Port->BSRR=AD9959_SD0_Pin
#define AD9959_SD0_L		 AD9959_SD0_GPIO_Port->BSRR=AD9959_SD0_Pin<<16

#define AD9959_SD1_H     AD9959_SD1_GPIO_Port->BSRR=AD9959_SD1_Pin
#define AD9959_SD1_L		 AD9959_SD1_GPIO_Port->BSRR=AD9959_SD1_Pin<<16

#define AD9959_SD2_H     AD9959_SD2_GPIO_Port->BSRR=AD9959_SD2_Pin
#define AD9959_SD2_L		 AD9959_SD2_GPIO_Port->BSRR=AD9959_SD2_Pin<<16

#define AD9959_SD3_H     AD9959_SD3_GPIO_Port->BSRR=AD9959_SD3_Pin
#define AD9959_SD3_L		 AD9959_SD3_GPIO_Port->BSRR=AD9959_SD3_Pin<<16

#define AD9959_PDC_H     AD9959_PDC_GPIO_Port->BSRR=AD9959_PDC_Pin
#define AD9959_PDC_L		 AD9959_PDC_GPIO_Port->BSRR=AD9959_PDC_Pin<<16

#define AD9959_REST_H    AD9959_REST_GPIO_Port->BSRR=AD9959_REST_Pin
#define AD9959_REST_L		 AD9959_REST_GPIO_Port->BSRR=AD9959_REST_Pin<<16


//AD9959寄存器地址定义
#define CSR_ADD   0x00   //CSR 通道选择寄存器
#define FR1_ADD   0x01   //FR1 功能寄存器1
#define FR2_ADD   0x02   //FR2 功能寄存器2
#define CFR_ADD   0x03   //CFR 通道功能寄存器

#define CFTW0_ADD 0x04   //CTW0 通道频率转换字寄存器
#define CPOW0_ADD 0x05   //CPW0 通道相位转换字寄存器
#define ACR_ADD   0x06   //ACR 幅度控制寄存器

#define LSRR_ADD  0x07   //LSR 线性扫描斜率寄存器
#define RDW_ADD   0x08   //RDW 上升扫描增量寄存器
#define FDW_ADD   0x09   //FDW 下降扫描增量寄存器

#define PROFILE_ADDR_BASE   0x0A   //Profile寄存器,配置文件寄存器起始地址

//CSR[7:4]通道选择启用位
#define CH0 0x10
#define CH1 0x20
#define CH2 0x40
#define CH3 0x80

//FR1[9:8] 调制电平选择位
#define LEVEL_MOD_2  	0x00//2电平调制 2阶调制
#define LEVEL_MOD_4		0x01//4电平调制	4阶调制
#define LEVEL_MOD_8		0x02//8电平调制	8阶调制
#define LEVEL_MOD_16	0x03//16电平调制	16阶调制

//CFR[23:22]  幅频相位（AFP）选择位
#define	DISABLE_Mod		0x00	//00	调制已禁用
#define	ASK 					0x40	//01	振幅调制，幅移键控
#define	FSK 					0x80	//10	频率调制，频移键控
#define	PSK 					0xc0	//11	相位调制，相移键控

//（CFR[14]）线性扫描启用 sweep enable																				
#define	SWEEP_ENABLE	0x40	//1	启用
#define	SWEEP_DISABLE	0x00	//0	不启用
		
void delay1 (uint32_t length);//延时
void IntReset(void);	 			//AD9959复位
void IO_Update(void); 		  //AD9959更新数据
void Intserve(void);				//IO口电平状态初始化
void AD9959_Init(void);			//IO口初始化

/***********************AD9959封装操作函数*****************************************/
/**
 * @brief 设置正弦波
 * @param Channel 0,1,2,3
 * @param Freq 0~2000000000
 * @param Ampli 范围0~1023，控制值0~1023对应输出幅度0~500mVpp左右
 * @param Phase 输出相位,范围：0~16383(对应角度：0°~360°)
 */
void AD9959_setsine(uint8_t Channel,uint32_t Freq,uint16_t Ampli,uint16_t Phase);//设置正弦波

/***********************AD9959基本寄存器操作函数*****************************************/
void AD9959_WriteData(uint8_t RegisterAddress, uint8_t NumberofRegisters, uint8_t *RegisterData);//向AD9959写数据
void Write_CFTW0(uint32_t fre);										//写CFTW0通道频率转换字寄存器
void Write_ACR(uint16_t Ampli);										//写ACR通道幅度转换字寄存器
void Write_CPOW0(uint16_t Phase);									//写CPOW0通道相位转换字寄存器

void Write_LSRR(uint8_t rsrr,uint8_t fsrr);				//写LSRR线性扫描斜率寄存器
void Write_RDW(uint32_t r_delta);									//写RDW上升增量寄存器
void Write_FDW(uint32_t f_delta);									//写FDW下降增量寄存器

void Write_Profile_Fre(uint8_t profile,uint32_t data);//写Profile寄存器,频率
void Write_Profile_Ampli(uint8_t profile,uint16_t data);//写Profile寄存器,幅度
void Write_Profile_Phase(uint8_t profile,uint16_t data);//写Profile寄存器,相位
/********************************************************************************************/


/*****************************点频操作函数***********************************/
void AD9959_Set_Fre(uint8_t Channel,uint32_t Freq); //写频率
void AD9959_Set_Amp(uint8_t Channel, uint16_t Ampli);//写幅度
void AD9959_Set_Phase(uint8_t Channel,uint16_t Phase);//写相位
/****************************************************************************/

/***************************** 调制操作函数  ***********************************/
void AD9959_Modulation_Init(uint8_t Channel,uint8_t Modulation,uint8_t Sweep_en,uint8_t Nlevel);//设置各个通道的调制模式。
void AD9959_SetFSK(uint8_t Channel, uint32_t *data,uint16_t Phase);//设置FSK调制的参数
void AD9959_SetASK(uint8_t Channel, uint16_t *data,uint32_t fre,uint16_t Phase);//设置ASK调制的参数
void AD9959_SetPSK(uint8_t Channel, uint16_t *data,uint32_t Freq);//设置PSK调制的参数

/**
 * @brief 设置 ASK/FSK/PSK 数字调制循环输出的 8bit 码型。
 * @param bits 左到右 8 个按钮读出的 bit，bits[0] 最先输出；非 0 会按 1 处理。
 * @note 本函数只更新驱动内部码型缓冲并把 bit 下标清 0，不直接启动或停止 AD9959。
 */
void AD9959_SetModBits(const uint8_t bits[8]);

/**
 * @brief 启动题目要求的2ASK码型调制。
 * @param carrier_hz 载波频率，单位Hz；函数内部会钳位到110MHz~130MHz。
 * @note 固定使用CH0+P0，P0=0为0幅度，P0=1为满幅1023；TIM2 中断循环输出当前 8bit 码型。
 */
void AD9959_Start2ASK(uint32_t carrier_hz);

/**
 * @brief 启动题目要求的2FSK码型调制。
 * @param carrier_hz 载波频率，单位Hz；函数内部会钳位到110MHz~130MHz。
 * @note 固定使用CH0+P0，两个频点相差20kHz；若carrier+20kHz越界，则自动改为carrier-20kHz。
 */
void AD9959_Start2FSK(uint32_t carrier_hz);

/**
 * @brief 启动题目要求的2PSK码型调制。
 * @param carrier_hz 载波频率，单位Hz；函数内部会钳位到110MHz~130MHz。
 * @note 固定使用CH0+P0，P0=0为0°，P0=1为180°；TIM2 中断循环输出当前 8bit 码型。
 */
void AD9959_Start2PSK(uint32_t carrier_hz);

/**
 * @brief 按屏幕参数启动可配置 2ASK。
 * @param carrier_hz 载波频率，单位 Hz。
 * @param zero_amp_percent bit0 幅度百分比，0 表示 bit0 为 0V，100 表示 bit0 与 bit1 同为满幅。
 * @param symbol_rate_hz 码元速率，单位 Hz；0 会回退到默认 10kHz。
 * @note 固定使用 CH0+P0；bit1 始终满幅 1023，只通过 zero_amp_percent 改变 bit0 幅度。
 */
void AD9959_Start2ASK_Config(uint32_t carrier_hz, uint16_t zero_amp_percent, uint32_t symbol_rate_hz);

/**
 * @brief 按屏幕参数启动可配置 2FSK。
 * @param carrier_hz 载波频率，单位 Hz。
 * @param hop_delta_hz 跳频频偏，单位 Hz；优先 carrier+delta，放不下时改用 carrier-delta。
 * @param symbol_rate_hz 码元速率，单位 Hz；0 会回退到默认 10kHz。
 * @note 固定使用 CH0+P0；P0=0 输出载波，P0=1 输出跳频频点。
 */
void AD9959_Start2FSK_Config(uint32_t carrier_hz, uint32_t hop_delta_hz, uint32_t symbol_rate_hz);

/**
 * @brief 按屏幕参数启动可配置 2PSK。
 * @param carrier_hz 载波频率，单位 Hz。
 * @param phase_degree P0=1 时的相位角，单位度；驱动内部按 360 度循环换算相位字。
 * @param symbol_rate_hz 码元速率，单位 Hz；0 会回退到默认 10kHz。
 * @note 固定使用 CH0+P0；P0=0 输出 0°，P0=1 输出 phase_degree 对应相位。
 */
void AD9959_Start2PSK_Config(uint32_t carrier_hz, uint16_t phase_degree, uint32_t symbol_rate_hz);

/**
 * @brief 启动CH0直接寄存器更新正弦AM调制。
 * @param carrier_hz CH0载波频率，单位Hz；当前不强制钳位，便于低频联调和射频范围内实测共用。
 * @note 固定使用CH0射频输出；TIM2会临时切到400kHz，每次tick入口先锁存上一拍ACR，再预写下一拍ACR，40点合成10kHz正弦包络。
 */
void AD9959_StartAM(uint32_t carrier_hz);

/**
 * @brief 启动CH0直接寄存器更新正弦FM调制。
 * @param carrier_hz CH0中心载波频率，单位Hz；推荐先用100kHz观察周期疏密变化。
 * @note TIM2会临时切到400kHz，每次tick入口先锁存上一拍CFTW0，再预写下一拍CFTW0，默认10kHz调制频率、约75kHz频偏。
 */
void AD9959_StartFM(uint32_t carrier_hz);

/**
 * @brief 停止2ASK/2FSK/2PSK/AM/FM调制。
 * @note 函数会停止TIM2、清除内部状态、把P0~P3拉低，并把CH0~CH3的调制模式清回DISABLE_Mod；
 *       直接AM/FM停止后会恢复TIM2默认10kHz节拍和CH0中心输出。
 */
void AD9959_StopModulation(void);

/**
 * @brief TIM2调制中断专用tick函数。
 * @note 数字调制下输出当前码型 bit；直接AM/FM下先快速IO_UPDATE锁存上一拍，再预写下一拍，不在中断里计算正弦或做浮点运算。
 */
void AD9959_ModulationTick_10kHz(void);

void AD9959_SetFre_Sweep(uint8_t Channel, uint32_t s_data,uint32_t e_data,uint32_t r_delta,uint32_t f_delta,uint8_t rsrr,uint8_t fsrr,uint16_t Ampli,uint16_t Phase);//设置线性扫频的参数
void AD9959_SetAmp_Sweep(uint8_t Channel, uint32_t s_Ampli,uint16_t e_Ampli,uint32_t r_delta,uint32_t f_delta,uint8_t rsrr,uint8_t fsrr,uint32_t fre,uint16_t Phase);//设置线性扫幅的参数
void AD9959_SetPhase_Sweep(uint8_t Channel, uint16_t s_data,uint16_t e_data,uint16_t r_delta,uint16_t f_delta,uint8_t rsrr,uint8_t fsrr,uint32_t fre,uint16_t Ampli);//设置线性扫相的参数
/********************************************************************************************/

#endif








