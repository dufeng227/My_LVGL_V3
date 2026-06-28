#ifndef __KEY_H
#define __KEY_H
#include "stm32h7xx_hal.h"
void Key_Init(void);

int16_t Key_Enter_Get(void);
int16_t Key_Back_Get(void);
int16_t Key_Up_Get(void);
int16_t Key_Down_Get(void);

void Key_Reset_All(void);	//清除所有按键标志

#endif
