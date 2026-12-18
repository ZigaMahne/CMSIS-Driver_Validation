/******************************************************************************
 * @file     vio_STM32F429I.c
 * @brief    Virtual I/O implementation for board STM32F429I-DISC1
 * @note     Adapted for I2C Server synchronization and status signals.
 * @version  V1.0.0
 * @date     9. October 2024
 ******************************************************************************/
/*
 * Copyright (c) 2024 Arm Limited (or its affiliates).
 * All rights reserved.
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
 */

// Source: Open-CMSIS-Pack/STM32F429I-DISC1_BSP, CMSIS/Driver/vio_STM32F429I-DISC1.c
/*! \page vio_STM32F429I-DISC1 Physical I/O Mapping

The table below lists the physical I/O mapping of this CMSIS-Driver VIO implementation.

| Virtual I/O     | Variable        | Board signal        | Pin
|:----------------|:----------------|:--------------------|:-----
| VIO_DUT_READY   | vioSignalIn.16  | DUT_READY input     | PC11
| VIO_SERVER_SYNC | vioSignalOut.17 | SERVER_SYNC output  | PC12
| vioLED0         | vioSignalOut.0  | Error LED (LD4)     | PG14
| vioLED1         | vioSignalOut.1  | Ready LED (LD3)     | PG13
*/

#include "main.h"
#include "I2C_Server_Config.h"
#include "GPIO_STM32.h"

// VIO input, output definitions
#ifndef VIO_VALUE_NUM
#define VIO_VALUE_NUM           5U              // Number of values
#endif

// VIO input, output variables
static uint32_t vioSignalIn             __USED; // Memory for incoming signal
static uint32_t vioSignalOut            __USED; // Memory for outgoing signal
static int32_t  vioValue[VIO_VALUE_NUM] __USED; // Memory for value used in vioGetValue/vioSetValue

static bool initialized;

typedef struct {
  uint32_t       vioSignal;
  ARM_GPIO_Pin_t pin;
} pinCfg_t;

static const pinCfg_t outputCfg[] = {
  { VIO_SERVER_SYNC, GPIO_PIN_ID_PORTC(12) },
  { vioLED1,         GPIO_PIN_ID_PORTG(13) },
#if I2C_SERVER_ERROR_LED
  { vioLED0,         GPIO_PIN_ID_PORTG(14) },
#endif
};

#define DUT_READY_PIN GPIO_PIN_ID_PORTC(11)

static ARM_DRIVER_GPIO *const pGPIODrv = &Driver_GPIO0;

// vioInit has no return value. Let the server check the GPIO setup result.
bool Board_VIO_Initialized (void) {
  return initialized;
}

void vioInit (void) {
  initialized = false;
  vioSignalIn  = 0U;
  vioSignalOut = 0U;

  for (uint32_t n = 0U; n < VIO_VALUE_NUM; n++) {
    vioValue[n] = 0;
  }

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();

  for (uint32_t n = 0U; n < (sizeof(outputCfg) / sizeof(outputCfg[0])); n++) {
    ARM_GPIO_Pin_t pin = outputCfg[n].pin;
    if (pGPIODrv->Setup(pin, NULL) != ARM_DRIVER_OK ||
        pGPIODrv->SetOutputMode(pin, ARM_GPIO_PUSH_PULL) != ARM_DRIVER_OK ||
        pGPIODrv->SetPullResistor(pin, ARM_GPIO_PULL_NONE) != ARM_DRIVER_OK) {
      return;
    }
    // Set the inactive level before enabling the output to avoid a false handshake.
    pGPIODrv->SetOutput(pin, 0U);
    if (pGPIODrv->SetDirection(pin, ARM_GPIO_OUTPUT) != ARM_DRIVER_OK) {
      return;
    }
  }

  // An unconnected DUT must not start a transfer.
  if (pGPIODrv->Setup(DUT_READY_PIN, NULL) != ARM_DRIVER_OK ||
      pGPIODrv->SetPullResistor(DUT_READY_PIN, ARM_GPIO_PULL_DOWN) != ARM_DRIVER_OK ||
      pGPIODrv->SetDirection(DUT_READY_PIN, ARM_GPIO_INPUT) != ARM_DRIVER_OK) {
    return;
  }
  initialized = true;
}

void vioSetSignal (uint32_t mask, uint32_t signal) {
  vioSignalOut = (vioSignalOut & ~mask) | (mask & signal);

  for (uint32_t n = 0U; n < (sizeof(outputCfg) / sizeof(outputCfg[0])); n++) {
    if ((mask & outputCfg[n].vioSignal) != 0U) {
      pGPIODrv->SetOutput(outputCfg[n].pin, (signal & outputCfg[n].vioSignal) != 0U);
    }
  }
}

uint32_t vioGetSignal (uint32_t mask) {
  if ((mask & VIO_DUT_READY) != 0U) {
    vioSignalIn = pGPIODrv->GetInput(DUT_READY_PIN) ? VIO_DUT_READY : 0U;
  }
  return (vioSignalIn & mask);
}

// The board has no analog VIO channels. Keep the values in memory.
void vioSetValue (uint32_t id, int32_t value) {
  if (id < VIO_VALUE_NUM) {
    vioValue[id] = value;
  }
}

int32_t vioGetValue (uint32_t id) {
  return (id < VIO_VALUE_NUM) ? vioValue[id] : 0;
}
