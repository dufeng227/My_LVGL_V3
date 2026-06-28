/******************************************
*******************************************
文件：MY_I2C.h
功能：软件模拟IIC驱动
*******************************************
******************************************/

#ifndef _MY_I2C_H
#define _MY_I2C_H

#include "main.h"
#include "MY_DELAY.h"

#ifdef __cplusplus			//C++检查
extern "C" {
#endif

typedef enum
{
	IIC_DEVICE_SI5351 = 0,		//默认设备：SI5351，保持老工程 PA7/PA3 软件 IIC 不变
	IIC_DEVICE_RDA5820 = 1		//新增设备：RDA5820，使用 PC12/PC9 软件 IIC
} IIC_Device_t;

extern IIC_Device_t g_iic_device;

void IIC_Select_Device(IIC_Device_t device);	//选择当前软件 IIC 操作的硬件设备
IIC_Device_t IIC_Get_Device(void);				//读取当前软件 IIC 操作的硬件设备

/* 1. 触发条件：所有 IIC_SDA_1/IIC_SCL_1/READ_SDA 宏被底层时序函数调用。
 * 2. 执行动作：根据 g_iic_device 选择 SI5351 或 RDA5820 对应的 GPIO 引脚。
 * 3. 边界处理：g_iic_device 默认是 SI5351，旧 SI5351 代码不主动选择设备也能继续工作。
 */
#define IIC_SDA_PIN			((g_iic_device == IIC_DEVICE_RDA5820) ? RDA5820_SDA_Pin : SI5351_SDA_Pin)
#define IIC_SCL_PIN			((g_iic_device == IIC_DEVICE_RDA5820) ? RDA5820_SCL_Pin : SI5351_SCL_Pin)
#define IIC_SDA_GPIO_PORT	((g_iic_device == IIC_DEVICE_RDA5820) ? RDA5820_SDA_GPIO_Port : SI5351_SDA_GPIO_Port)
#define IIC_SCL_GPIO_PORT	((g_iic_device == IIC_DEVICE_RDA5820) ? RDA5820_SCL_GPIO_Port : SI5351_SCL_GPIO_Port)

#define	IIC_SDA_1 HAL_GPIO_WritePin(IIC_SDA_GPIO_PORT, IIC_SDA_PIN, GPIO_PIN_SET)
#define	IIC_SDA_0 HAL_GPIO_WritePin(IIC_SDA_GPIO_PORT, IIC_SDA_PIN, GPIO_PIN_RESET)
#define	IIC_SCL_1 HAL_GPIO_WritePin(IIC_SCL_GPIO_PORT, IIC_SCL_PIN, GPIO_PIN_SET)
#define	IIC_SCL_0 HAL_GPIO_WritePin(IIC_SCL_GPIO_PORT, IIC_SCL_PIN, GPIO_PIN_RESET)
#define READ_SDA	HAL_GPIO_ReadPin(IIC_SDA_GPIO_PORT, IIC_SDA_PIN)


//void IIC_Init(void);                		//初始化IIC的IO口


/*************************  内部函数  ****************************/
void IIC_Start(void);										//发送IIC开始字节，RDA5820 直接复用该底层时序
void IIC_Stop(void);	  									//发送IIC停止字节，通信结束或 ACK 失败时释放总线
void IIC_Send_Byte(uint8_t txd);					//IIC发送一个字节，发送后由调用者等待 ACK
uint8_t IIC_Read_Byte(unsigned char ack);	//IIC读取一个字节，ack=1继续读，ack=0结束读
uint8_t IIC_Wait_Ack(void); 							//IIC等待ACK信号，超时返回1避免卡死
void IIC_Ack(void);												//IIC发送ACK信号
void IIC_NAck(void);											//IIC不发送ACK信号



/*************************  外部接口  ****************************/
uint8_t IIC_Read_Len(uint8_t DeviceAddr, uint8_t ReadAddr, uint16_t len, uint8_t* pData);			//连续读
uint8_t IIC_Write_Len(uint8_t DeviceAddr, uint8_t WriteAddr, uint16_t len, uint8_t* pData);		//连续写
uint8_t IIC_Read_OneByte(uint8_t DeviceAddr, uint8_t ReadAddr);																//读一个字节
uint8_t IIC_Write_OneByte(uint8_t DeviceAddr, uint8_t WriteAddr, uint8_t data);								//写一个字节



#ifdef __cplusplus			//C++检查
}
#endif

#endif
