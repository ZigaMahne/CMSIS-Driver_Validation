/*---------------------------------------------------------------------------
 * Copyright (c) 2026 Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *---------------------------------------------------------------------------*/

#ifndef MX_DEVICE_H_
#define MX_DEVICE_H_

#include "stm32f4xx_hal.h"
#include "I2C_Server_Config.h"

// Board configuration consumed by the CMSIS-Driver STM32 I2C shim.
#define MX_DEVICE_VERSION          0x01000000U

#if I2C_SERVER_DRV_NUM == 3
#define MX_I2C3                    1
#define MX_I2C3_PERIPH_CLOCK_FREQ  16000000U
#define MX_I2C3_SCL_GPIOx          GPIOA
#define MX_I2C3_SCL_GPIO_Pin       GPIO_PIN_8
#define MX_I2C3_SCL_GPIO_AF        GPIO_AF4_I2C3
#define MX_I2C3_SCL_GPIO_PuPd      GPIO_NOPULL
#define MX_I2C3_SCL_GPIO_Speed     GPIO_SPEED_FREQ_VERY_HIGH
#define MX_I2C3_SDA_GPIOx          GPIOC
#define MX_I2C3_SDA_GPIO_Pin       GPIO_PIN_9
#define MX_I2C3_SDA_GPIO_AF        GPIO_AF4_I2C3
#define MX_I2C3_SDA_GPIO_PuPd      GPIO_NOPULL
#define MX_I2C3_SDA_GPIO_Speed     GPIO_SPEED_FREQ_VERY_HIGH
#elif I2C_SERVER_DRV_NUM == 1
#define MX_I2C1                    1
#define MX_I2C1_PERIPH_CLOCK_FREQ  16000000U
#define MX_I2C1_SCL_GPIOx          GPIOB
#define MX_I2C1_SCL_GPIO_Pin       GPIO_PIN_8
#define MX_I2C1_SCL_GPIO_AF        GPIO_AF4_I2C1
#define MX_I2C1_SCL_GPIO_PuPd      GPIO_NOPULL
#define MX_I2C1_SCL_GPIO_Speed     GPIO_SPEED_FREQ_VERY_HIGH
#define MX_I2C1_SDA_GPIOx          GPIOB
#define MX_I2C1_SDA_GPIO_Pin       GPIO_PIN_9
#define MX_I2C1_SDA_GPIO_AF        GPIO_AF4_I2C1
#define MX_I2C1_SDA_GPIO_PuPd      GPIO_NOPULL
#define MX_I2C1_SDA_GPIO_Speed     GPIO_SPEED_FREQ_VERY_HIGH
#else
#error The STM32F429I-DISC1 board layer supports I2C server instances 1 and 3.
#endif

#endif
