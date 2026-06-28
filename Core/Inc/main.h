/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2022 STMicroelectronics.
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
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "cmsis_os.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
extern osMutexId_t mutex_id;
/* 步骤1：暴露全局 LVGL 互斥锁属性，freertos.c 创建互斥锁时复用优先级继承配置。 */
extern const osMutexAttr_t Thread_Mutex_attr;

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define PE43703_DAT_Pin GPIO_PIN_5
#define PE43703_DAT_GPIO_Port GPIOB
#define AD9959_CS_Pin GPIO_PIN_9
#define AD9959_CS_GPIO_Port GPIOG
#define AD9959_SD1_Pin GPIO_PIN_5
#define AD9959_SD1_GPIO_Port GPIOD
#define AD9959_P3_Pin GPIO_PIN_4
#define AD9959_P3_GPIO_Port GPIOD
#define AD9959_REST_Pin GPIO_PIN_15
#define AD9959_REST_GPIO_Port GPIOA
#define PE43703_LE_Pin GPIO_PIN_6
#define PE43703_LE_GPIO_Port GPIOB
#define AD9959_UP_Pin GPIO_PIN_6
#define AD9959_UP_GPIO_Port GPIOD
#define AD9959_SD0_Pin GPIO_PIN_3
#define AD9959_SD0_GPIO_Port GPIOD
#define PE43703_CLK_Pin GPIO_PIN_7
#define PE43703_CLK_GPIO_Port GPIOB
#define AD9959_SD3_Pin GPIO_PIN_12
#define AD9959_SD3_GPIO_Port GPIOG
#define AD9959_P2_Pin GPIO_PIN_7
#define AD9959_P2_GPIO_Port GPIOD
#define ADF4351_OUTPUT_DATA_Pin GPIO_PIN_5
#define ADF4351_OUTPUT_DATA_GPIO_Port GPIOE
#define ADF4351_LE_Pin GPIO_PIN_4
#define ADF4351_LE_GPIO_Port GPIOE
#define ADF4351_CE_Pin GPIO_PIN_3
#define ADF4351_CE_GPIO_Port GPIOE
#define AD9959_SCLK_Pin GPIO_PIN_14
#define AD9959_SCLK_GPIO_Port GPIOG
#define AD9959_SD2_Pin GPIO_PIN_13
#define AD9959_SD2_GPIO_Port GPIOG
#define ADF4351_CLK_Pin GPIO_PIN_6
#define ADF4351_CLK_GPIO_Port GPIOE
#define ADS131A04_SCLK_Pin GPIO_PIN_12
#define ADS131A04_SCLK_GPIO_Port GPIOA
#define ADS131A04_CS_Pin GPIO_PIN_11
#define ADS131A04_CS_GPIO_Port GPIOA
#define AD9959_P1_Pin GPIO_PIN_7
#define AD9959_P1_GPIO_Port GPIOG
#define AD9959_P0_Pin GPIO_PIN_3
#define AD9959_P0_GPIO_Port GPIOG
#define AD9959_PDC_Pin GPIO_PIN_2
#define AD9959_PDC_GPIO_Port GPIOG
#define Relay_2_Pin GPIO_PIN_1
#define Relay_2_GPIO_Port GPIOC
#define Relay_3_Pin GPIO_PIN_6
#define Relay_3_GPIO_Port GPIOA
#define SI5351_SDA_Pin GPIO_PIN_7
#define SI5351_SDA_GPIO_Port GPIOA
#define Relay_1_Pin GPIO_PIN_2
#define Relay_1_GPIO_Port GPIOB
#define RDA5820_SCL_Pin GPIO_PIN_12
#define RDA5820_SCL_GPIO_Port GPIOD
#define RDA5820_SDA_Pin GPIO_PIN_13
#define RDA5820_SDA_GPIO_Port GPIOD
#define AM_Direct_Pin GPIO_PIN_5
#define AM_Direct_GPIO_Port GPIOA
#define ADS131A04_DRDY_Pin GPIO_PIN_12
#define ADS131A04_DRDY_GPIO_Port GPIOB
#define ADS131A04_DIN_Pin GPIO_PIN_15
#define ADS131A04_DIN_GPIO_Port GPIOB
#define SI5351_SCL_Pin GPIO_PIN_3
#define SI5351_SCL_GPIO_Port GPIOA
#define ADS131A04_DOUT_Pin GPIO_PIN_14
#define ADS131A04_DOUT_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
