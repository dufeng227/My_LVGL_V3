#ifndef _PE4302_H_
#define _PE4302_H_

#include "main.h"
#include "stm32h7xx.h" 

//#include "sys.h"
//#include "delay.h"

//#define PE43703_LEA   	PAout(1)
//#define PE_CLK					PAout(2)
//#define PE_DAT					PAout(3)

//#define PE_LE_0_EN      PE_LE_0 = 0
//#define PE_LE_0_DIS     PE_LE_0 = 1

//#define PE_CLK_0()       PE_CLK = 0
//#define PE_CLK_1()       PE_CLK = 1

//#define PE_DAT_0()       PE_DAT = 0
//#define PE_DAT_1()      PE_DAT = 1

#define u8  uint8_t

#define PE43703_LE_0()   	  HAL_GPIO_WritePin(PE43703_LE_GPIO_Port, PE43703_LE_Pin, GPIO_PIN_RESET)
#define PE43703_LE_1()   	  HAL_GPIO_WritePin(PE43703_LE_GPIO_Port, PE43703_LE_Pin, GPIO_PIN_SET)

#define PE_CLK_0()       		HAL_GPIO_WritePin(PE43703_CLK_GPIO_Port, PE43703_CLK_Pin, GPIO_PIN_RESET)
#define PE_CLK_1()        	HAL_GPIO_WritePin(PE43703_CLK_GPIO_Port, PE43703_CLK_Pin, GPIO_PIN_SET)

#define PE_DAT_0()       		HAL_GPIO_WritePin(PE43703_DAT_GPIO_Port, PE43703_DAT_Pin, GPIO_PIN_RESET)
#define PE_DAT_1()       		HAL_GPIO_WritePin(PE43703_DAT_GPIO_Port, PE43703_DAT_Pin, GPIO_PIN_SET)


void PE43703_GPIO_Init(void);                  // PE43703 三线接口初始化：设置空闲电平并清除重复写入缓存。
void PE43703A_SET(u8 temp);                    // 兼容旧接口：temp 为 0~127 衰减控制码，内部按 16 bit 串行帧写入。
void PE43703_WriteDouble(uint8_t d_db);        // 推荐接口：写入 0~127 衰减控制码，相同值会自动跳过重复下发。
void PE43703_Set_db(float db);                 // dB 接口：输入 0~31.75dB，内部换算为 0.25dB/step 控制码。

#endif
