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

#include "main.h"
#include "app_main.h"
#include "cmsis_os2.h"
#include "RTX_Config.h"
#include "MX_Device.h"

// The STM32 shim expects the HAL handle hi2cN and the vector table expects I2CN_*.
#define I2C_SYMBOL_(prefix, n, suffix) prefix##n##suffix
#define I2C_SYMBOL(prefix, n, suffix)  I2C_SYMBOL_(prefix, n, suffix)
#define SERVER_I2C(prefix, suffix)     I2C_SYMBOL(prefix, I2C_SERVER_DRV_NUM, suffix)

#define SCL_PORT SERVER_I2C(MX_I2C, _SCL_GPIOx)
#define SCL_PIN  SERVER_I2C(MX_I2C, _SCL_GPIO_Pin)
#define SDA_PORT SERVER_I2C(MX_I2C, _SDA_GPIOx)
#define SDA_PIN  SERVER_I2C(MX_I2C, _SDA_GPIO_Pin)
#define EV_IRQ   SERVER_I2C(I2C, _EV_IRQn)
#define ER_IRQ   SERVER_I2C(I2C, _ER_IRQn)

I2C_HandleTypeDef SERVER_I2C(hi2c, ) = {
  .Instance = SERVER_I2C(I2C, ),
  .Init = {
    .ClockSpeed = 100000U, .DutyCycle = I2C_DUTYCYCLE_2,
    .AddressingMode = I2C_ADDRESSINGMODE_7BIT, .DualAddressMode = I2C_DUALADDRESS_DISABLE,
    .GeneralCallMode = I2C_GENERALCALL_DISABLE, .NoStretchMode = I2C_NOSTRETCH_DISABLE
  }
};

I2C_HandleTypeDef *const Board_I2C_Handle = &SERVER_I2C(hi2c, );

#if OS_TICK_FREQ != 1000
#error The HAL time base requires a 1 kHz RTX tick
#endif

static uint32_t startup_cycles;
static uint32_t startup_ms;

// RTX owns SysTick. Use the core cycle counter only during HAL startup.
HAL_StatusTypeDef HAL_InitTick (uint32_t priority) {
  (void)priority;
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  startup_cycles = DWT->CYCCNT;
  return HAL_OK;
}

uint32_t HAL_GetTick (void) {
  osKernelState_t state = osKernelGetState();
  if (state == osKernelInactive || state == osKernelReady) {
    return (DWT->CYCCNT - startup_cycles) / (SystemCoreClock / 1000U);
  }
  return startup_ms + osKernelGetTickCount();
}

void SERVER_I2C(I2C, _EV_IRQHandler) (void) {
  HAL_I2C_EV_IRQHandler(Board_I2C_Handle);
}

void SERVER_I2C(I2C, _ER_IRQHandler) (void) {
  HAL_I2C_ER_IRQHandler(Board_I2C_Handle);
}

uint32_t Board_TimeMs (void) {
  return HAL_GetTick();
}

bool Board_BusIdle (void) {
  return __HAL_I2C_GET_FLAG(Board_I2C_Handle, I2C_FLAG_BUSY) == RESET &&
         HAL_GPIO_ReadPin(SCL_PORT, SCL_PIN) == GPIO_PIN_SET &&
         HAL_GPIO_ReadPin(SDA_PORT, SDA_PIN) == GPIO_PIN_SET;
}

void Board_I2C_EnableIRQs (void) {
  HAL_NVIC_ClearPendingIRQ(EV_IRQ);
  HAL_NVIC_ClearPendingIRQ(ER_IRQ);
  HAL_NVIC_EnableIRQ(ER_IRQ);
  HAL_NVIC_EnableIRQ(EV_IRQ);
}

void Board_I2C_DisableIRQs (void) {
  HAL_NVIC_DisableIRQ(EV_IRQ);
  HAL_NVIC_DisableIRQ(ER_IRQ);
}

void HAL_I2C_MspInit (I2C_HandleTypeDef *handle) {
  if (handle != Board_I2C_Handle) { return; }
#if I2C_SERVER_DRV_NUM == 3
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
#else
  __HAL_RCC_GPIOB_CLK_ENABLE();
#endif
  SERVER_I2C(__HAL_RCC_I2C, _CLK_ENABLE)();
  GPIO_InitTypeDef pin = { .Pin = SCL_PIN, .Mode = GPIO_MODE_AF_OD,
    .Pull = SERVER_I2C(MX_I2C, _SCL_GPIO_PuPd), .Speed = SERVER_I2C(MX_I2C, _SCL_GPIO_Speed),
    .Alternate = SERVER_I2C(MX_I2C, _SCL_GPIO_AF) };
  HAL_GPIO_Init(SCL_PORT, &pin);
  pin.Pin = SDA_PIN;
  pin.Pull = SERVER_I2C(MX_I2C, _SDA_GPIO_PuPd);
  pin.Speed = SERVER_I2C(MX_I2C, _SDA_GPIO_Speed);
  pin.Alternate = SERVER_I2C(MX_I2C, _SDA_GPIO_AF);
  HAL_GPIO_Init(SDA_PORT, &pin);
  HAL_NVIC_SetPriority(EV_IRQ, 1U, 0U);
  HAL_NVIC_SetPriority(ER_IRQ, 1U, 0U);
}

void HAL_I2C_MspDeInit (I2C_HandleTypeDef *handle) {
  if (handle != Board_I2C_Handle) { return; }
  SERVER_I2C(__HAL_RCC_I2C, _FORCE_RESET)();
  SERVER_I2C(__HAL_RCC_I2C, _RELEASE_RESET)();
  SERVER_I2C(__HAL_RCC_I2C, _CLK_DISABLE)();
  HAL_GPIO_DeInit(SCL_PORT, SCL_PIN);
  HAL_GPIO_DeInit(SDA_PORT, SDA_PIN);
}

uint8_t Board_I2C_HoldSda (void) {
  GPIO_InitTypeDef sda = { .Pin = SDA_PIN, .Mode = GPIO_MODE_OUTPUT_OD,
                           .Pull = GPIO_NOPULL, .Speed = GPIO_SPEED_FREQ_HIGH };
  GPIO_InitTypeDef scl = { .Pin = SCL_PIN, .Mode = GPIO_MODE_INPUT, .Pull = GPIO_NOPULL };
  HAL_GPIO_Init(SCL_PORT, &scl);
  HAL_GPIO_WritePin(SDA_PORT, SDA_PIN, GPIO_PIN_RESET);
  HAL_GPIO_Init(SDA_PORT, &sda);
  // Acknowledge the recovery request only after SDA has been driven low.
  Board_Sync(true);
  uint8_t clocks = 0U;
  uint32_t start = HAL_GetTick();
  GPIO_PinState previous = HAL_GPIO_ReadPin(SCL_PORT, SCL_PIN);
  while (Board_DutReady() && clocks < 3U && HAL_GetTick() - start < I2C_SERVER_HOLD_MS) {
    GPIO_PinState level = HAL_GPIO_ReadPin(SCL_PORT, SCL_PIN);
    if (previous == GPIO_PIN_RESET && level == GPIO_PIN_SET) { ++clocks; }
    previous = level;
  }
  HAL_GPIO_WritePin(SDA_PORT, SDA_PIN, GPIO_PIN_SET);
  return clocks;
}

int main (void) {
  SystemCoreClockUpdate();
  if (HAL_Init() != HAL_OK) { return -1; }
  startup_ms = HAL_GetTick();
  return app_main();
}
