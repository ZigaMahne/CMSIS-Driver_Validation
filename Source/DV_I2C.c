/*
 * Copyright (c) 2015-2020 Arm Limited. All rights reserved.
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
 * Project:     CMSIS-Driver Validation
 * Title:       Inter-Integrated Circuit (I2C) Driver Validation tests
 *
 * -----------------------------------------------------------------------------
 */


#include "cmsis_dv.h" 
#include "DV_I2C_Config.h"
#include "DV_Framework.h"
#include "Driver_I2C.h"
#include <stdio.h>
#include "cmsis_os2.h"
#include <string.h> 

// Register Driver_I2C#
extern ARM_DRIVER_I2C CREATE_SYMBOL(Driver_I2C, DRV_I2C);
static ARM_DRIVER_I2C *drv = &CREATE_SYMBOL(Driver_I2C, DRV_I2C);
static ARM_I2C_CAPABILITIES capab;  

// Event flags
static volatile uint32_t Event;
static volatile uint32_t DoneCount;

#ifndef I2C_DUT_ADDRESS
#define I2C_DUT_ADDRESS 0x30U
#endif

// Older project configurations predate the server tests.
#ifndef I2C_TIMEOUT_MS
#define I2C_TIMEOUT_MS 250U
#endif

static uint32_t Ticks (uint32_t ms) {
  return (uint32_t)(((uint64_t)osKernelGetTickFreq() * ms + 999U) / 1000U);
}

static bool WaitEvent (uint32_t mask) {
  uint32_t start = osKernelGetTickCount();

  while ((Event & mask) == 0U) {
    if ((osKernelGetTickCount() - start) >= Ticks(I2C_TIMEOUT_MS)) {
      return false;
    }
    (void)osDelay(1U);
  }
  return true;
}

// I2C event
static void I2C_DrvEvent (uint32_t event) {
  if (event & ARM_I2C_EVENT_TRANSFER_DONE) { ++DoneCount; }
  Event |= event;
}

/*-----------------------------------------------------------------------------
 *      Tests
 *----------------------------------------------------------------------------*/
 
/*=======0=========1=========2=========3=========4=========5=========6=========7=========8=========9=========0=========1====*/
/**
\defgroup dv_i2c I2C Validation
\brief I2C driver validation
\details
The I2C validation suite checks the driver on the device under test (DUT) in three areas.

- Compliance with the CMSIS-Driver I2C API
- Master and Slave transfers at different bus speeds and transfer lengths
- Event signaling, byte counts and error handling

The suite includes \ref i2c_mode_api "standalone tests" and \ref i2c_mode_server "I2C Server tests".

\section i2c_mode_api Standalone tests

The default configuration (<tt>I2C_SERVER_EN = 0</tt>) runs \ref i2c_tests "10 standalone tests" without a second board.
They check driver information, initialization, power, bus speed, 7-bit addressing, bus controls
and invalid parameters. The bus-clear test requires pull-ups on SCL and SDA.

\section i2c_mode_server I2C Server tests

Set <tt>I2C_SERVER_EN</tt> to <tt>1</tt> in \ref i2c_config "DV_I2C_Config.h" and connect the
I2C Server to run 13 additional tests.
The DUT transmits commands as Master. For Slave tests the \ref i2c_server "I2C Server" temporarily
supplies the clock. Both boards use the same bus for commands and data.

\subsection i2c_sync Synchronization

Two GPIO signals keep the boards in step. The DUT uses **DUT_READY** to request a transfer.
The Server uses **SERVER_SYNC** to signal that it is ready as Slave or has finished a transfer as Master.
This prevents either board from starting the next transfer while the other is still preparing or switching roles.

\image html i2c_server_pin_connections.png "Connecting the DUT and I2C Server" width=740

\note SCL and SDA each need an external pull-up resistor to Vcc (3.3 V), for example 4.7 k&Omega; per line.
Check for pull-ups already fitted on the boards before adding resistors.

See the \ref i2c_server_wiring "Server pinout" and the \ref i2c_tests "list of tests".
*/

/**
\ingroup i2c_tests
\brief Function: I2C_GetCapabilities
\details
The test function \b I2C_GetCapabilities verifies the function \b GetCapabilities.
*/
void I2C_GetCapabilities (void) {                    
  capab = drv->GetCapabilities();
  TEST_ASSERT(capab.reserved == 0U);
}

/*=======0=========1=========2=========3=========4=========5=========6=========7=========8=========9=========0=========1====*/
/**
\ingroup i2c_tests
\brief  Function: I2C_Initialization
\details
The test function \b I2C_Initialization verifies the I2C functions with the sequence:
  - \b Initialize  without callback
  - \b Uninitialize
  - \b Initialize with callback
  - \b Uninitialize
*/
void I2C_Initialization (void) { 
  
  /* Initialize without callback */
  TEST_ASSERT(drv->Initialize(NULL) == ARM_DRIVER_OK); 
    
  /* Uninitialize */
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK); 
  
  /* Initialize with callback */
  TEST_ASSERT(drv->Initialize(I2C_DrvEvent) == ARM_DRIVER_OK); 
  
  /* Uninitialize */
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK); 
}

/*=======0=========1=========2=========3=========4=========5=========6=========7=========8=========9=========0=========1====*/
/**
\ingroup i2c_tests
\brief  Function: I2C_CheckInvalidInit
\details
The test function \b I2C_CheckInvalidInit verifies the driver behaviour when receiving an invalid initialization sequence:
  - \b Uninitialize
  - \b PowerControl with Power off
  - \b PowerControl with Power on
  - \b Control with bus speed fast 
  - \b PowerControl with Power off
  - \b Uninitialize
*/
void I2C_CheckInvalidInit (void) { 
  
  /* Uninitialize */
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK); 
  
  /* Power off */
  TEST_ASSERT(drv->PowerControl (ARM_POWER_OFF) == ARM_DRIVER_OK);
  
  /* Try to power on */
  TEST_ASSERT(drv->PowerControl (ARM_POWER_FULL) != ARM_DRIVER_OK); 
  
  /* Try to set configuration */
  TEST_ASSERT(drv->Control(ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_FAST) != ARM_DRIVER_OK);

  /* Power off */
  TEST_ASSERT(drv->PowerControl (ARM_POWER_OFF) == ARM_DRIVER_OK);
  
  /* Uninitialize */
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK); 
}

/*=======0=========1=========2=========3=========4=========5=========6=========7=========8=========9=========0=========1====*/
/**
\ingroup i2c_tests
\brief  Function: I2C_PowerControl
\details
The test function \b I2C_PowerControl verifies the \b PowerControl function with the sequence:
 - Initialize 
 - Power on
 - Power low
 - Power off 
 - Uninitialize 
*/
void I2C_PowerControl (void) { 
  int32_t val;
  
  /* Initialize with callback */
  TEST_ASSERT(drv->Initialize(I2C_DrvEvent) == ARM_DRIVER_OK); 
  
  /* Power on */
  TEST_ASSERT(drv->PowerControl (ARM_POWER_FULL) == ARM_DRIVER_OK);  
  
  /* Power low */
  val = drv->PowerControl (ARM_POWER_LOW);
  if (val == ARM_DRIVER_ERROR_UNSUPPORTED) { TEST_MESSAGE("[WARNING] Low power is not supported"); }
  else { TEST_ASSERT(val == ARM_DRIVER_OK); }
   
  /* Power off */
  TEST_ASSERT(drv->PowerControl (ARM_POWER_OFF) == ARM_DRIVER_OK);
  
  /* Uninitialize */
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK); 
}

/*=======0=========1=========2=========3=========4=========5=========6=========7=========8=========9=========0=========1====*/
/**
\ingroup i2c_tests
\brief  Function: I2C_SetBusSpeed
\details
The test function \b I2C_SetBusSpeed verifies the \b Control function with the sequence:
 - Initialize 
 - Power on
 - Set bus speed standard 
 - Set bus speed fast 
 - Set bus speed fast plus 
 - Set bus speed high 
 - Power off 
 - Uninitialize 
*/
void I2C_SetBusSpeed (void) { 
int32_t val;  
  
  /* Initialize with callback and power on */
  TEST_ASSERT(drv->Initialize(I2C_DrvEvent) == ARM_DRIVER_OK); 
  TEST_ASSERT(drv->PowerControl (ARM_POWER_FULL) == ARM_DRIVER_OK); 
  
  /* Set bus speed standard */
  TEST_ASSERT(drv->Control(ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_STANDARD) == ARM_DRIVER_OK);
  
  /* Set bus speed fast */
  val = drv->Control(ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_FAST);
  if (val == ARM_DRIVER_ERROR_UNSUPPORTED) { TEST_MESSAGE("[WARNING] Fast speed is not supported"); }
  else { TEST_ASSERT(val == ARM_DRIVER_OK); } 
  
  /* Set bus speed fast plus */
  val = drv->Control(ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_FAST_PLUS);
  if (val == ARM_DRIVER_ERROR_UNSUPPORTED) { TEST_MESSAGE("[WARNING] Fast plus speed is not supported"); }
  else { TEST_ASSERT(val == ARM_DRIVER_OK); } 
  
  /* Set bus speed high */
  val = drv->Control(ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_HIGH);
  if (val == ARM_DRIVER_ERROR_UNSUPPORTED) { TEST_MESSAGE("[WARNING] High speed is not supported"); }
  else { TEST_ASSERT(val == ARM_DRIVER_OK); } 
  
  /* Power off and uninitialize*/
  TEST_ASSERT(drv->PowerControl (ARM_POWER_OFF) == ARM_DRIVER_OK);
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK); 
}

/*=======0=========1=========2=========3=========4=========5=========6=========7=========8=========9=========0=========1====*/
/**
\ingroup i2c_tests
\brief  Function: I2C_SetOwnAddress
\details
The test function \b I2C_SetOwnAddress verifies the \b Control function with the sequence:
 - Initialize 
 - Power on
 - Enable and disable a 7-bit address
 - Power off 
 - Uninitialize 
*/
void I2C_SetOwnAddress (void) { 
  
  /* Initialize with callback and power on */
  TEST_ASSERT(drv->Initialize(I2C_DrvEvent) == ARM_DRIVER_OK); 
  TEST_ASSERT(drv->PowerControl (ARM_POWER_FULL) == ARM_DRIVER_OK); 
  
  TEST_ASSERT(drv->Control(ARM_I2C_OWN_ADDRESS, I2C_DUT_ADDRESS) == ARM_DRIVER_OK);
  TEST_ASSERT(drv->Control(ARM_I2C_OWN_ADDRESS, 0U) == ARM_DRIVER_OK);

  /* Power off and uninitialize*/
  TEST_ASSERT(drv->PowerControl (ARM_POWER_OFF) == ARM_DRIVER_OK);
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK);   
}

/*=======0=========1=========2=========3=========4=========5=========6=========7=========8=========9=========0=========1====*/
/**
\ingroup i2c_tests
\brief  Function: I2C_BusClear
\details
The test function \b I2C_BusClear verifies the \b Control function with the sequence:
 - Initialize 
 - Power on
 - Clear Bus
 - Power off 
 - Uninitialize 
*/
void I2C_BusClear (void) { 
  
  /* Initialize with callback and power on */
  TEST_ASSERT(drv->Initialize(I2C_DrvEvent) == ARM_DRIVER_OK); 
  TEST_ASSERT(drv->PowerControl (ARM_POWER_FULL) == ARM_DRIVER_OK);
  
  /* Clear Bus */
  Event = 0U;
  TEST_ASSERT(drv->Control(ARM_I2C_BUS_CLEAR, 0U) == ARM_DRIVER_OK);
  TEST_ASSERT_MESSAGE(WaitEvent(ARM_I2C_EVENT_BUS_CLEAR), "[FAILED] Missing BUS_CLEAR event");
  
  /* Power off and uninitialize*/
  TEST_ASSERT(drv->PowerControl (ARM_POWER_OFF) == ARM_DRIVER_OK);
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK); 
}
  
/*=======0=========1=========2=========3=========4=========5=========6=========7=========8=========9=========0=========1====*/
/**
\ingroup i2c_tests
\brief  Function: I2C_AbortTransfer
\details
The test function \b I2C_AbortTransfer verifies the \b Control function with the sequence:
 - Initialize 
 - Power on
 - Abort transfer
 - Power off 
 - Uninitialize 
*/
void I2C_AbortTransfer (void) { 
  
  /* Initialize with callback and power on */
  TEST_ASSERT(drv->Initialize(I2C_DrvEvent) == ARM_DRIVER_OK); 
  TEST_ASSERT(drv->PowerControl (ARM_POWER_FULL) == ARM_DRIVER_OK);
  
  /* Abort transfer */
  TEST_ASSERT(drv->Control(ARM_I2C_ABORT_TRANSFER, 0x0000) == ARM_DRIVER_OK);
  
  /* Power off and uninitialize*/
  TEST_ASSERT(drv->PowerControl (ARM_POWER_OFF) == ARM_DRIVER_OK);
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK); 
}

/** \ingroup i2c_tests
    \brief Validate the I2C API and implementation versions. */
void I2C_GetVersion (void) {
  ARM_DRIVER_VERSION version = drv->GetVersion();
  TEST_ASSERT_MESSAGE(version.api >= ARM_DRIVER_VERSION_MAJOR_MINOR(2, 0), "[FAILED] I2C API below 2.0");
  TEST_ASSERT_MESSAGE(version.drv != 0U, "[FAILED] Missing driver version");
}

/** \ingroup i2c_tests
    \brief Reject invalid buffers, lengths and addresses before initiating a transfer. */
void I2C_CheckInvalidParameter (void) {
  static uint8_t byte;
  if (drv->Initialize(I2C_DrvEvent) != ARM_DRIVER_OK) {
    TEST_FAIL_MESSAGE("[FAILED] Initialization failed");
    return;
  }
  if (drv->PowerControl(ARM_POWER_FULL) != ARM_DRIVER_OK) {
    TEST_FAIL_MESSAGE("[FAILED] Power on failed");
    (void)drv->Uninitialize();
    return;
  }
  // Bit 11 is reserved in the address argument.
  static const struct {
    uint32_t address;
    uint8_t *data;
    uint32_t length;
    const char *description;
  } invalid[] = {
    { I2C_DUT_ADDRESS, NULL,  1U, "NULL" },
    { I2C_DUT_ADDRESS, &byte, 0U, "zero length" },
    { 0x800U | I2C_DUT_ADDRESS, &byte, 1U, "invalid address" }
  };
  for (size_t i = 0U; i < ARRAY_SIZE(invalid); ++i) {
    for (unsigned direction = 0U; direction < 2U; ++direction) {
      uint32_t address = invalid[i].address;
      uint8_t *data = invalid[i].data;
      uint32_t size = invalid[i].length;
      int32_t result = direction ? drv->MasterReceive(address, data, size, false)
                                 : drv->MasterTransmit(address, data, size, false);
      if (result != ARM_DRIVER_ERROR_PARAMETER || drv->GetStatus().busy != 0U) {
        char message[112];
        (void)snprintf(message, sizeof(message), "[FAILED] %s %s returned %ld, expected parameter error and idle",
                       direction ? "read" : "write", invalid[i].description, (long)result);
        TEST_FAIL_MESSAGE(message);
        if (drv->GetStatus().busy != 0U) {
          (void)drv->Control(ARM_I2C_ABORT_TRANSFER, 0U);
          goto cleanup;
        }
      } else {
        TEST_PASS();
      }
    }
  }
cleanup:
  TEST_ASSERT(drv->PowerControl(ARM_POWER_OFF) == ARM_DRIVER_OK);
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK);
}

#if defined(I2C_SERVER_EN) && (I2C_SERVER_EN != 0)
#include "Driver_GPIO.h"
#include "I2C_Server_Protocol.h"

#if I2C_DUT_ADDRESS < 8 || I2C_DUT_ADDRESS > 0x77 || I2C_SERVER_ADDRESS < 8 || I2C_SERVER_ADDRESS > 0x77 || I2C_DUT_ADDRESS == I2C_SERVER_ADDRESS
#error Select distinct, non-reserved 7-bit DUT and Server addresses
#endif
#if I2C_ADDRESS_NACK_EN && (I2C_UNUSED_ADDRESS < 8 || I2C_UNUSED_ADDRESS > 0x77 || I2C_UNUSED_ADDRESS == I2C_SERVER_ADDRESS || I2C_UNUSED_ADDRESS == I2C_DUT_ADDRESS)
#error Select an unused non-reserved 7-bit address
#endif
#if I2C_SERVER_FAST < 0 || I2C_SERVER_FAST > 2 || !I2C_TIMEOUT_MS || I2C_SYNC_TIMEOUT_MS <= I2C_TIMEOUT_MS
#error Check speed and timeout configuration
#endif
#if I2C_BUFFER_SIZE < 32 || I2C_BUFFER_SIZE > DV_MAX
#error Select an I2C buffer size from 32 through 1024
#endif

extern ARM_DRIVER_GPIO CREATE_SYMBOL(Driver_GPIO, I2C_GPIO_DRV);
static ARM_DRIVER_GPIO *const gpio = &CREATE_SYMBOL(Driver_GPIO, I2C_GPIO_DRV);

static uint8_t data[I2C_BUFFER_SIZE], expected[I2C_BUFFER_SIZE];
static uint8_t frame[DV_FRAME], reply[DV_FRAME];
static DV_Request req;
static uint32_t sequence;
static int32_t immediate;
static const uint16_t lengths[] = { DV_LENGTHS };

enum Check { NORMAL, ACTIVE_STATUS, OVERLAP, ABORT_READ };

static bool Fail (const char *why) {
  char msg[216];
  (void)snprintf(msg, sizeof(msg), "[FAILED] %s %s %u bytes id=%lu %s DUT events=0x%lX done=%lu count=%ld",
                 DV_Name(req.op), req.fast ? "Fast" : "Standard", (unsigned)req.length,
                 (unsigned long)req.id, why, (unsigned long)Event, (unsigned long)DoneCount,
                 (long)drv->GetDataCount());
  TEST_FAIL_MESSAGE(msg);
  return false;
}

static void ClearEvents (void) {
  Event = 0U;
  DoneCount = 0U;
}

static void Ready (bool level) {
  gpio->SetOutput(I2C_DUT_READY_PIN, level ? 1U : 0U);
}

static bool Sync (bool high) {
  uint32_t start = osKernelGetTickCount();
  while ((gpio->GetInput(I2C_SERVER_SYNC_PIN) != 0U) != high) {
    if (osKernelGetTickCount() - start >= Ticks(I2C_SYNC_TIMEOUT_MS)) {
      return Fail(high ? "timeout waiting for SERVER_SYNC high" : "timeout waiting for SERVER_SYNC low");
    }
    (void)osDelay(1U);
  }
  return true;
}

static bool Idle (void) {
  uint32_t start = osKernelGetTickCount();
  while (drv->GetStatus().busy || !gpio->GetInput(I2C_SCL_PIN) || !gpio->GetInput(I2C_SDA_PIN)) {
    if (osKernelGetTickCount() - start >= Ticks(I2C_TIMEOUT_MS)) { return Fail("bus not idle"); }
    (void)osDelay(1U);
  }
  return true;
}

static bool Speed (bool fast) {
  uint32_t speed = fast ? ARM_I2C_BUS_SPEED_FAST : ARM_I2C_BUS_SPEED_STANDARD;
  return drv->Control(ARM_I2C_BUS_SPEED, speed) == ARM_DRIVER_OK || Fail("set bus speed");
}

static bool Begin (void) {
  if (!Sync(false) || !Idle()) { return false; }
  Ready(true);
  return Sync(true);
}

static bool End (void) {
  Ready(false);
  if (!Sync(false)) { return false; }
  return true;
}

static bool Finish (uint32_t n, bool held, bool slave) {
  if (!WaitEvent(ARM_I2C_EVENT_TRANSFER_DONE)) { return Fail("missing completion"); }
  if (!held && !Idle()) { return false; }
  ARM_I2C_STATUS status = drv->GetStatus();
  immediate = drv->GetDataCount();
  int32_t count = immediate;
  if (slave) {
    // The Master has confirmed STOP. Some drivers expose the completed
    // count only after leaving listen mode. Never replace it with n.
    if (drv->Control(ARM_I2C_OWN_ADDRESS, 0U) != ARM_DRIVER_OK) { return Fail("disable Slave"); }
    if (count == -1) { count = drv->GetDataCount(); }
  }
  if (Event != ARM_I2C_EVENT_TRANSFER_DONE || DoneCount != 1U ||
      (DV_Status(status) & DV_STATE_ERROR) || count != (int32_t)n) {
    char why[82];
    (void)snprintf(why, sizeof(why), "expected %lu status=0x%02X immediate=%ld",
                   (unsigned long)n, (unsigned)DV_Status(status), (long)immediate);
    return Fail(why);
  }
  return true;
}

static bool AbortRead (const uint8_t *p, uint32_t n) {
  uint32_t start = osKernelGetTickCount();
  uint32_t timeout = Ticks(I2C_TIMEOUT_MS);
  int32_t first = drv->GetDataCount();
  int32_t before = first;
  char why[86];

  // Wait for the count to advance, even if the first sample is nonzero.
  // A mid-transfer abort also exercises reloads on long reads.
  if (first < 0) { return Fail("invalid initial read count"); }
  do {
    if (!drv->GetStatus().busy || Event != 0U) { return Fail("read ended before abort"); }
    if (osKernelGetTickCount() - start >= timeout) { return Fail("timeout waiting for read progress"); }
    int32_t count = drv->GetDataCount();
    if (count < before || count >= (int32_t)n) {
      (void)snprintf(why, sizeof(why), "invalid read progress %ld -> %ld", (long)before, (long)count);
      return Fail(why);
    }
    before = count;
  } while (before == first || before < (int32_t)(n / 2U));

  if (!drv->GetStatus().busy) { return Fail("read completed before abort"); }
  int32_t rc = drv->Control(ARM_I2C_ABORT_TRANSFER, 0U);
  if (rc != ARM_DRIVER_OK) {
    (void)snprintf(why, sizeof(why), "abort returned %ld before=%ld", (long)rc, (long)before);
    return Fail(why);
  }
  if (!Idle()) { return false; }
  int32_t after = drv->GetDataCount();

  // Inspect the buffer only after the driver has stopped writing to it.
  uint32_t changed = 0U;
  while (changed < n && p[changed] == expected[changed]) { ++changed; }
  for (uint32_t i = changed; i < n; ++i) {
    if (p[i] != (uint8_t)~expected[i]) { return Fail("non-contiguous aborted data"); }
  }
  if (!((Event == 0U && DoneCount == 0U) ||
        (Event == (ARM_I2C_EVENT_TRANSFER_DONE | ARM_I2C_EVENT_TRANSFER_INCOMPLETE) && DoneCount == 1U))) {
    return Fail("unexpected event during abort");
  }
  if (after < before || changed == n || after != (int32_t)changed) {
    (void)snprintf(why, sizeof(why), "abort count mismatch before=%ld after=%ld written=%lu",
                   (long)before, (long)after, (unsigned long)changed);
    return Fail(why);
  }
  return true;
}

static bool MasterPhase (bool read, uint8_t *p, uint32_t n, bool held, enum Check check) {
  ClearEvents();
  int32_t rc = read ? drv->MasterReceive(I2C_SERVER_ADDRESS, p, n, held)
                    : drv->MasterTransmit(I2C_SERVER_ADDRESS, p, n, held);
  if (rc != ARM_DRIVER_OK) { return Fail(read ? "MasterReceive" : "MasterTransmit"); }
  if (check == ACTIVE_STATUS || check == OVERLAP) {
    ARM_I2C_STATUS s = drv->GetStatus();
    if (!s.busy || !s.mode || s.direction != read || (DV_Status(s) & 0x38U)) {
      return Fail("active Master status");
    }
    if (check == OVERLAP) {
      rc = read ? drv->MasterTransmit(I2C_SERVER_ADDRESS, frame, 1U, false)
                : drv->MasterReceive(I2C_SERVER_ADDRESS, frame, 1U, false);
      if (rc != ARM_DRIVER_ERROR_BUSY) { return Fail("overlapping transfer was not rejected as busy"); }
    }
  }
  if (check == ABORT_READ) { return AbortRead(p, n); }
  return Finish(n, held, false);
}

// Each command and its response are two complete, separately synchronized transactions.
static bool Exchange (const char *text, unsigned code, unsigned status, bool corrupt) {
  size_t size = strlen(text);
  if (size > DV_TEXT) { return Fail("command length"); }
  memset(frame, ' ', DV_TEXT);
  memcpy(frame, text, size);
  DV_Seal(frame);
  if (corrupt) { frame[DV_TEXT] ^= 1U; }
  memset(reply, 0, sizeof(reply));
  if (!Begin() || !MasterPhase(false, frame, DV_FRAME, false, NORMAL) || !End() ||
      !Begin() || !MasterPhase(true, reply, DV_FRAME, false, NORMAL) || !End()) { return false; }
  if (!DV_Valid(reply) || reply[0] != 'D' || reply[1] != 'V' || reply[DV_F_VERSION] != DV_VERSION ||
      reply[DV_F_COMMAND] != (0x80U | code)) {
    return Fail("invalid Server response or CRC");
  }
  if (reply[DV_F_STATUS] != status) {
    char why[96];
    (void)snprintf(why, sizeof(why), "Server status=%u rc=%ld events=0x%lX count=%ld",
                   (unsigned)reply[DV_F_STATUS], (long)(int32_t)DV_Get32(reply + DV_F_RETURN_CODE),
                   (unsigned long)DV_Get32(reply + DV_F_EVENTS), (long)(int32_t)DV_Get32(reply + DV_F_COUNT));
    return Fail(why);
  }
  return true;
}

static bool Info (void) {
  if (!Exchange("DV2 GET INFO", DV_INFO, DV_OK, false)) { return false; }
  if (DV_Get32(reply + DV_F_ID) || DV_Get16(reply + DV_F_LENGTH) < I2C_BUFFER_SIZE ||
      reply[14] != I2C_SERVER_ADDRESS || reply[15] != I2C_DUT_ADDRESS ||
      (reply[16] & 15U) != 15U || (reply[17] & (1U << req.fast)) == 0U) {
    return Fail("incompatible Server capabilities or addresses");
  }
  return true;
}

static bool Prepare (uint8_t op, uint16_t length) {
  char text[DV_TEXT + 1U];
  if (++sequence == 0U) { ++sequence; }
  req.id = sequence;
  req.op = op;
  req.length = length;
  req.seed = (uint8_t)(0x5AU + sequence);
  DV_Pattern(expected, length, req.seed);
  for (unsigned i = 0U; i < length; ++i) {
    data[i] = (op == DV_MT || op == DV_ST) ? expected[i] : (uint8_t)~expected[i];
  }
  int n = snprintf(text, sizeof(text), "DV2 PREP %08lX %s %c %04u %02X",
                   (unsigned long)req.id, DV_Name(op), req.fast ? 'F' : 'S',
                   (unsigned)length, (unsigned)req.seed);
  if (n != (int)DV_TEXT) { return Fail("invalid PREP format"); }
  if (!Exchange(text, DV_PREP, DV_OK, false)) { return false; }
  return DV_Matches(reply, &req) || Fail("PREP response mismatch");
}

static bool Result (void) {
  char text[DV_TEXT + 1U];
  (void)snprintf(text, sizeof(text), "DV2 GET RESULT %08lX", (unsigned long)req.id);
  if (!Exchange(text, DV_RESULT, DV_OK, false)) { return false; }
  if (!DV_Matches(reply, &req)) { return Fail("stale result"); }
  if (req.op == DV_BC) { return DV_Get32(reply + DV_F_COUNT) == 3U || Fail("recovery clocks"); }
  if (DV_Get32(reply + DV_F_RETURN_CODE) || DV_Get32(reply + DV_F_EVENTS) != ARM_I2C_EVENT_TRANSFER_DONE ||
      DV_Get32(reply + DV_F_COUNT) != req.length || (reply[DV_F_STATE] & DV_STATE_ERROR) ||
      reply[DV_F_DONE] != (req.op == DV_RS ? 2U : 1U) ||
      DV_Get16(reply + DV_F_DATA_CRC) != DV_Crc(expected, req.length)) {
    return Fail("Server completion, status, count or data CRC");
  }
  for (unsigned i = 0U; i < req.length; ++i) {
    if (data[i] != expected[i]) {
      char why[72];
      (void)snprintf(why, sizeof(why), "byte %u received=%02X expected=%02X",
                     i, (unsigned)data[i], (unsigned)expected[i]);
      return Fail(why);
    }
  }
  return true;
}

static bool Transfer (uint8_t op, uint16_t length, enum Check check) {
  if (!Prepare(op, length) || !Speed(req.fast != 0U)) { return false; }
  if (op == DV_SR || op == DV_ST) {
    if (!Sync(false) || !Idle()) { return false; }
    if (drv->Control(ARM_I2C_OWN_ADDRESS, I2C_DUT_ADDRESS) != ARM_DRIVER_OK) {
      return Fail("enable Slave");
    }
    ClearEvents();
    int32_t rc = (op == DV_SR) ? drv->SlaveReceive(data, length) : drv->SlaveTransmit(data, length);
    if (rc != ARM_DRIVER_OK) { return Fail("register Slave buffer"); }
    // The Server may start immediately. Do not clear events after this point.
    Ready(true);
    if (!Sync(true) || !Finish(length, false, true) || !Speed(false) || !End()) { return false; }
  } else {
    if (!Begin()) { return false; }
    if (op == DV_BC) {
      ClearEvents();
      if (gpio->GetInput(I2C_SDA_PIN) || drv->Control(ARM_I2C_BUS_CLEAR, 0U) != ARM_DRIVER_OK ||
          !WaitEvent(ARM_I2C_EVENT_BUS_CLEAR) || Event != ARM_I2C_EVENT_BUS_CLEAR) {
        return Fail("bus recovery");
      }
      if (!Idle()) { return false; }
    } else {
      if (op == DV_RS && !MasterPhase(false, &req.seed, 1U, true, NORMAL)) { return false; }
      if (!MasterPhase(op != DV_MT, data, length, false, check)) { return false; }
    }
    if (!End() || !Speed(false)) { return false; }
  }
  if (check == ABORT_READ) { return Info(); }
  return Result();
}

static bool Nack (void) {
  uint32_t mask = ARM_I2C_EVENT_TRANSFER_DONE | ARM_I2C_EVENT_TRANSFER_INCOMPLETE |
                  ARM_I2C_EVENT_ADDRESS_NACK;
  if (!Speed(req.fast != 0U)) { return false; }
  ClearEvents();
  int32_t rc = drv->MasterTransmit(I2C_UNUSED_ADDRESS, data, 1U, false);
  if (rc != ARM_DRIVER_OK) { return Fail("address NACK transfer rejected"); }
  if (!WaitEvent(ARM_I2C_EVENT_TRANSFER_DONE)) { return Fail("address NACK timeout"); }

  // A byte queued by the driver or DMA is not acknowledged if the address is rejected.
  int32_t count = drv->GetDataCount();
  bool busy = drv->GetStatus().busy != 0U;
  if (Event != mask || DoneCount != 1U || count != 0 || busy) {
    char msg[186];
    (void)snprintf(msg, sizeof(msg), "[FAILED] address NACK 0x%02X %s events=0x%lX expected=0x%lX "
                   "done=%lu expected=1 count=%ld expected=0 busy=%u expected=0",
                   (unsigned)I2C_UNUSED_ADDRESS, req.fast ? "Fast" : "Standard",
                   (unsigned long)Event, (unsigned long)mask, (unsigned long)DoneCount,
                   (long)count, (unsigned)busy);
    TEST_FAIL_MESSAGE(msg);
    return false;
  }
  return Idle() && Speed(false) && Info();
}

static bool Protocol (void) {
  if (!Exchange("DV2 RESET", DV_RESET, DV_OK, false) ||
      !Exchange("DV2 GET RESULT 00000001", DV_RESULT, DV_NO_RESULT, false) ||
      !Exchange("DV2 GET INFO", DV_INVALID, DV_BAD_CRC, true) ||
      !Exchange("DV2 UNKNOWN", DV_INVALID, DV_BAD_COMMAND, false) ||
      !Exchange("DV2 PREP 00000001 MT S 0000 00", DV_PREP, DV_BAD_PARAM, false) ||
      !Transfer(DV_MT, 32U, NORMAL)) { return false; }
  char text[DV_TEXT + 1U];
  for (unsigned offset = 0U; offset < 32U; offset += DV_BLOCK) {
    (void)snprintf(text, sizeof(text), "DV2 GET RX %08lX %04u 16", (unsigned long)req.id, offset);
    if (!Exchange(text, DV_RX, DV_OK, false)) { return false; }
    if (DV_Get32(reply + DV_F_ID) != req.id || DV_Get16(reply + DV_F_LENGTH) != DV_BLOCK ||
        memcmp(reply + 14, expected + offset, DV_BLOCK)) { return Fail("Server readback"); }
  }
  return Exchange("DV2 RESET", DV_RESET, DV_OK, false) && Info();
}

enum Test { IDENTITY, WRITE, READ, TRANSMIT, RECEIVE, RESTART, CHANGE_ROLE,
            STATUS_TEST, BUSY_TEST, ADDRESS_NACK, ACTIVE_ABORT, RECOVERY, PROTOCOL };

static bool Exercise (enum Test test) {
  static const uint8_t operations[] = { DV_NONE, DV_MT, DV_MR, DV_ST, DV_SR };
  static const uint8_t roles[] = { DV_MT, DV_SR, DV_MR, DV_ST, DV_MT };
  uint16_t largest = 32U;
  for (unsigned i = 0U; i < ARRAY_SIZE(lengths); ++i) {
    if (lengths[i] <= I2C_BUFFER_SIZE) { largest = lengths[i]; }
  }
  if (!Info()) { return false; }
  switch (test) {
    case IDENTITY: return true;
    case WRITE: case READ: case TRANSMIT: case RECEIVE:
      for (unsigned i = 0U; i < ARRAY_SIZE(lengths); ++i) {
        if (lengths[i] <= I2C_BUFFER_SIZE && !Transfer(operations[test], lengths[i], NORMAL)) {
          return false;
        }
      }
      return true;
    case CHANGE_ROLE:
      for (unsigned i = 0U; i < ARRAY_SIZE(roles); ++i) {
        if (!Transfer(roles[i], 32U, NORMAL)) { return false; }
      }
      return true;
    case RESTART:      return Transfer(DV_RS, 32U, NORMAL);
    case RECOVERY:     return Transfer(DV_BC, 32U, NORMAL) && Info();
    case ADDRESS_NACK: return Nack();
    case ACTIVE_ABORT: return Transfer(DV_MR, largest, ABORT_READ);
    case PROTOCOL:     return Protocol();
    case STATUS_TEST:  case BUSY_TEST: {
      enum Check check = test == BUSY_TEST ? OVERLAP : ACTIVE_STATUS;
      return Transfer(DV_MT, largest, check) && Transfer(DV_MR, largest, check);
    }
    default: return Fail("unknown test");
  }
}

static void Run (enum Test test) {
  if (gpio->Setup(I2C_DUT_READY_PIN, NULL) != ARM_DRIVER_OK ||
      gpio->Setup(I2C_SERVER_SYNC_PIN, NULL) != ARM_DRIVER_OK ||
      gpio->SetPullResistor(I2C_SERVER_SYNC_PIN, ARM_GPIO_PULL_DOWN) != ARM_DRIVER_OK ||
      gpio->SetDirection(I2C_DUT_READY_PIN, ARM_GPIO_OUTPUT) != ARM_DRIVER_OK) {
    TEST_FAIL_MESSAGE("[FAILED] Cannot configure synchronization pins");
    return;
  }
  Ready(false);
  if (drv->Initialize(I2C_DrvEvent) != ARM_DRIVER_OK) {
    TEST_FAIL_MESSAGE("[FAILED] Initialize");
    return;
  }
  if (drv->PowerControl(ARM_POWER_FULL) != ARM_DRIVER_OK) {
    TEST_FAIL_MESSAGE("[FAILED] PowerControl");
  } else {
    bool ok = true;
    for (unsigned speed = 0U; speed <= 1U && ok; ++speed) {
      if (test == IDENTITY || test == PROTOCOL) {
        if (speed != 0U) { break; }
      } else if (I2C_SERVER_FAST != 2 && speed != I2C_SERVER_FAST) { continue; }
      memset(&req, 0, sizeof(req));
      req.fast = (uint8_t)speed;
      if (I2C_SERVER_FAST == 2 && test != IDENTITY && test != PROTOCOL) {
        TEST_MESSAGE(speed ? "Fast mode" : "Standard mode");
      }
      ok = Sync(false) && Idle() && Speed(false) && Exercise(test);
    }
    Ready(false);
    if (!ok) {
      // Cancel the request and quarantine stale callbacks until the Server's
      // pending data/response authorization has expired.
      (void)drv->Control(ARM_I2C_ABORT_TRANSFER, 0U);
      (void)Sync(false);
      (void)osDelay(Ticks(I2C_SYNC_TIMEOUT_MS) + 2U);
    } else {
      TEST_PASS();
    }
  }
  TEST_ASSERT(drv->PowerControl(ARM_POWER_OFF) == ARM_DRIVER_OK);
  TEST_ASSERT(drv->Uninitialize() == ARM_DRIVER_OK);
}

/** \ingroup i2c_tests
    \brief Verify synchronization, version, addresses, supported roles and buffer size. */
void I2C_ServerIdentity (void) { Run(IDENTITY); }

/** \ingroup i2c_tests
    \brief Exercise MasterTransmit and verify the data received by the Server. */
void I2C_MasterWrite (void) { Run(WRITE); }

/** \ingroup i2c_tests
    \brief Exercise MasterReceive and compare each byte with the expected pattern. */
void I2C_MasterRead (void) { Run(READ); }

/** \ingroup i2c_tests
    \brief Write a token followed by a repeated START and a read with one final STOP. */
void I2C_RepeatedStart (void) { Run(RESTART); }

/** \ingroup i2c_tests
    \brief Verify address NACK events and zero acknowledged bytes. */
void I2C_AddressNack (void) { Run(ADDRESS_NACK); }

/** \ingroup i2c_tests
    \brief Abort an active read and compare the count with the received prefix. */
void I2C_ActiveAbort (void) { Run(ACTIVE_ABORT); }

/** \ingroup i2c_tests
    \brief Release SDA using bus clear and verify subsequent communication. */
void I2C_BusRecovery (void) { Run(RECOVERY); }

/** \ingroup i2c_tests
    \brief Check active Master mode, direction and idle status. */
void I2C_GetStatus (void) { Run(STATUS_TEST); }

/** \ingroup i2c_tests
    \brief Reject overlapping requests without disturbing the active transfer. */
void I2C_MasterBusy (void) { Run(BUSY_TEST); }

/** \ingroup i2c_tests
    \brief Verify framing, error responses, readback and protocol reset. */
void I2C_ServerProtocol (void) { Run(PROTOCOL); }

/** \ingroup i2c_tests
    \brief Exercise SlaveTransmit with the Server acting as Master Receiver. */
void I2C_SlaveTransmit (void) { Run(TRANSMIT); }

/** \ingroup i2c_tests
    \brief Exercise SlaveReceive with the Server acting as Master Transmitter. */
void I2C_SlaveReceive (void) { Run(RECEIVE); }

/** \ingroup i2c_tests
    \brief Alternate Master and Slave transfers within one driver initialization. */
void I2C_RoleSwitch (void) { Run(CHANGE_ROLE); }
#endif
