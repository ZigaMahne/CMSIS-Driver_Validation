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

#ifndef I2C_SERVER_MAIN_H_
#define I2C_SERVER_MAIN_H_

#include <stdbool.h>
#include <stdint.h>
#include "RTE_Components.h"
#include CMSIS_device_header
#ifdef RTE_CMSIS_RTOS2
#include "cmsis_os2.h"
#endif

#include "cmsis_vio.h"
#include "I2C_Server_HW.h"

// Board-specific signals outside the standard VIO button and LED masks.
#define VIO_DUT_READY    (1U << 16)
#define VIO_SERVER_SYNC  (1U << 17)

bool Board_VIO_Initialized (void);

extern I2C_HandleTypeDef *const Board_I2C_Handle;

void Board_I2C_EnableIRQs (void);
void Board_I2C_DisableIRQs (void);

#endif
