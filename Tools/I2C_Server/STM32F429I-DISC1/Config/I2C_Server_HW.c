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
 * Title:       I2C Server hardware support
 *
 * -----------------------------------------------------------------------------
 */

// STM32F429I-DISC1 synchronization and status signals.
#include "main.h"
#include "I2C_Server_Config.h"

bool Board_DutReady (void) {
  return vioGetSignal(VIO_DUT_READY) != 0U;
}

void Board_Sync (bool high) {
  vioSetSignal(VIO_SERVER_SYNC, high ? VIO_SERVER_SYNC : 0U);
}

void Board_SetReady (bool ready) {
  vioSetSignal(vioLED1, ready ? vioLEDon : vioLEDoff);
}

void Board_SetError (bool error) {
#if I2C_SERVER_ERROR_LED
  vioSetSignal(vioLED0, error ? vioLEDon : vioLEDoff);
#else
  (void)error;
#endif
}

bool I2C_Server_PinsInitialize (void) {
  vioInit();
  return Board_VIO_Initialized();
}
