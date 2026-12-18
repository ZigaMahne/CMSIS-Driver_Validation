/*
 * Copyright (c) 2015-2025 Arm Limited. All rights reserved.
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
 * $Revision:   V2.0.0
 *
 * Project:     CMSIS-Driver Validation
 * Title:       Inter-Integrated Circuit (I2C) driver validation 
 *              configuration file
 *
 * -----------------------------------------------------------------------------
 */

#ifndef DV_I2C_CONFIG_H_
#define DV_I2C_CONFIG_H_

#include CMSIS_target_header

//-------- <<< Use Configuration Wizard in Context Menu >>> --------------------
//------ With VS Code: Open Preview for Configuration Wizard -------------------

// <h> I2C
// <i> Inter-Integrated Circuit (I2C) driver validation configuration
// <o> Driver_I2C# <0-255>
// <i> Choose the Driver_I2C# instance to test.
// <i> For example to test Driver_I2C0 select 0.
#define DRV_I2C                         ARDUINO_UNO_I2C
// <q> Test communication with the I2C Server
#define I2C_SERVER_EN                   1
// <o> Server 7-bit address <0x08-0x77>
#define I2C_SERVER_ADDRESS              0x50U
// <o> DUT 7-bit address <0x08-0x77>
#define I2C_DUT_ADDRESS                 0x30U
// <o> Unused address for address NACK <0x08-0x77>
#define I2C_UNUSED_ADDRESS              0x43U
// <o> Data speed <0=>Standard (100 kHz) <1=>Fast (400 kHz) <2=>Both
#define I2C_SERVER_FAST                 0
// <o> Transfer timeout in milliseconds <100-5000>
#define I2C_TIMEOUT_MS                  1000U
// <o> Synchronization timeout in milliseconds <100-10000>
#define I2C_SYNC_TIMEOUT_MS             2000U
// <o> Largest basic transfer to test <32-1024>
#define I2C_BUFFER_SIZE                 1024U

// Select the CMSIS GPIO driver and board pin identifiers for Server mode.
// SCL and SDA are sampled only. The I2C driver owns their configuration.
#define I2C_GPIO_DRV                    0
#define I2C_DUT_READY_PIN               ARDUINO_UNO_D4
#define I2C_SERVER_SYNC_PIN             ARDUINO_UNO_D5
#define I2C_SCL_PIN                     BOARD_I2C_SCL
#define I2C_SDA_PIN                     BOARD_I2C_SDA

// <h> Tests
// <i> Enable / disable tests.
// <q> I2C_ServerIdentity
#define I2C_SERVER_IDENTITY_EN          1
// <q> I2C_MasterWrite
#define I2C_MASTER_WRITE_EN             1
// <q> I2C_MasterRead
#define I2C_MASTER_READ_EN              1
// <q> I2C_SlaveTransmit
#define I2C_SLAVE_TRANSMIT_EN           1
// <q> I2C_SlaveReceive
#define I2C_SLAVE_RECEIVE_EN            1
// <q> I2C_RoleSwitch
#define I2C_ROLE_SWITCH_EN              1
// <q> I2C_RepeatedStart
#define I2C_REPEATED_START_EN           1
// <q> I2C_AddressNack
#define I2C_ADDRESS_NACK_EN             0
// <q> I2C_ActiveAbort
#define I2C_ACTIVE_ABORT_EN             0
// <q> I2C_BusRecovery
#define I2C_BUS_RECOVERY_EN             1
// <q> I2C_GetCapabilities
#define I2C_GETCAPABILITIES_EN          1
// <q> I2C_Initialization
#define I2C_INITIALIZATION_EN           1
// <q> I2C_PowerControl
#define I2C_POWERCONTROL_EN             1
// <q> I2C_SetBusSpeed
#define I2C_SETBUSSPEED_EN              1
// <q> I2C_SetOwnAddress
#define I2C_SETOWNADDRESS_EN            1
// <q> I2C_BusClear
#define I2C_BUSCLEAR_EN                 1
// <q> I2C_AbortTransfer
#define I2C_ABORTTRANSFER_EN            1
// <q> I2C_CheckInvalidInit
#define I2C_CHECKINVALIDINIT_EN         1
// <q> I2C_GetVersion
#define I2C_GETVERSION_EN               1
// <q> I2C_GetStatus
#define I2C_GETSTATUS_EN                1
// <q> I2C_CheckInvalidParameter
#define I2C_CHECKINVALIDPARAMETER_EN    1
// <q> I2C_MasterBusy
#define I2C_MASTER_BUSY_EN              1
// <q> I2C_ServerProtocol
#define I2C_SERVER_PROTOCOL_EN          1
// </h>
// </h>

#endif /* DV_I2C_CONFIG_H_ */
