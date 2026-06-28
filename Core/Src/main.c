/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"
#include "adc.h"
#include "dac.h"
#include "dma.h"
#include "dma2d.h"
#include "fatfs.h"
#include "ltdc.h"
#include "rtc.h"
#include "sdmmc.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "led.h"
#include "sdram.h"  
#include "lcd_rgb.h"
#include "touch_800x480.h"
#include <stdlib.h>

//DSP
#include "MY_IQ.h"
#include "My_fft.h"
#include "MY_IQ_FFT.h"
#include "My_S_Analy.h"
#include "arm_math.h"
#include "arm_const_structs.h"

//GUI
#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"
#include "gui_guider.h"
#include "events_init.h"

//TIM
#include "MY_I2C.h"
#include "si5351.h"             //时钟

//AD
#include "ADS131A04_EVB.h"
#include "AD9959.h"
#include "PE43703.h" 
#include "Uart_Link/uart_link.h"
#include "ADF4351.h"
#include "RDA5820.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */



/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
osMutexId_t mutex_id;

const osMutexAttr_t Thread_Mutex_attr = 
{
  "myThreadMutex",     // human readable mutex name
  osMutexPrioInherit,  // attr_bits
  NULL,                // memory for control block   
  0U                   // size for control block
};


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
static void MPU_Config(void);
void MX_FREERTOS_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* Enable the CPU Cache */

  /* Enable I-Cache---------------------------------------------------------*/
  SCB_EnableICache();

  /* Enable D-Cache---------------------------------------------------------*/
  SCB_EnableDCache();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* Configure the peripherals common clocks */
  PeriphCommonClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_FMC_Init();
  MX_DMA2D_Init();
  MX_LTDC_Init();
  MX_TIM8_Init();
  MX_TIM16_Init();
  MX_ADC1_Init();
  MX_TIM3_Init();
  MX_ADC2_Init();
  MX_RTC_Init();
  MX_SDMMC1_SD_Init();
  MX_FATFS_Init();
  MX_SPI2_Init();
  MX_TIM2_Init();
  MX_TIM7_Init();
  MX_TIM4_Init();
  MX_USART3_UART_Init();
  MX_DAC1_Init();
  /* USER CODE BEGIN 2 */
//		Stack_Size      EQU     0x00000400 //
//		Stack_Size      EQU     0x0000FF00
	AD9959_Init();
	//HAL_Delay(100);     											//AD9959初始化
	LED_Init();																//屏幕初始化 初始化LED引脚
	SDRAM_Initialization_Sequence(&hsdram1);	// 配置SDRAM相关时序和控制方式	
	LCD_RGB_Init();														// 初始化屏幕
	Touch_Init();															// 触摸屏初始化
	DWT_Init();         											//使时钟完全和CPU同频，防止延时会不准或失效
	si5351_init(SI5351_CRYSTAL_LOAD_10PF,0, 0);	 //si5351初始化
	PE43703_GPIO_Init();
//	ADS13_PowerOnInit();                      //ADS131A04	
	ADF4351Init();                              //ADF4351
	RDA5820_Init();
	si5351_set_ms_source(SI5351_CLK0, SI5351_PLLA); // CLK0 实际接到 TIM3_CH1，作为 ADC 外部触发时钟源。
  si5351_set_ms_source(SI5351_CLK1, SI5351_PLLB);
	my_si5351_set_freq(10.24, SI5351_CLK0); // 1.024MHz / 10 = 102.4kHz，配合 4096 点 FFT 时频率分辨率正好是 25Hz。
  my_si5351_set_freq(1, SI5351_CLK1);
	
	SI5351_CLKIN10M_Output25M(SI5351_CLK1);
	HAL_Delay(10); // 等待 Si5351 的 PLL 锁相环彻底稳定
	HAL_TIM_Base_Start(&htim3);
	
	//ADC校准！
	HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
	HAL_ADCEx_Calibration_Start(&hadc2, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
	// ADC DMA 统一由 MY_Get_Vol_double_ADC() 内部启动与回收，避免重复启动导致状态混乱。
	//DMA使能
//	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
//  HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 373);

	//AD9959_Start2ASK(100000000);
	//AD9959_Start2FSK(40000);
	//AD9959_Start2PSK(40000);
	//AD9959_StartAM(100000);
	//AD9959_StartFM(100000);
	//RDA5820_FM_TX_Set(80000,75);
  //AD9959_setsine(CH3, 10000, 820, 0);
//	RDA5820_FM_TX_Set2Gain(80000, 45, 0, 3);
//	AD9959_setsine(CH1, 10000, 410, 0);
//	AD9959_setsine(CH3, 30000000, 820, 0);
//	HAL_GPIO_WritePin(Relay_1_GPIO_Port,Relay_1_Pin,1); //1 FM   0 AM
//	HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,0);
//	AD9959_setsine(CH1, 110000000, 520, 0);
//	HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,1);
//	HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,0);

//AM
//	  AD9959_setsine(CH3, 10000, 1023, 0);//输出基带
//	  AD9959_setsine(CH2, 110300000, 230, 0);   //输出载波
//		HAL_GPIO_WritePin(Relay_1_GPIO_Port,Relay_1_Pin,0);                               //0 AM 1 FM
//		HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,0);                               //1 SK 0 M
//		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,1);
//		HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
//		HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 300);
//		PE43703_WriteDouble(15);

//FM
//	AD9959_setsine(CH1, 10000, 845, 0);
//	AD9959_setsine(CH3, 30000000, 500, 0);
//	HAL_GPIO_WritePin(Relay_1_GPIO_Port,Relay_1_Pin,1);                               //0 AM 1 FM
//	HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,0);                               //1 SK 0 M
//	HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,1);
//  RDA5820_FM_TX_Set2Gain(80000, 39, 0, 3);
//	PE43703_WriteDouble(5);
//FSK
//    AD9959_Start2FSK_Config(110000000, 10000, 40000);//输出
//    HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,1);
//		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,0);
//	  PE43703_WriteDouble(5);

//ASK
//		AD9959_Start2ASK_Config(110000000,0,20000);
//    HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,1);
//		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,0);
//	  PE43703_WriteDouble(10);
		
//PSK
//		AD9959_Start2PSK_Config(110000000,180,20000);
//    HAL_GPIO_WritePin(Relay_2_GPIO_Port,Relay_2_Pin,1);
//		HAL_GPIO_WritePin(Relay_3_GPIO_Port,Relay_3_Pin,0);
//	  PE43703_WriteDouble(10);
		
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	//AD9959_setsine(CH1,1000000,1023,0);
  while (1)
  {		
		//LED1_Toggle;
    //printf("before delay\r\n");
    //HAL_Delay(1000);
    //printf("after delay\r\n");
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

//	  /* UART3 极简通信调试请放到 StartTask05 中调用 SendLine/ReceiveLine。 */
//	  HAL_Delay(1);
  
	}
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 10;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief Peripherals Common Clock Configuration
  * @retval None
  */
void PeriphCommonClock_Config(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

  /** Initializes the peripherals clock
  */
  PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInitStruct.PLL2.PLL2M = 2;
  PeriphClkInitStruct.PLL2.PLL2N = 16;
  PeriphClkInitStruct.PLL2.PLL2P = 2;
  PeriphClkInitStruct.PLL2.PLL2Q = 2;
  PeriphClkInitStruct.PLL2.PLL2R = 2;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_3;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_PLL2;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0xC0000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_16MB;
  MPU_InitStruct.SubRegionDisable = 0x0;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_ENABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER1;
  MPU_InitStruct.BaseAddress = 0x24000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_128KB;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL1;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM17 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */
	//定时器中断
	if(htim==&htim2)
	{		
		/* 步骤1：TIM2 已配置为10kHz，进入本分支就代表到达1个10kbps码元边界。
		 * 步骤2：这里只转发给AD9959轻量tick，tick内部只翻转P0，不写SPI寄存器、不调用IO_Update。
		 * 步骤3：调制启停状态由AD9959_Start2ASK/Start2FSK/Start2PSK/StopModulation维护。 */
		AD9959_ModulationTick_10kHz();
	}
	if(htim==&htim4) //5120Hz
	{
		/* 步骤1：TIM4 在本轮固定作为 ADS131A04 一键采集函数的专用采样节拍。
		 * 步骤2：这里只做回调转发，不把 ADS 的具体采样状态机塞进 main.c，方便后续继续集中维护在 ADS131A0x 模块。 */
		ADS131A04_TIM4_Callback();
	}
	
	if(htim==&htim7)                  //基础扫频
	{	
	 Sao_count7++;
	 if(Sao_count7%(Sao_time*25)==0)
		 {
        /* TIM7 每到一个节拍就累加一次待处理步数，避免 1-bit 标志位丢步。 */
        Fre_flag7++;				 
		    Sao_count7=0;	 
	   }
	}
  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM17)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
