/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lvgl.h"
#include "led.h"
#include "touch_800x480.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"

// #include "lv_demo_music.h"

// FFT
#include "adc.h"
#include "MY_IQ.h"
#include "My_fft.h"
#include "MY_IQ_FFT.h"
#include "ADS131A04_EVB.h"
#include "ADF4351.h"
// GUI
#include "pw.h"
#include "gui_guider.h"
#include "events_init.h"
#include "custom.h"
#include "SHOW_WAVE_LCD.h"
#include "DADIAN_LCD.h"
#include "My_AD9959_LCE.h"
#include "Modulasion_LCD.h"
#include "Uart_Link/uart_link.h"

// FATFS
#include "fatfs.h"

//TIM
#include "MY_I2C.h"
#include "si5351.h"             //时钟


//#define ui (&guider_ui)
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
lv_ui guider_ui;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for ledTask02 */
osThreadId_t ledTask02Handle;
const osThreadAttr_t ledTask02_attributes = {
  .name = "ledTask02",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for uartTask03 */
osThreadId_t uartTask03Handle;
const osThreadAttr_t uartTask03_attributes = {
  .name = "uartTask03",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for printfTask04 */
osThreadId_t printfTask04Handle;
const osThreadAttr_t printfTask04_attributes = {
  .name = "printfTask04",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityLow1,
};
/* Definitions for myTask05 */
osThreadId_t myTask05Handle;
const osThreadAttr_t myTask05_attributes = {
  .name = "myTask05",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityLow1,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);
void StartTask04(void *argument);
void StartTask05(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationTickHook(void);

/* USER CODE BEGIN 3 */
void vApplicationTickHook(void)
{
  /* This function will be called by each tick interrupt if
  configUSE_TICK_HOOK is set to 1 in FreeRTOSConfig.h. User code can be
  added here, but the tick hook is called from an interrupt context, so
  code must not attempt to block, and only the interrupt safe FreeRTOS API
  functions can be used (those that end in FromISR()). */
  lv_tick_inc(1);
}
/* USER CODE END 3 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* 步骤1：创建全局 LVGL 互斥锁。
   * 目的：避免 mutex_id 只有定义没有创建，导致后续 osMutexAcquire(NULL, ...) 变成无效保护。 */
  mutex_id = osMutexNew(&Thread_Mutex_attr);
  if (mutex_id == NULL)
  {
    Error_Handler();
  }
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of ledTask02 */
  ledTask02Handle = osThreadNew(StartTask02, NULL, &ledTask02_attributes);

  /* creation of uartTask03 */
  uartTask03Handle = osThreadNew(StartTask03, NULL, &uartTask03_attributes);

  /* creation of printfTask04 */
  printfTask04Handle = osThreadNew(StartTask04, NULL, &printfTask04_attributes);

  /* creation of myTask05 */
  myTask05Handle = osThreadNew(StartTask05, NULL, &myTask05_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief  Function implementing the defaultTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  uint32_t time;
  // LVGL图形库初始化三件套
  lv_init();							// 初始化LVGL核心库	 （内存管理、内部变量等）
  lv_port_disp_init();		// 初始化显示驱动接口（配置帧缓冲区、注册刷新回调）
  lv_port_indev_init();		// 初始化输入设备接口（注册触摸屏/编码器驱动）
  //
  //	// 用户界面初始化
  setup_ui(&guider_ui);   // 创建UI组件（按钮/标签/列表等，通常由GUI设计工具生成）
  events_init(&guider_ui);// 绑定事件处理器（如按钮点击、滑块拖动等回调函数）
	custom_init(&guider_ui);

  /* Infinite loop */
  while (1)
  {
    // === 临界区开始（保护LVGL操作）===
    osMutexAcquire(mutex_id, osWaitForever); // 获取互斥锁（防止多任务冲突）
    /* LVGL核心处理（必须在所有任务中周期性调用）*/
    lv_task_handler(); // 执行重绘/动画/事件分发（耗时操作，建议5-30ms调用一次）
                       // 注意：任何LVGL API调用（如lv_label_set_text）都需要类似的锁保护
    /* 触摸输入采集 */
    Touch_Scan(); // 读取触摸控制器数据（如I2C通讯）
                  // 实际触摸事件通过lv_port_indev_init注册的回调注入LVGL
    // === 临界区结束 ===
    osMutexRelease(mutex_id); // 释放互斥锁（允许其他任务访问共享资源）
    /* 周期延时（关键性能参数）*/
    osDelay(LV_DISP_DEF_REFR_PERIOD); // 延时不能小于 LV_DISP_DEF_REFR_PERIOD，否则会闪烁，另外触摸扫描的延时也不能太低
    // 保持屏幕刷新率稳定（典型值30ms≈33FPS） 20ms很舒服   1000/20=50帧
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTask02 */
/**
 * @brief Function implementing the ledTask02 thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */
  /* Infinite loop */

  for (;;)
  {
    LED1_Toggle;

    osDelay(1000);
  }
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
 * @brief Function implementing the uartTask03 thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  /* Infinite loop */
  // 记得修改点数
  for (;;)
  {
    /* 步骤1：只把 LVGL 交互服务放进全局锁。
     * 目的：这些服务会访问按钮、输入框、弹窗等 LVGL 对象，必须和 lv_task_handler() 互斥。 */
    osMutexAcquire(mutex_id, osWaitForever);
    /* 先处理 screen_1_1 的打点页交互：
     * 目的：保证频率/衰减的 +/- 和确认按钮能被及时轮询绑定与响应。 */
    DADIAN_UI_Service(); // 打点页的频率步进、衰减步进、确认下发和提示弹窗都在这里维护
    /* 再处理 screen_1_3 的 AD9959 扫频交互：
     * 目的：避免 Show_wave() 采样等待较长时，导致“确认按下后很久才开始扫频”。 */
    AD9959_UI_Service(); // AD9959 设置页的按钮绑定、参数联动、扫频启停都在这里轮询维护
    /* 再处理 screen_1_4 的调制控制交互：
     * 1. AM/FM 的 CH1 调制正弦输出、ASK/FSK/PSK 的 CH0 profile 调制都在这里接收确认下发。
     * 2. 离开调制页时自动停止本页启动的输出，避免页面切走后 AD9959 仍在后台调制。 */
    Modulasion_LCD_UI_Service();
    osMutexRelease(mutex_id);

    /* 步骤2：检测页波形显示放到锁外调用。
     * 说明：Show_wave() 内部会自己短暂加锁访问 LVGL，ADC 等待阶段不再占住全局锁。 */
    Show_wave();

    osDelay(5);
  }
  /* USER CODE END StartTask03 */
}

/* USER CODE BEGIN Header_StartTask04 */
/**
 * @brief Function implementing the printfTask04 thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTask04 */
void StartTask04(void *argument)
{
  /* USER CODE BEGIN StartTask04 */
  /* Infinite loop */
	//==============FATFS测试	
	osDelay(100); //缓冲
	printf("System Boot: Mounting SD Card globally...\r\n");
	lv_fs_fatfs_init(); 	//
	FRESULT res = f_mount(&SDFatFS, (const TCHAR*)SDPath, 1); //立即挂载
	if(res != FR_OK)
	{
    printf("Global Mount Failed! Error: %d\r\n", res);
    while(1); 					// 如果连卡都挂载不上，直接死循环卡住，别往下走了
	}
	printf("Global Mount OK!\r\n");
//	test_write();
//	test_read();
	
//show_sd_image();
	
//	fatfs_adc_write_txt_data_test();
//	fatfs_adc_read_txt_data_test();
	
//  fatfs_save_bin_test();
//	fatfs_read_bin_test();
	 
//    fatfs_save_bin_ADC();  
//    fatfs_read_bin_ADC(); 
	for (;;)
  {
    //fatfs_adc_write_txt_data_test();
    osDelay(1000);
	
	//	printf("ok\r\n");
	//fatfs_adc_write_txt_data_test();
	//osDelay(500);
	//fatfs_adc_read_txt_data_test();  //txt文件
//	fatfs_save_bin_test();
//	osDelay(500);
//	fatfs_read_bin_test();
  }
  /* USER CODE END StartTask04 */
}

/* USER CODE BEGIN Header_StartTask05 */
/**
 * @brief Function implementing the myTask05 thread.
 * @param argument: Not used
 * @retval None
 */


/* USER CODE END Header_StartTask05 */
void StartTask05(void *argument)
{
  /* USER CODE BEGIN StartTask05 */
  for (;;)
  {	
		/*
		 * 步骤1：把 UART3 接收和 label_5 更新统一交给 Uart_Link 模块。
		 * 步骤2：函数内部会判断当前活动页面是否为 screen_1_1，并在互斥锁保护下直接更新 label。
		 * 步骤3：不在 screen_1_1 时，本行数据直接丢弃，不打印、不更新，避免其它页面被串口调试干扰。
		 */
		//(void)UART_Link_ReceiveLineToLabel(guider_ui.screen_1_1,guider_ui.screen_1_1_label_5);
		osDelay(20);		
		
  }
  /* USER CODE END StartTask05 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

