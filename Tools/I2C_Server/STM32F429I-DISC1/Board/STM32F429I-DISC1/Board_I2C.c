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

// STM32F429I-DISC1 I2C clock configuration, DMA callbacks and STOP observation.
#include "main.h"

// RM0090, I2C_SR1. The final NACK in Slave Transmit suppresses STOPF.
// Only a received write ending in STOP contributes to this counter.
static volatile uint32_t stops;

// The shim re-enables buffer interrupts after each Slave transfer.
// Leave only event and error interrupts enabled for STOP, repeated START or NACK.
static void ReceiveComplete (I2C_HandleTypeDef *handle) {
  HAL_I2C_SlaveRxCpltCallback(handle);
  __HAL_I2C_DISABLE_IT(handle, I2C_IT_BUF);
}

static void TransmitComplete (I2C_HandleTypeDef *handle) {
  HAL_I2C_SlaveTxCpltCallback(handle);
  __HAL_I2C_DISABLE_IT(handle, I2C_IT_BUF);
}

static void ListenComplete (I2C_HandleTypeDef *handle) {
  HAL_I2C_ListenCpltCallback(handle);
  ++stops;
}

uint32_t Board_Stops (void) {
  return stops;
}

bool Board_MasterSpeed (bool fast) {
  // The legacy STM32F4 HAL expects hertz. Shim 1.5.0 passes the CMSIS
  // selector unchanged on this peripheral. Only reconfigure an idle bus.
  if (!Board_BusIdle() || HAL_I2C_GetState(Board_I2C_Handle) != HAL_I2C_STATE_READY) {
    return false;
  }
  Board_I2C_Handle->Init.ClockSpeed = fast ? 400000U : 100000U;
  return HAL_I2C_Init(Board_I2C_Handle) == HAL_OK;
}

bool Board_Start (ARM_DRIVER_I2C *drv) {
  Board_I2C_Handle->Init.ClockSpeed = 100000U;
  if (drv->PowerControl(ARM_POWER_FULL) != ARM_DRIVER_OK) { return false; }
  // HAL_I2C_MspInit cannot return an error. Require both DMA streams before listening.
  if (Board_I2C_Handle->hdmarx == NULL || Board_I2C_Handle->hdmatx == NULL) { return false; }
  if (HAL_I2C_RegisterCallback(Board_I2C_Handle, HAL_I2C_SLAVE_RX_COMPLETE_CB_ID, ReceiveComplete) != HAL_OK ||
      HAL_I2C_RegisterCallback(Board_I2C_Handle, HAL_I2C_SLAVE_TX_COMPLETE_CB_ID, TransmitComplete) != HAL_OK ||
      HAL_I2C_RegisterCallback(Board_I2C_Handle, HAL_I2C_LISTEN_COMPLETE_CB_ID, ListenComplete) != HAL_OK) {
    return false;
  }
  Board_I2C_EnableIRQs();
  return true;
}

void Board_Stop (ARM_DRIVER_I2C *drv) {
  Board_I2C_DisableIRQs();
  (void)drv->PowerControl(ARM_POWER_OFF);
}
