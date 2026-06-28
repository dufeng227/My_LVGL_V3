/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file   fatfs.h
  * @brief  Header for fatfs applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __fatfs_H
#define __fatfs_H
#ifdef __cplusplus
 extern "C" {
#endif

#include "ff.h"
#include "ff_gen_drv.h"
#include "sd_diskio.h" /* defines SD_Driver as external */

/* USER CODE BEGIN Includes */
#include <stdint.h>
#include "lvgl.h"
/* USER CODE END Includes */

extern uint8_t retSD; /* Return value for SD */
extern char SDPath[4]; /* SD logical drive path */
extern FATFS SDFatFS; /* File system object for SD logical drive */
extern FIL SDFile; /* File object for SD */

void MX_FATFS_Init(void);

/* USER CODE BEGIN Prototypes */

void test_write(void);
void test_read(void);	

void show_sd_image(void);
void fatfs_adc_write_txt_data_test(void);
void fatfs_adc_read_txt_data_test(void);
void fatfs_save_bin_test(void);
void fatfs_read_bin_test(void);           //测试

/* 通用 BIN 读写接口（任意长度，内部使用 Signal_Data 分块缓存） */
FRESULT fatfs_save_bin(const float *src, uint32_t count, const char *filename);
FRESULT fatfs_read_bin(float *dst, uint32_t max_count, const char *filename, uint32_t *out_count);

void fatfs_save_bin_ADC(void); 
void fatfs_read_bin_ADC(void);            

/* USER CODE END Prototypes */
#ifdef __cplusplus
}
#endif
#endif /*__fatfs_H */
