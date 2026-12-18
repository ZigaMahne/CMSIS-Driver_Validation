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
 * Title:       I2C Server configuration file
 *
 * -----------------------------------------------------------------------------
 */

#ifndef I2C_SERVER_CONFIG_H_
#define I2C_SERVER_CONFIG_H_

#ifdef CMSIS_target_header
#include CMSIS_target_header
#endif

//-------- <<< Use Configuration Wizard in Context Menu >>> --------------------
//------ With VS Code: Open Preview for Configuration Wizard -------------------

// <h> I2C Server
// <q> Use board-specific I2C support and VIO synchronization
// <i> Disable to use CMSIS-Driver GPIO for synchronization and bus recovery.
#ifndef I2C_SERVER_BOARD_HW
#define I2C_SERVER_BOARD_HW     0
#endif
// <q> Check STOP after Slave writes
// <i> Enable only if the Board Layer implements Board_Stops().
#ifndef I2C_SERVER_CHECK_STOP
#define I2C_SERVER_CHECK_STOP   0
#endif

#if defined(CMSIS_DRIVER_I2C)
#define I2C_SERVER_DEFAULT_DRV  CMSIS_DRIVER_I2C
#elif defined(ARDUINO_UNO_I2C)
#define I2C_SERVER_DEFAULT_DRV  ARDUINO_UNO_I2C
#else
#define I2C_SERVER_DEFAULT_DRV  0
#endif

// <y> Driver_I2C#
// <i> Select the I2C driver instance supplied by the Board Layer.
#define I2C_SERVER_DRV_NUM      I2C_SERVER_DEFAULT_DRV
// <y> Driver_GPIO#
// <i> Used only with the default GPIO implementation.
#define I2C_SERVER_GPIO_NUM     0

// <o> Server command address <0x08-0x77>
#define I2C_SERVER_ADDRESS      0x50U
// <o> DUT address when the Server is Master <0x08-0x77>
#define I2C_DUT_ADDRESS         0x30U
// <o> Synchronization timeout (ms) <100-10000>
#define I2C_SYNC_TIMEOUT_MS     2000U
// <o> Transfer timeout (ms) <100-5000>
#define I2C_TIMEOUT_MS          1000U
// <o> Maximum SDA hold time during bus recovery (ms) <10-500>
#define I2C_SERVER_HOLD_MS      100U
// <q> Indicate faults on the error LED
#define I2C_SERVER_ERROR_LED    1
// </h>

#if I2C_SERVER_BOARD_HW
// The board header supplies VIO_DUT_READY, VIO_SERVER_SYNC and Board_VIO_Initialized().
#ifndef I2C_SERVER_BOARD_HEADER
#define I2C_SERVER_BOARD_HEADER "main.h"
#endif
#define I2C_SERVER_READY_LED    vioLED1
#define I2C_SERVER_FAULT_LED    vioLED0
#else
#define I2C_SERVER_READY_LED    vioLED0
#define I2C_SERVER_FAULT_LED    vioLED1

// Override these GPIO identifiers here or in the board header.
#ifndef I2C_DUT_READY_PIN
#define I2C_DUT_READY_PIN       ARDUINO_UNO_D4
#endif
#ifndef I2C_SERVER_SYNC_PIN
#define I2C_SERVER_SYNC_PIN     ARDUINO_UNO_D5
#endif

// Use the physical I2C pins. PowerControl(FULL) must restore their I2C function.
#ifndef I2C_SCL_PIN
#define I2C_SCL_PIN             BOARD_I2C_SCL
#endif
#ifndef I2C_SDA_PIN
#define I2C_SDA_PIN             BOARD_I2C_SDA
#endif
#endif

#if I2C_SERVER_CHECK_STOP && !defined(I2C_SERVER_RX_STOP_COUNT)
#define I2C_SERVER_RX_STOP_COUNT() Board_Stops()
#endif

#if I2C_SERVER_ADDRESS < 8 || I2C_SERVER_ADDRESS > 0x77 || I2C_DUT_ADDRESS < 8 || I2C_DUT_ADDRESS > 0x77 || I2C_DUT_ADDRESS == I2C_SERVER_ADDRESS
#error Select distinct, non-reserved 7-bit addresses
#endif
#if !I2C_TIMEOUT_MS || I2C_SYNC_TIMEOUT_MS <= I2C_TIMEOUT_MS || !I2C_SERVER_HOLD_MS || I2C_SERVER_HOLD_MS >= I2C_TIMEOUT_MS
#error Check the transfer, handshake and recovery timeouts
#endif
#endif
