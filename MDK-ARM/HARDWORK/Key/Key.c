#include "stm32h7xx.h"                  // Device header
#include "Key.h"
#include "Delay.h"
//#include "tim.h"
#include <stdio.h>
#include <string.h>
// 按键结构体
struct 
{
	uint8_t Enter;	//确认键
	uint8_t Back;	  //返回键
	uint8_t Up;		  //上
	uint8_t Down;	  //下
} key;



//// 外部中断回调函数原型
//void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin);

// 初始化按键相关的GPIO和外部中断
void Key_Init(void)
{
//    GPIO_InitTypeDef GPIO_InitStruct = {0};
//    __HAL_RCC_GPIOB_CLK_ENABLE();

//    // PB11配置
//    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
//    GPIO_InitStruct.Pull = GPIO_PULLUP;
//    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
//    GPIO_InitStruct.Pin = GPIO_PIN_11;
//    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

//    // PB12配置
//    GPIO_InitStruct.Pin = GPIO_PIN_12;
//    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

//    // PB13配置
//    GPIO_InitStruct.Pin = GPIO_PIN_13;
//    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

//    // PB14配置
//    GPIO_InitStruct.Pin = GPIO_PIN_14;
//    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

//    // 使能PB11 - PB14的外部中断
//    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
//    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
	Key_Reset_All();
}

// 获取确认键状态
int16_t Key_Enter_Get(void)    //确认键
{
    if(key.Enter)
    {
        key.Enter = 0;
        return 1;
    }
    return 0;
}

// 获取返回键状态
int16_t Key_Back_Get(void)    //返回键
{
    if(key.Back)
    {
        key.Back = 0;
        return 1;
    }
    return 0;
}

// 获取向上键状态
int16_t Key_Up_Get(void)
{
    if(key.Up)
    {
        key.Up = 0;
        return 1;
    }
    return 0;
}

// 获取向下键状态
int16_t Key_Down_Get(void)
{
    if(key.Down)
    {
        key.Down = 0;
        return 1;
    }
    return 0;
}

// 清除所有按键标志位
void Key_Reset_All(void)    //清除所有按键标志位
{
    key.Enter = 0;
    key.Back = 0;
    key.Up = 0;
    key.Down = 0;
}


// 外部中断服务函数
//void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
//    if (GPIO_Pin==GPIO_PIN_15) {  // 确认键

//key.Enter = 1;
//while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_15)==0);




//}
//else
//    key.Enter = 0;
//      
//    if (GPIO_Pin==GPIO_PIN_13) {  // 返回键
//key.Back = 1;
//while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_13)==0);


//}
//else
//key.Back = 0;
//    if (GPIO_Pin==GPIO_PIN_14) {   // 下键

//key.Down = 1;
//while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_14)==0);

//}
//else
//key.Down = 0;
//    if (GPIO_Pin==GPIO_PIN_12) {   // 上键
// key.Up = 1;
//while(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_12)==0);



//}
//else
//    key.Up = 0;




//}
