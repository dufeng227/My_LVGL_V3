#include "MY_IQ.h"
#include "main.h"
#include "MY_FFT.h"
#include "MY_IQ_FFT.h"

//获取IQ信号模值函数
void IQ_Mod_Get(void)
{
  arm_cmplx_mag_f32(IQ_Plural_in,IQ_Module_Value,4096);				
}

//IQ信号相角加圈获取函数
void IQ_ang_Quan_Get(void)
{
		Quan=0;
		for (int i = 0; i <4096; i++)
		{
				IQ_Phase_angle[i] = atan2f(VOL_ADC1[i],VOL_ADC2[i]); // 计算相角
				//printf("%f\r\n",IQ_Phase_angle[i]);
				if(i>0)
				{
					if((IQ_Phase_angle[i]-IQ_Phase_angle[i-1])<-1.6*PI)
					{
						Quan=Quan+1;
					}
					else if((IQ_Phase_angle[i]-IQ_Phase_angle[i-1])>(float)1.6*PI)
					{
						Quan=Quan-1;
					}
				}
			IQ_Phase_angle_Quan[i]=IQ_Phase_angle[i]+Quan*2*PI;
			//printf("%f\r\n",IQ_Phase_angle_Quan[i]);
			if(i>0)
			IQ_Ph=IQ_Ph+IQ_Phase_angle_Quan[i]-IQ_Phase_angle_Quan[i-1];
		}
//		IQ_Ph=IQ_Ph/4095;
//		printf("%f\r\n",IQ_Ph);
//		for (int i = 0; i <4096; i++) 
//		{
//			IQ_Phase_angle_Quan[i]=IQ_Phase_angle_Quan[i]-IQ_Ph*i;
//			//printf("%f\r\n",IQ_Phase_angle_Quan[i]);
//		}		                                                我现在不太懂
}			 


