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

#include "I2C_Server_Config.h"
#include "I2C_Server_HW.h"
#include "cmsis_vio.h"
#ifdef DEBUG
#include <stdio.h>
#endif

#if I2C_SERVER_BOARD_HW

// The Board Layer provides the I2C, timing and bus recovery functions.
#include I2C_SERVER_BOARD_HEADER

bool I2C_Server_PinsInitialize (void) {
  vioInit();
  if (!Board_VIO_Initialized()) { return false; }
  Board_Sync(false);
  Board_SetReady(false);
  Board_SetError(false);
  return true;
}

bool Board_DutReady (void) {
  return (vioGetSignal(VIO_DUT_READY) & VIO_DUT_READY) != 0U;
}

void Board_Sync (bool high) {
  vioSetSignal(VIO_SERVER_SYNC, high ? VIO_SERVER_SYNC : 0U);
}

#else

#include "Driver_GPIO.h"
#include "cmsis_os2.h"

#define GPIO_Driver_Aux(n)  Driver_GPIO##n
#define GPIO_Driver_Name(n) GPIO_Driver_Aux(n)

extern ARM_DRIVER_GPIO GPIO_Driver_Name(I2C_SERVER_GPIO_NUM);
extern ARM_DRIVER_I2C  ARM_Driver_I2C_(I2C_SERVER_DRV_NUM);
static ARM_DRIVER_GPIO *const gpio = &GPIO_Driver_Name(I2C_SERVER_GPIO_NUM);
static ARM_DRIVER_I2C  *const i2c  = &ARM_Driver_I2C_(I2C_SERVER_DRV_NUM);

bool I2C_Server_PinsInitialize (void) {
  vioInit();
  Board_SetReady(false);
  Board_SetError(false);
  if (gpio->Setup(I2C_DUT_READY_PIN, NULL) != ARM_DRIVER_OK ||
      gpio->Setup(I2C_SERVER_SYNC_PIN, NULL) != ARM_DRIVER_OK ||
      gpio->SetPullResistor(I2C_DUT_READY_PIN, ARM_GPIO_PULL_DOWN) != ARM_DRIVER_OK ||
      gpio->SetDirection(I2C_DUT_READY_PIN, ARM_GPIO_INPUT) != ARM_DRIVER_OK ||
      gpio->SetOutputMode(I2C_SERVER_SYNC_PIN, ARM_GPIO_PUSH_PULL) != ARM_DRIVER_OK) {
    return false;
  }
  // Set the idle level before enabling the output.
  Board_Sync(false);
  return gpio->SetDirection(I2C_SERVER_SYNC_PIN, ARM_GPIO_OUTPUT) == ARM_DRIVER_OK;
}

bool Board_Start (ARM_DRIVER_I2C *drv) {
  return drv->PowerControl(ARM_POWER_FULL) == ARM_DRIVER_OK && Board_MasterSpeed(false);
}

void Board_Stop (ARM_DRIVER_I2C *drv) {
  (void)drv->PowerControl(ARM_POWER_OFF);
}

bool Board_MasterSpeed (bool fast) {
  uint32_t speed = fast ? ARM_I2C_BUS_SPEED_FAST : ARM_I2C_BUS_SPEED_STANDARD;
  return i2c->Control(ARM_I2C_BUS_SPEED, speed) == ARM_DRIVER_OK;
}

bool Board_BusIdle (void) {
  // Sample both lines without changing their peripheral function.
  return !i2c->GetStatus().busy && gpio->GetInput(I2C_SCL_PIN) && gpio->GetInput(I2C_SDA_PIN);
}

uint32_t Board_TimeMs (void) {
  uint32_t ticks = osKernelGetTickCount();
  uint32_t freq = osKernelGetTickFreq();
  return freq == 1000U ? ticks : (uint32_t)(((uint64_t)ticks * 1000U) / freq);
}

bool Board_DutReady (void) {
  return gpio->GetInput(I2C_DUT_READY_PIN) != 0U;
}

void Board_Sync (bool high) {
  gpio->SetOutput(I2C_SERVER_SYNC_PIN, high ? 1U : 0U);
}

// During bus recovery the driver is powered off. Leave SCL as an input
// and release SDA before restoring the I2C peripheral, even on timeout.
uint8_t Board_I2C_HoldSda (void) {
  if (gpio->Setup(I2C_SCL_PIN, NULL) != ARM_DRIVER_OK ||
      gpio->SetDirection(I2C_SCL_PIN, ARM_GPIO_INPUT) != ARM_DRIVER_OK ||
      gpio->Setup(I2C_SDA_PIN, NULL) != ARM_DRIVER_OK ||
      gpio->SetOutputMode(I2C_SDA_PIN, ARM_GPIO_OPEN_DRAIN) != ARM_DRIVER_OK) {
    return 0U;
  }
  gpio->SetOutput(I2C_SDA_PIN, 0U);
  if (gpio->SetDirection(I2C_SDA_PIN, ARM_GPIO_OUTPUT) != ARM_DRIVER_OK) { return 0U; }

  uint8_t clocks = 0U;
  uint32_t start = Board_TimeMs();
  uint32_t previous = gpio->GetInput(I2C_SCL_PIN);
  Board_Sync(true);
  while (Board_DutReady() && clocks < 3U && Board_TimeMs() - start < I2C_SERVER_HOLD_MS) {
    uint32_t level = gpio->GetInput(I2C_SCL_PIN);
    if (!previous && level) { ++clocks; }
    previous = level;
  }
  gpio->SetOutput(I2C_SDA_PIN, 1U);
  if (gpio->SetDirection(I2C_SDA_PIN, ARM_GPIO_INPUT) != ARM_DRIVER_OK) { return 0U; }
  return clocks;
}

#endif // I2C_SERVER_BOARD_HW

void Board_SetReady (bool ready) {
  vioSetSignal(I2C_SERVER_READY_LED, ready ? vioLEDon : vioLEDoff);
#ifdef DEBUG
  if (ready) { printf("I2C Server ready at 0x%02X\r\n", (unsigned)I2C_SERVER_ADDRESS); }
#endif
}

void Board_SetError (bool error) {
#if I2C_SERVER_ERROR_LED
  vioSetSignal(I2C_SERVER_FAULT_LED, error ? vioLEDon : vioLEDoff);
#else
  (void)error;
#endif
}
