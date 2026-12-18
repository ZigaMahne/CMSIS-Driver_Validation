/*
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
 *
 * -----------------------------------------------------------------------------
 *
 * Project:     I2C Server
 * Title:       I2C Server hardware interface
 *
 * -----------------------------------------------------------------------------
 */

#ifndef I2C_SERVER_HW_H_
#define I2C_SERVER_HW_H_

#include <stdbool.h>
#include <stdint.h>
#include "Driver_I2C.h"

// Board interface used by the I2C Server.
bool     I2C_Server_PinsInitialize (void);
bool     Board_Start              (ARM_DRIVER_I2C *drv);
void     Board_Stop               (ARM_DRIVER_I2C *drv);
bool     Board_MasterSpeed        (bool fast);
bool     Board_BusIdle            (void);
uint32_t Board_TimeMs             (void);
bool     Board_DutReady           (void);
void     Board_Sync               (bool high);
uint8_t  Board_I2C_HoldSda        (void);
void     Board_SetReady           (bool ready);
void     Board_SetError           (bool error);

// Optional counter for boards that can detect STOP after a received write.
uint32_t Board_Stops              (void);

#endif  // I2C_SERVER_HW_H_
