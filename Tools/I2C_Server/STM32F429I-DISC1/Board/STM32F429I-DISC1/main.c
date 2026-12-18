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
#include "RTE_Device.h"
#include "I2C_Server_Config.h"
#include "RTX_Config.h"

#if (I2C_SERVER_DRV_NUM != 3) || !RTE_I2C3
#error The STM32F429I-DISC1 I2C Server requires I2C3
#endif

// STM32F429 DMA1 request mapping (RM0090).
#if !RTE_I2C3_RX_DMA || !RTE_I2C3_TX_DMA || \
    (RTE_I2C3_RX_DMA_NUMBER != 1) || (RTE_I2C3_RX_DMA_STREAM != 2) || (RTE_I2C3_RX_DMA_CHANNEL != 3) || \
    (RTE_I2C3_TX_DMA_NUMBER != 1) || (RTE_I2C3_TX_DMA_STREAM != 4) || (RTE_I2C3_TX_DMA_CHANNEL != 3)
#error I2C3 requires DMA1 Channel 3 on Stream 2 (RX) and Stream 4 (TX)
#endif

#if (RETARGET_STDIO_UART != 2) || !RTE_USART2 || !RTE_USART2_TX || !RTE_USART2_RX
#error STDIO requires USART2 with TX and RX enabled
#endif

// I2C3 pin definitions
#define SCL_PORT MX_I2C3_SCL_GPIOx
#define SCL_PIN  MX_I2C3_SCL_GPIO_Pin
#define SDA_PORT MX_I2C3_SDA_GPIOx
#define SDA_PIN  MX_I2C3_SDA_GPIO_Pin

I2C_HandleTypeDef hi2c3 = {
  .Instance = I2C3,
  .Init = {
    .ClockSpeed = 100000U, .DutyCycle = I2C_DUTYCYCLE_2,
    .AddressingMode = I2C_ADDRESSINGMODE_7BIT, .DualAddressMode = I2C_DUALADDRESS_DISABLE,
    .GeneralCallMode = I2C_GENERALCALL_DISABLE, .NoStretchMode = I2C_NOSTRETCH_DISABLE
  }
};

I2C_HandleTypeDef *const Board_I2C_Handle = &hi2c3;

// PowerControl initializes the UART before STDIO applies its line settings.
UART_HandleTypeDef huart2 = {
  .Instance = USART2,
  .Init = {
    .BaudRate = 115200U, .WordLength = UART_WORDLENGTH_8B,
    .StopBits = UART_STOPBITS_1, .Parity = UART_PARITY_NONE,
    .Mode = UART_MODE_TX_RX, .HwFlowCtl = UART_HWCONTROL_NONE,
    .OverSampling = UART_OVERSAMPLING_16
  }
};

#if !defined(RTE_CMSIS_RTOS2_RTX5) || (OS_TICK_FREQ != 1000U)
#error The HAL time base requires RTX5 with a 1 kHz tick
#endif

// Private variables
static DMA_HandleTypeDef hdma_i2c3_rx;
static DMA_HandleTypeDef hdma_i2c3_tx;
static uint32_t startup_cycles;
static uint32_t cycles_per_ms;
static uint32_t startup_ms;

extern int stdio_init (void);

// Private function prototypes
static HAL_StatusTypeDef SystemClock_Config (void);


// Main function
int32_t main (void) {

  // Hardware Abstraction Layer (HAL) initialization
  if (HAL_Init() != HAL_OK) { return -1; }

  // System initialization
  if (SystemClock_Config() != HAL_OK) { return -1; }
  SystemCoreClockUpdate();

  (void)stdio_init();                   /* Initialize STDIO */

  /* Preserve elapsed time when RTX5 takes over the HAL time base. */
  startup_ms = HAL_GetTick();
  startup_cycles = DWT->CYCCNT;

  return app_main();                    /* Execute application main */
}


/**
  * @brief Initialize the HAL time base without taking SysTick from RTX5.
  */
HAL_StatusTypeDef HAL_InitTick (uint32_t priority) {
  uint32_t cycles;

  (void)priority;
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  /* HAL calls this function again after switching from HSI to the PLL. */
  cycles = DWT->CYCCNT;
  if (cycles_per_ms != 0U) {
    startup_ms += (cycles - startup_cycles) / cycles_per_ms;
  }
  startup_cycles = cycles;
  cycles_per_ms = SystemCoreClock / 1000U;
  return HAL_OK;
}

/**
  * @brief Override the default HAL_GetTick function.
  * @retval Elapsed time in milliseconds.
  */
uint32_t HAL_GetTick (void) {
  osKernelState_t state = osKernelGetState();

  /* Use the core cycle counter until the kernel tick is available. */
  if (state == osKernelInactive || state == osKernelReady) {
    return startup_ms + (DWT->CYCCNT - startup_cycles) / cycles_per_ms;
  }
  return startup_ms + osKernelGetTickCount();
}


/**
  * @brief System Clock Configuration
  * @param  None
  * @retval HAL status
  */
static HAL_StatusTypeDef SystemClock_Config (void) {
  RCC_OscInitTypeDef oscillator = {0};
  RCC_ClkInitTypeDef clocks = {0};

  /* Configure the main internal regulator for 168 MHz. */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /* Configure the PLL using the 16 MHz internal oscillator. */
  oscillator.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  oscillator.HSIState = RCC_HSI_ON;
  oscillator.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  oscillator.PLL.PLLState = RCC_PLL_ON;
  oscillator.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  oscillator.PLL.PLLM = 10U;
  oscillator.PLL.PLLN = 210U;
  oscillator.PLL.PLLP = RCC_PLLP_DIV2;
  oscillator.PLL.PLLQ = 7U;
  if (HAL_RCC_OscConfig(&oscillator) != HAL_OK) { return HAL_ERROR; }

  /* Configure the CPU and AHB at 168 MHz, APB1 at 42 MHz and APB2 at 84 MHz. */
  clocks.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                     RCC_CLOCKTYPE_PCLK1  | RCC_CLOCKTYPE_PCLK2;
  clocks.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clocks.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clocks.APB1CLKDivider = RCC_HCLK_DIV4;
  clocks.APB2CLKDivider = RCC_HCLK_DIV2;
  return HAL_RCC_ClockConfig(&clocks, FLASH_LATENCY_5);
}


// USART2 uses interrupts for STDIO.
void USART2_IRQHandler (void) {
  HAL_UART_IRQHandler(&huart2);
}

void HAL_UART_MspInit (UART_HandleTypeDef *handle) {
  if (handle != &huart2) { return; }
#if (RTE_USART2_TX_ID == 1) || (RTE_USART2_RX_ID == 1)
  __HAL_RCC_GPIOA_CLK_ENABLE();
#endif
#if (RTE_USART2_TX_ID == 2) || (RTE_USART2_RX_ID == 2)
  __HAL_RCC_GPIOD_CLK_ENABLE();
#endif
  __HAL_RCC_USART2_CLK_ENABLE();

  GPIO_InitTypeDef pin = { .Pin = 1U << RTE_USART2_TX_BIT, .Mode = GPIO_MODE_AF_PP,
    .Pull = GPIO_PULLUP, .Speed = GPIO_SPEED_FREQ_LOW, .Alternate = GPIO_AF7_USART2 };
  HAL_GPIO_Init(RTE_USART2_TX_PORT, &pin);
  pin.Pin = 1U << RTE_USART2_RX_BIT;
  HAL_GPIO_Init(RTE_USART2_RX_PORT, &pin);

  // Give I2C3 and its DMA streams priority over STDIO.
  HAL_NVIC_SetPriority(USART2_IRQn, 2U, 0U);
  HAL_NVIC_ClearPendingIRQ(USART2_IRQn);
  HAL_NVIC_EnableIRQ(USART2_IRQn);
}

void HAL_UART_MspDeInit (UART_HandleTypeDef *handle) {
  if (handle != &huart2) { return; }
  HAL_NVIC_DisableIRQ(USART2_IRQn);
  __HAL_RCC_USART2_FORCE_RESET();
  __HAL_RCC_USART2_RELEASE_RESET();
  __HAL_RCC_USART2_CLK_DISABLE();
  HAL_GPIO_DeInit(RTE_USART2_TX_PORT, 1U << RTE_USART2_TX_BIT);
  HAL_GPIO_DeInit(RTE_USART2_RX_PORT, 1U << RTE_USART2_RX_BIT);
  HAL_NVIC_ClearPendingIRQ(USART2_IRQn);
}


// DMA moves the data. I2C3 still handles bus events and errors.
void DMA1_Stream2_IRQHandler (void) {
  HAL_DMA_IRQHandler(&hdma_i2c3_rx);
}

void DMA1_Stream4_IRQHandler (void) {
  HAL_DMA_IRQHandler(&hdma_i2c3_tx);
}

void I2C3_EV_IRQHandler (void) {
  HAL_I2C_EV_IRQHandler(Board_I2C_Handle);
}

void I2C3_ER_IRQHandler (void) {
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
  HAL_NVIC_ClearPendingIRQ(I2C3_EV_IRQn);
  HAL_NVIC_ClearPendingIRQ(I2C3_ER_IRQn);
  HAL_NVIC_ClearPendingIRQ(DMA1_Stream2_IRQn);
  HAL_NVIC_ClearPendingIRQ(DMA1_Stream4_IRQn);
  HAL_NVIC_EnableIRQ(DMA1_Stream2_IRQn);
  HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
  HAL_NVIC_EnableIRQ(I2C3_ER_IRQn);
  HAL_NVIC_EnableIRQ(I2C3_EV_IRQn);
}

void Board_I2C_DisableIRQs (void) {
  HAL_NVIC_DisableIRQ(I2C3_EV_IRQn);
  HAL_NVIC_DisableIRQ(I2C3_ER_IRQn);
  HAL_NVIC_DisableIRQ(DMA1_Stream2_IRQn);
  HAL_NVIC_DisableIRQ(DMA1_Stream4_IRQn);
}

static HAL_StatusTypeDef I2C3_DMA_Init (DMA_HandleTypeDef *dma, DMA_Stream_TypeDef *stream,
                                        uint32_t direction, uint32_t priority) {
  dma->Instance = stream;
  dma->Init.Channel = DMA_CHANNEL_3;
  dma->Init.Direction = direction;
  dma->Init.PeriphInc = DMA_PINC_DISABLE;
  dma->Init.MemInc = DMA_MINC_ENABLE;
  dma->Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
  dma->Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  dma->Init.Mode = DMA_NORMAL;
  dma->Init.Priority = priority << DMA_SxCR_PL_Pos;
  dma->Init.FIFOMode = DMA_FIFOMODE_DISABLE;
  return HAL_DMA_Init(dma);
}

static void I2C3_DMA_DeInit (DMA_HandleTypeDef *dma) {
  if (dma == NULL) { return; }
  // A timeout can leave the stream active when the server restarts.
  if (HAL_DMA_GetState(dma) == HAL_DMA_STATE_BUSY) {
    (void)HAL_DMA_Abort(dma);
  }
  (void)HAL_DMA_DeInit(dma);
}

void HAL_I2C_MspInit (I2C_HandleTypeDef *handle) {
  if (handle != Board_I2C_Handle) { return; }
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_I2C3_CLK_ENABLE();
  GPIO_InitTypeDef pin = { .Pin = SCL_PIN, .Mode = GPIO_MODE_AF_OD,
    .Pull = MX_I2C3_SCL_GPIO_PuPd, .Speed = MX_I2C3_SCL_GPIO_Speed,
    .Alternate = MX_I2C3_SCL_GPIO_AF };
  HAL_GPIO_Init(SCL_PORT, &pin);
  pin.Pin = SDA_PIN;
  pin.Pull = MX_I2C3_SDA_GPIO_PuPd;
  pin.Speed = MX_I2C3_SDA_GPIO_Speed;
  pin.Alternate = MX_I2C3_SDA_GPIO_AF;
  HAL_GPIO_Init(SDA_PORT, &pin);

  // The CMSIS driver selects DMA when the corresponding HAL handle is linked.
  __HAL_RCC_DMA1_CLK_ENABLE();
  if (I2C3_DMA_Init(&hdma_i2c3_rx, DMA1_Stream2, DMA_PERIPH_TO_MEMORY, RTE_I2C3_RX_DMA_PRIORITY) != HAL_OK) {
    return;
  }
  __HAL_LINKDMA(handle, hdmarx, hdma_i2c3_rx);
  if (I2C3_DMA_Init(&hdma_i2c3_tx, DMA1_Stream4, DMA_MEMORY_TO_PERIPH, RTE_I2C3_TX_DMA_PRIORITY) != HAL_OK) {
    return;
  }
  __HAL_LINKDMA(handle, hdmatx, hdma_i2c3_tx);

  // Keep the HAL handlers at the same priority so they cannot interrupt each other.
  HAL_NVIC_SetPriority(DMA1_Stream2_IRQn, 1U, 0U);
  HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 1U, 0U);
  HAL_NVIC_SetPriority(I2C3_EV_IRQn, 1U, 0U);
  HAL_NVIC_SetPriority(I2C3_ER_IRQn, 1U, 0U);
}

void HAL_I2C_MspDeInit (I2C_HandleTypeDef *handle) {
  if (handle != Board_I2C_Handle) { return; }
  I2C3_DMA_DeInit(handle->hdmarx);
  I2C3_DMA_DeInit(handle->hdmatx);
  handle->hdmarx = NULL;
  handle->hdmatx = NULL;
  __HAL_RCC_I2C3_FORCE_RESET();
  __HAL_RCC_I2C3_RELEASE_RESET();
  __HAL_RCC_I2C3_CLK_DISABLE();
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
