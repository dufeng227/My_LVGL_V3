#ifndef _ADF4351_H_
#define _ADF4351_H_
#include "stm32h7xx_hal.h"

//#define ADF4351_CE PCout(12)
//#define ADF4351_LE PCout(9)
//#define ADF4351_OUTPUT_DATA PCout(10)
//#define ADF4351_CLK		PCout(11)

//										无用的管脚
//#define ADF4351_INPUT_DATA PCin(10)

#define ADF4351_RF_OFF	((uint32_t)0XEC801C)




/* ADF4351 控制引脚 */
#define ADF4351_Control_Port     GPIOE
#define ADF4351_CE_PIN           GPIO_PIN_3    
#define ADF4351_LE_PIN           GPIO_PIN_4		
#define ADF4351_OUTPUT_DATA_PIN  GPIO_PIN_5		
#define ADF4351_CLK_PIN          GPIO_PIN_6		





void ADF4351Init(void);              //初始化
void ReadToADF4351(uint8_t count, uint8_t *buf);    
void WriteToADF4351(uint8_t count, uint8_t *buf);  //ADF4351内部写
void WriteOneRegToADF4351(uint32_t Regster);       //
void ADF4351_Init_some(void);
void ADF4351WriteFreq(float Fre);		//	(xx.x) M Hz

#endif

















