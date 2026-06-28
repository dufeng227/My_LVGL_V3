#include "MY_I2C.h"

IIC_Device_t g_iic_device = IIC_DEVICE_SI5351;

/******************************************
名称：IIC_Select_Device
功能：选择当前软件 IIC 操作的设备
参数：device，IIC_DEVICE_SI5351 表示 PA7/PA3，IIC_DEVICE_RDA5820 表示 PC12/PC9
返回值：无
说明：
1. 触发条件：RDA5820 读写寄存器前调用，旧 SI5351 代码可以不调用。
2. 执行动作：只修改当前设备变量，底层 IIC_SDA_1/IIC_SCL_1 宏会自动切换引脚。
3. 边界处理：传入非法值时回到 SI5351，保护原有 SI5351 通信路径。
******************************************/
void IIC_Select_Device(IIC_Device_t device)
{
	if(device == IIC_DEVICE_RDA5820)
	{
		g_iic_device = IIC_DEVICE_RDA5820;
	}
	else
	{
		g_iic_device = IIC_DEVICE_SI5351;
	}
}

/******************************************
名称：IIC_Get_Device
功能：读取当前软件 IIC 操作的设备
参数：无
返回值：当前设备枚举
说明：
1. 触发条件：某个驱动需要临时切换 IIC 引脚，并在结束后恢复现场。
2. 执行动作：返回 g_iic_device，不改变任何 GPIO 状态。
3. 预期结果：RDA5820 驱动读写完成后能恢复切换前的设备，避免影响 SI5351。
******************************************/
IIC_Device_t IIC_Get_Device(void)
{
	return g_iic_device;
}

/******************************************
名称：SDA_OUT
功能：设置SDA引脚为输出
参数：无
返回值：无
说明：
1. 触发条件：发送起始、停止、数据位或 ACK/NACK 前调用。
2. 执行动作：把当前设备的 SDA 引脚配置成输出模式。
3. 硬件关系：当前设备由 IIC_Select_Device() 决定，SI5351/RDA5820 共用同一套时序代码。
******************************************/
void SDA_OUT()
{
	GPIO_InitTypeDef GPIO_Initure;
	
	GPIO_Initure.Pin=IIC_SDA_PIN;
	GPIO_Initure.Mode=GPIO_MODE_OUTPUT_PP;  //推挽输出
	GPIO_Initure.Pull=GPIO_PULLUP;          //上拉
	GPIO_Initure.Speed=GPIO_SPEED_FREQ_HIGH;     //快速
	HAL_GPIO_Init(IIC_SDA_GPIO_PORT,&GPIO_Initure);
}
/******************************************
名称：SDA_IN
功能：设置SDA引脚为输入
参数：无
返回值：无
说明：
1. 触发条件：读取数据位或等待从机 ACK 时调用。
2. 执行动作：把当前设备的 SDA 引脚配置成输入上拉。
3. 边界处理：若从机未响应，READ_SDA 会保持高电平，IIC_Wait_Ack() 会超时退出。
******************************************/
void SDA_IN()
{
	GPIO_InitTypeDef GPIO_Initure;
	
	GPIO_Initure.Pin=IIC_SDA_PIN;
	GPIO_Initure.Mode=GPIO_MODE_INPUT;  //推挽输出
	GPIO_Initure.Pull=GPIO_PULLUP;          //上拉
	GPIO_Initure.Speed=GPIO_SPEED_FREQ_HIGH;     //快速
	HAL_GPIO_Init(IIC_SDA_GPIO_PORT,&GPIO_Initure);
}
/******************************************
名称：IIC_Init
功能：初始化IIC引脚
参数：无
返回值：无
说明：此部分现在由CubeMX自动完成
******************************************/
//void IIC_Init(void)
//{
//    GPIO_InitTypeDef GPIO_Initure;
//    
//    __HAL_RCC_GPIOB_CLK_ENABLE();   //使能GPIOH时钟
//    
//    //PH4,5初始化设置
//    GPIO_Initure.Pin=IIC_SDA_PIN|IIC_SCL_PIN;
//    GPIO_Initure.Mode=GPIO_MODE_OUTPUT_PP;  //推挽输出
//    GPIO_Initure.Pull=GPIO_PULLUP;          //上拉
//    GPIO_Initure.Speed=GPIO_SPEED_FREQ_HIGH;     //快速
//    HAL_GPIO_Init(IIC_GPIO_PORT,&GPIO_Initure);
//    
//    IIC_SDA_1;
//    IIC_SCL_1;  
//}

/******************************************
名称：IIC_Start
功能：发送起始信号
参数：无
返回值：无
说明：无
******************************************/
void IIC_Start(void)
{
	SDA_OUT();     //sda线输出
	IIC_SDA_1;	  	  
	IIC_SCL_1;
	my_delay_us(4);
 	IIC_SDA_0;//START:when CLK is high,DATA change form high to low 
	my_delay_us(4);
	IIC_SCL_0;//钳住I2C总线，准备发送或接收数据 
}	  
/******************************************
名称：IIC_Stop
功能：发送停止信号
参数：无
返回值：无
说明：无
******************************************/
void IIC_Stop(void)
{
	SDA_OUT();//sda线输出
	IIC_SCL_0;
	IIC_SDA_0;//STOP:when CLK is high DATA change form low to high
 	my_delay_us(4);
	IIC_SCL_1; 
	my_delay_us(4);			
	IIC_SDA_1;//发送I2C总线结束信号				   	
}
/******************************************
名称：IIC_Wait_Ack
功能：等待从机ACK回应
参数：无
返回值：	1，接收应答失败
					0，接收应答成功
说明：无
******************************************/
uint8_t IIC_Wait_Ack(void)
{
	uint8_t ucErrTime=0;
	SDA_IN();      //SDA设置为输入  
	IIC_SDA_1;my_delay_us(1);	   
	IIC_SCL_1;my_delay_us(1);	 
	while(READ_SDA)
	{
		ucErrTime++;
		if(ucErrTime>250)
		{
			IIC_Stop();
			return 1;
		}
	}
	IIC_SCL_0;//时钟输出0 	   
	return 0;  
} 
/******************************************
名称：IIC_Ack
功能：产生ACK应答
参数：无
返回值：无
说明：无
******************************************/
void IIC_Ack(void)
{
	IIC_SCL_0;
	SDA_OUT();
	IIC_SDA_0;
	my_delay_us(2);
	IIC_SCL_1;
	my_delay_us(2);
	IIC_SCL_0;
}
/******************************************
名称：IIC_NAck
功能：不产生ACK应答
参数：无
返回值：无
说明：无
******************************************/	    
void IIC_NAck(void)
{
	IIC_SCL_0;
	SDA_OUT();
	IIC_SDA_1;
	my_delay_us(2);
	IIC_SCL_1;
	my_delay_us(2);
	IIC_SCL_0;
}					 				     
/******************************************
名称：IIC_Send_Byte
功能：发送一个字节
参数：		1，有应答
					0，无应答	
返回值：无
说明：无
******************************************/	  
		  
void IIC_Send_Byte(uint8_t txd)
{                        
    uint8_t t;   
	SDA_OUT(); 	    
    IIC_SCL_0;//拉低时钟开始数据传输
    for(t=0;t<8;t++)
    {
        //IIC_SDA=(txd&0x80)>>7;
			if((txd&0x80)>>7)
				IIC_SDA_1;
			else
				IIC_SDA_0;
        txd<<=1;
		my_delay_us(2);   //对TEA5767这三个延时都是必须的
		IIC_SCL_1;
		my_delay_us(2); 
		IIC_SCL_0;	
		my_delay_us(2);
    }	 
}
/******************************************
名称：IIC_Read_Byte
功能：读取一个字节
参数：	ack=1时，发送ACK
				ack=0时，发送nACK  	
返回值：无
说明：无
******************************************/
uint8_t IIC_Read_Byte(unsigned char ack)
{
	unsigned char i,receive=0;
	SDA_IN();//SDA设置为输入
    for(i=0;i<8;i++ )
	{
        IIC_SCL_0; 
        my_delay_us(2);
		IIC_SCL_1;
        receive<<=1;
        if(READ_SDA)receive++;   
		my_delay_us(1); 
    }					 
    if (!ack)
        IIC_NAck();//发送nACK
    else
        IIC_Ack(); //发送ACK   
    return receive;
}
	
/******************************************
名称：IIC_Read_OneByte
功能：读取一个字节
参数：器件地址，寄存器地址	
返回值：读取的数据
说明：无
******************************************/
uint8_t IIC_Read_OneByte(uint8_t DeviceAddr, uint8_t ReadAddr)
{				  
    uint8_t res;
    IIC_Start();
    IIC_Send_Byte((DeviceAddr<<1)|0); //发送器件地址+写命令
    IIC_Wait_Ack();             //等待应答
    IIC_Send_Byte(ReadAddr);         //写寄存器地址
    IIC_Wait_Ack();             //等待应答
	  IIC_Start();                
    IIC_Send_Byte((DeviceAddr<<1)|1); //发送器件地址+读命令
    IIC_Wait_Ack();             //等待应答
    res=IIC_Read_Byte(0);		//读数据,发送nACK  
    IIC_Stop();                 //产生一个停止条件
    return res;  
}
/******************************************
名称：IIC_Write_OneByte
功能：写入一个字节
参数：器件地址，寄存器地址，写入的数据	
返回值：0，发送成功
				1，发送失败
说明：无
******************************************/
uint8_t IIC_Write_OneByte(uint8_t DeviceAddr, uint8_t WriteAddr, uint8_t data)
{				   	  	    																 
	IIC_Start();
	IIC_Send_Byte((DeviceAddr<<1)|0); //发送器件地址+写命令
	if(IIC_Wait_Ack())                //等待应答
	{
			IIC_Stop();
			return 1;
	}
	IIC_Send_Byte(WriteAddr);         //写寄存器地址
	IIC_Wait_Ack();                   //等待应答
	IIC_Send_Byte(data);              //发送数据
	if(IIC_Wait_Ack())                //等待ACK
	{
			IIC_Stop();
			return 1;
	}
	IIC_Stop();
	return 0;
}
/******************************************
名称：IIC_Read_Len
功能：连续读取
参数：器件地址，寄存器地址，数据长度，数据指针	
返回值：0，读取成功
				1，读取失败
说明：无
******************************************/
uint8_t IIC_Read_Len(uint8_t DeviceAddr, uint8_t ReadAddr, uint16_t len, uint8_t* pData)
{
	IIC_Start();
	IIC_Send_Byte((DeviceAddr<<1)|0); //发送器件地址+写命令
	if(IIC_Wait_Ack())          //等待应答
	{
		IIC_Stop();
		return 1;
	}
	IIC_Send_Byte(ReadAddr);         //写寄存器地址
	IIC_Wait_Ack();             //等待应答
	IIC_Start();                
	IIC_Send_Byte((DeviceAddr<<1)|1); //发送器件地址+读命令
	IIC_Wait_Ack();             //等待应答
	while(len)
	{
		if(len==1)*pData=IIC_Read_Byte(0);//读数据,发送nACK 
		else *pData=IIC_Read_Byte(1);		//读数据,发送ACK  
		len--;
		pData++;  
	}
	IIC_Stop();                 //产生一个停止条件
	return 0;         
}
/******************************************
名称：IIC_Write_Len
功能：连续写入
参数：器件地址，寄存器地址，数据长度，数据指针	
返回值：0，读取成功
				1，读取失败
说明：无
******************************************/
uint8_t IIC_Write_Len(uint8_t DeviceAddr, uint8_t WriteAddr, uint16_t len, uint8_t* pData)
{
    uint8_t i;
    IIC_Start();
    IIC_Send_Byte((DeviceAddr<<1)|0); //发送器件地址+写命令
    if(IIC_Wait_Ack())          //等待应答
    {
        IIC_Stop();
        return 1;
    }
    IIC_Send_Byte(WriteAddr);         //写寄存器地址
    IIC_Wait_Ack();             //等待应答
    for(i=0;i<len;i++)
    {
        IIC_Send_Byte(pData[i]);  //发送数据
        if(IIC_Wait_Ack())      //等待ACK
        {
            IIC_Stop();
            return 1;
        }
    }
    IIC_Stop();
    return 0;
}


