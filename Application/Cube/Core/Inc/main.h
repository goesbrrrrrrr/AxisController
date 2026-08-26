/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32g4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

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
#define SW4_Pin GPIO_PIN_4
#define SW4_GPIO_Port GPIOE
#define SW4_EXTI_IRQn EXTI4_IRQn
#define SW1_Pin GPIO_PIN_13
#define SW1_GPIO_Port GPIOC
#define SW1_EXTI_IRQn EXTI15_10_IRQn
#define SW2_Pin GPIO_PIN_14
#define SW2_GPIO_Port GPIOC
#define SW2_EXTI_IRQn EXTI15_10_IRQn
#define SW3_Pin GPIO_PIN_15
#define SW3_GPIO_Port GPIOC
#define SW3_EXTI_IRQn EXTI15_10_IRQn
#define RGB_D_Pin GPIO_PIN_9
#define RGB_D_GPIO_Port GPIOF
#define DRV_EN_A_Pin GPIO_PIN_10
#define DRV_EN_A_GPIO_Port GPIOF
#define CLK_A_Pin GPIO_PIN_0
#define CLK_A_GPIO_Port GPIOC
#define SPREAD_A_Pin GPIO_PIN_1
#define SPREAD_A_GPIO_Port GPIOC
#define INDEX_A_Pin GPIO_PIN_2
#define INDEX_A_GPIO_Port GPIOF
#define DIR_A_Pin GPIO_PIN_0
#define DIR_A_GPIO_Port GPIOA
#define STEP_A_Pin GPIO_PIN_1
#define STEP_A_GPIO_Port GPIOA
#define STEP_B_Pin GPIO_PIN_1
#define STEP_B_GPIO_Port GPIOB
#define CLK_B_Pin GPIO_PIN_7
#define CLK_B_GPIO_Port GPIOE
#define STBY_B_Pin GPIO_PIN_8
#define STBY_B_GPIO_Port GPIOE
#define DIR_B_Pin GPIO_PIN_9
#define DIR_B_GPIO_Port GPIOE
#define INDEX_B_Pin GPIO_PIN_10
#define INDEX_B_GPIO_Port GPIOE
#define SPREAD_B_Pin GPIO_PIN_11
#define SPREAD_B_GPIO_Port GPIOE
#define DRV_EN_B_Pin GPIO_PIN_12
#define DRV_EN_B_GPIO_Port GPIOE
#define DIAG_B_Pin GPIO_PIN_13
#define DIAG_B_GPIO_Port GPIOE
#define STBY_A_Pin GPIO_PIN_14
#define STBY_A_GPIO_Port GPIOE
#define PD_GOOD_Pin GPIO_PIN_15
#define PD_GOOD_GPIO_Port GPIOB
#define PD_CFG1_Pin GPIO_PIN_8
#define PD_CFG1_GPIO_Port GPIOD
#define PD_CFG2_Pin GPIO_PIN_9
#define PD_CFG2_GPIO_Port GPIOD
#define PD_CFG3_Pin GPIO_PIN_10
#define PD_CFG3_GPIO_Port GPIOD
#define DIAG_A_Pin GPIO_PIN_11
#define DIAG_A_GPIO_Port GPIOD
#define DCDC2_ENABLE_Pin GPIO_PIN_12
#define DCDC2_ENABLE_GPIO_Port GPIOD
#define DCDC1_ENABLE_Pin GPIO_PIN_13
#define DCDC1_ENABLE_GPIO_Port GPIOD
#define KEY0_Pin GPIO_PIN_15
#define KEY0_GPIO_Port GPIOD
#define CTRL_IN3_Pin GPIO_PIN_0
#define CTRL_IN3_GPIO_Port GPIOD
#define CTRL_IN4_Pin GPIO_PIN_1
#define CTRL_IN4_GPIO_Port GPIOD
#define CTRL_IN2_Pin GPIO_PIN_3
#define CTRL_IN2_GPIO_Port GPIOD
#define CTRL_IN5_Pin GPIO_PIN_4
#define CTRL_IN5_GPIO_Port GPIOD
#define CTRL_RED_Pin GPIO_PIN_5
#define CTRL_RED_GPIO_Port GPIOD
#define CTRL_GREEN_Pin GPIO_PIN_6
#define CTRL_GREEN_GPIO_Port GPIOD
#define TIMER_SYNC_IN_Pin GPIO_PIN_3
#define TIMER_SYNC_IN_GPIO_Port GPIOB
#define TIMER_SYNC_IN_EXTI_IRQn EXTI3_IRQn
#define TIMER_SYNC_OUT_Pin GPIO_PIN_4
#define TIMER_SYNC_OUT_GPIO_Port GPIOB
#define CTRL_IN1_Pin GPIO_PIN_9
#define CTRL_IN1_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
