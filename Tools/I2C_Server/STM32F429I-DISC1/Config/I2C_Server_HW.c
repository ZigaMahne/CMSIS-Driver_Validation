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

// STM32F429I-DISC1 synchronization and status pins.
#include "main.h"
#include "I2C_Server_Config.h"

bool Board_DutReady (void) {
  return HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_11) == GPIO_PIN_SET;
}

void Board_Sync (bool high) {
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Board_SetReady (bool ready) {
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_13, ready ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Board_SetError (bool error) {
#if I2C_SERVER_ERROR_LED
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_14, error ? GPIO_PIN_SET : GPIO_PIN_RESET);
#else
  (void)error;
#endif
}

bool I2C_Server_PinsInitialize (void) {
  __HAL_RCC_GPIOC_CLK_ENABLE();
  GPIO_InitTypeDef sync = { .Pin = GPIO_PIN_11, .Mode = GPIO_MODE_INPUT, .Pull = GPIO_PULLDOWN };
  HAL_GPIO_Init(GPIOC, &sync);
  Board_Sync(false);
  sync.Pin = GPIO_PIN_12;
  sync.Mode = GPIO_MODE_OUTPUT_PP;
  sync.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &sync);
  __HAL_RCC_GPIOG_CLK_ENABLE();
  GPIO_InitTypeDef led = { .Pin = GPIO_PIN_13, .Mode = GPIO_MODE_OUTPUT_PP };
#if I2C_SERVER_ERROR_LED
  led.Pin |= GPIO_PIN_14;
#endif
  HAL_GPIO_Init(GPIOG, &led);
  Board_SetReady(false);
  Board_SetError(false);
  return true;
}
