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
 * Title:       I2C Server application
 *
 * -----------------------------------------------------------------------------
 */

// I2C validation Server. The DUT always controls command transactions.
#include "I2C_Server.h"
#include "I2C_Server_Config.h"
#include "I2C_Server_HW.h"
#include "I2C_Server_Protocol.h"
#include "cmsis_os2.h"

extern ARM_DRIVER_I2C ARM_Driver_I2C_(I2C_SERVER_DRV_NUM);

static ARM_DRIVER_I2C *const drv = &ARM_Driver_I2C_(I2C_SERVER_DRV_NUM);
static osThreadId_t server_thread;
static volatile bool stopping;
static uint64_t server_stack[4096U / sizeof(uint64_t)];
static const osThreadAttr_t server_attr = {
  .name       = "I2C_Server_Thread",
  .attr_bits  = osThreadJoinable,
  .stack_mem  = server_stack,
  .stack_size = sizeof(server_stack)
};

static volatile uint32_t events, completions;
static uint8_t command[DV_FRAME], reply[DV_FRAME], result[DV_FRAME];
static uint8_t data[DV_MAX], token;
static DV_Request request;
static bool prepared, have_result;

static void SignalEvent (uint32_t event) {
  events |= event;
  if (event & ARM_I2C_EVENT_TRANSFER_DONE) { ++completions; }
}

static bool WaitReady (bool level) {
  uint32_t start = Board_TimeMs();
  while (Board_DutReady() != level) {
    if (stopping || Board_TimeMs() - start >= I2C_SYNC_TIMEOUT_MS) { return false; }
    // The peer holds each handshake level until we acknowledge it.
    (void)osDelay(1U);
  }
  return !stopping;
}

static bool Listen (void) {
  return drv->Control(ARM_I2C_OWN_ADDRESS, I2C_SERVER_ADDRESS) == ARM_DRIVER_OK;
}

static void Header (uint8_t *p, uint8_t code, uint8_t status, uint32_t id) {
  memset(p, 0, DV_FRAME);
  p[0] = 'D';
  p[1] = 'V';
  p[DV_F_VERSION] = DV_VERSION;
  p[DV_F_COMMAND] = 0x80U | code;
  DV_Put32(p + DV_F_ID, id);
  p[DV_F_STATUS] = status;
}

static void Describe (uint8_t *p) {
  p[DV_F_OP] = request.op;
  p[DV_F_FAST] = request.fast;
  p[DV_F_SEED] = request.seed;
  DV_Put16(p + DV_F_LENGTH, request.length);
}

// Parse fixed-width fields without accepting signs, prefixes or trailing junk.
static bool Number (unsigned pos, unsigned width, unsigned radix, uint32_t *out) {
  uint32_t value = 0U;
  while (width-- != 0U) {
    uint8_t c = command[pos++];
    if (c >= '0' && c <= '9') { c -= '0'; }
    else if (radix == 16U && c >= 'A' && c <= 'F') { c -= 'A' - 10; }
    else { return false; }
    value = radix * value + c;
  }
  *out = value;
  return true;
}

static bool Padding (unsigned pos) {
  while (pos < DV_TEXT) {
    if (command[pos++] != ' ') { return false; }
  }
  return true;
}

static bool Prepare (void) {
  uint32_t id, n, seed;
  uint8_t op;
  for (op = DV_MT; op <= DV_BC; ++op) {
    if (memcmp(command + 18, DV_Name(op), 2) == 0) { break; }
  }
  if (op > DV_BC || command[17] != ' ' || command[20] != ' ' ||
      command[22] != ' ' || command[27] != ' ' ||
      (command[21] != 'S' && command[21] != 'F') ||
      !Number(9, 8, 16, &id) || !id || !Number(23, 4, 10, &n) ||
      !n || n > DV_MAX || !Number(28, 2, 16, &seed)) { return false; }

  request = (DV_Request){ id, (uint16_t)n, op, command[21] == 'F', (uint8_t)seed };
  have_result = false;
  prepared = true;
  token = 0U;
  DV_Pattern(data, n, request.seed);
  if (op == DV_MT || op == DV_ST) {
    // A missing byte must never match data retained from a previous test.
    for (unsigned i = 0U; i < n; ++i) { data[i] ^= 0xFFU; }
  }
  Header(reply, DV_PREP, DV_OK, id);
  Describe(reply);
  return true;
}

static void ProcessCommand (void) {
  uint32_t id, offset, n;
  prepared = false;
  if (!DV_Valid(command)) {
    Header(reply, DV_INVALID, DV_BAD_CRC, 0U);
  } else if (!memcmp(command, "DV2 GET INFO", 12) && Padding(12)) {
    Header(reply, DV_INFO, DV_OK, 0U);
    DV_Put16(reply + DV_F_LENGTH, DV_MAX);
    reply[14] = I2C_SERVER_ADDRESS;
    reply[15] = I2C_DUT_ADDRESS;
    reply[16] = 0x0FU; // MT, MR, ST, SR
    reply[17] = 3U;    // Standard and Fast
  } else if (!memcmp(command, "DV2 RESET", 9) && Padding(9)) {
    have_result = false;
    Header(reply, DV_RESET, DV_OK, 0U);
  } else if (!memcmp(command, "DV2 PREP ", 9)) {
    if (!Prepare()) { Header(reply, DV_PREP, DV_BAD_PARAM, 0U); }
  } else if (!memcmp(command, "DV2 GET RESULT ", 15) && Number(15, 8, 16, &id) && Padding(23)) {
    if (have_result && id == request.id) { memcpy(reply, result, DV_FRAME); }
    else { Header(reply, DV_RESULT, DV_NO_RESULT, id); }
  } else if (!memcmp(command, "DV2 GET RX ", 11) && Number(11, 8, 16, &id) &&
             command[19] == ' ' && command[24] == ' ' && Padding(27) &&
             Number(20, 4, 10, &offset) && Number(25, 2, 10, &n)) {
    Header(reply, DV_RX, DV_NO_RESULT, id);
    if (have_result && id == request.id && (request.op == DV_MT || request.op == DV_ST)) {
      if (!n || n > DV_BLOCK || offset + n > request.length) { reply[DV_F_STATUS] = DV_BAD_PARAM; }
      else {
        reply[DV_F_STATUS] = DV_OK;
        DV_Put16(reply + DV_F_LENGTH, (uint16_t)n);
        memcpy(reply + 14, data + offset, n);
      }
    }
  } else {
    Header(reply, DV_INVALID, DV_BAD_COMMAND, 0U);
  }
  DV_Seal(reply);
}

static void Snapshot (int32_t rc, uint8_t status, int32_t count, uint8_t state) {
  Header(result, DV_RESULT, status, request.id);
  Describe(result);
  DV_Put32(result + DV_F_RETURN_CODE, (uint32_t)rc);
  DV_Put32(result + DV_F_EVENTS, events);
  DV_Put32(result + DV_F_COUNT, (uint32_t)count);
  result[DV_F_STATE] = state;
  result[DV_F_DONE] = (uint8_t)completions;
  DV_Put16(result + DV_F_DATA_CRC, DV_Crc(data, request.length));
  have_result = true;
}

static uint8_t CheckData (unsigned expected, int32_t count, uint8_t state) {
  if (events != ARM_I2C_EVENT_TRANSFER_DONE || completions != expected ||
      count != request.length || (state & DV_STATE_ERROR)) { return DV_DRIVER; }
  if (request.op == DV_RS && token != request.seed) { return DV_SEQUENCE; }
  for (uint32_t i = 0U; i < request.length; ++i) {
    if (data[i] != DV_Byte(i, request.seed)) { return DV_DATA; }
  }
  return DV_OK;
}

#ifdef I2C_SERVER_RX_STOP_COUNT
// Keep the board counter expression independent of local transfer variables.
static uint32_t RxStopCount (void) {
  return I2C_SERVER_RX_STOP_COUNT();
}
#endif

// The DUT releases DUT_READY after STOP. Slave reads end with a Master NACK.
// A board with a STOP counter can also verify the end of each received write.
static bool Slave (uint8_t *rx, uint8_t *tx, uint32_t size, bool test) {
#ifdef I2C_SERVER_RX_STOP_COUNT
  uint32_t stops = RxStopCount();
#endif
  unsigned expected = (rx && tx) ? 2U : 1U;
  int32_t rc = ARM_DRIVER_OK;
  events = 0U;
  completions = 0U;
  if (rx) { rc = drv->SlaveReceive(rx, tx ? 1U : size); }
  if (rc == ARM_DRIVER_OK && tx) { rc = drv->SlaveTransmit(tx, size); }
  if (rc != ARM_DRIVER_OK || !Board_DutReady()) { return false; }
  Board_Sync(true);
  uint32_t start = Board_TimeMs();
  for (;;) {
    if (!Board_DutReady() && Board_BusIdle()) {
#ifdef I2C_SERVER_RX_STOP_COUNT
      if (tx || RxStopCount() != stops) { break; }
#else
      break;
#endif
    }
    if (stopping || Board_TimeMs() - start >= I2C_SYNC_TIMEOUT_MS) { return false; }
  }
  uint8_t state = DV_Status(drv->GetStatus());
  int32_t count = drv->GetDataCount();
  if (drv->Control(ARM_I2C_OWN_ADDRESS, 0U) != ARM_DRIVER_OK) { return false; }
  if (count == -1) { count = drv->GetDataCount(); }
  // A STOP between the token and the read invalidates a repeated START.
  bool single = true;
#ifdef I2C_SERVER_RX_STOP_COUNT
  single = (uint32_t)(RxStopCount() - stops) == (tx ? 0U : 1U);
#endif
  if (test) {
    Snapshot(rc, single ? CheckData(expected, count, state) : DV_SEQUENCE, count, state);
  } else if (!single || count != DV_FRAME || events != ARM_I2C_EVENT_TRANSFER_DONE ||
             completions != 1U || (state & DV_STATE_ERROR)) { return false; }
  return Listen();
}

static bool Master (void) {
  if (drv->Control(ARM_I2C_OWN_ADDRESS, 0U) != ARM_DRIVER_OK ||
      !Board_MasterSpeed(request.fast != 0U) || !Board_DutReady() || !Board_BusIdle()) {
    return false;
  }
  events = 0U;
  completions = 0U;
  int32_t rc = (request.op == DV_ST) ?
    drv->MasterReceive(I2C_DUT_ADDRESS, data, request.length, false) :
    drv->MasterTransmit(I2C_DUT_ADDRESS, data, request.length, false);
  if (rc != ARM_DRIVER_OK) { return false; }
  uint32_t start = Board_TimeMs();
  while (!completions || drv->GetStatus().busy || !Board_BusIdle()) {
    if (stopping || !Board_DutReady() || Board_TimeMs() - start >= I2C_TIMEOUT_MS) {
      (void)drv->Control(ARM_I2C_ABORT_TRANSFER, 0U);
      return false;
    }
  }
  int32_t count = drv->GetDataCount();
  uint8_t state = DV_Status(drv->GetStatus());
  Snapshot(rc, CheckData(1U, count, state), count, state);
  if (!Board_MasterSpeed(false) || !Listen()) { return false; }
  Board_Sync(true);
  return WaitReady(false);
}

static bool Recovery (void) {
  if (!Board_DutReady() || !Board_BusIdle()) { return false; }
  Board_Stop(drv);
  uint8_t clocks = Board_I2C_HoldSda();
  bool released = WaitReady(false);
  if (!Board_Start(drv) || !released || !Board_BusIdle() || !Listen()) { return false; }
  Header(result, DV_RESULT, clocks == 3U ? DV_OK : DV_SEQUENCE, request.id);
  Describe(result);
  DV_Put32(result + DV_F_COUNT, clocks);
  have_result = true;
  return true;
}

enum Phase { COMMAND_RX, RESPONSE_TX, DATA_SLAVE, DATA_MASTER, BUS_CLEAR };

static bool Session (void) {
  enum Phase phase = COMMAND_RX;
  if (!Board_Start(drv) || !Listen()) { return false; }
  prepared = false;
  have_result = false;
  Board_SetReady(true);
  for (;;) {
    if (phase == COMMAND_RX) {
      // Waiting for the next command has no deadline.
      while (!Board_DutReady()) {
        if (stopping) { return false; }
        (void)osDelay(1U);
      }
    } else if (!WaitReady(true)) { return false; }
    if (stopping || !Board_BusIdle()) { return false; }
    switch (phase) {
      case COMMAND_RX:
        if (!Slave(command, NULL, DV_FRAME, false)) { return false; }
        ProcessCommand();
        phase = RESPONSE_TX;
        break;
      case RESPONSE_TX:
        if (!Slave(NULL, reply, DV_FRAME, false)) { return false; }
        Board_SetError(false);
        phase = COMMAND_RX;
        if (prepared) {
          prepared = false;
          if (request.op == DV_ST || request.op == DV_SR) { phase = DATA_MASTER; }
          else if (request.op == DV_BC) { phase = BUS_CLEAR; }
          else { phase = DATA_SLAVE; }
        }
        break;
      case DATA_SLAVE:
        if (!Slave(request.op == DV_RS ? &token : (request.op == DV_MT ? data : NULL),
                   request.op == DV_MT ? NULL : data, request.length, true)) { return false; }
        phase = COMMAND_RX;
        break;
      case DATA_MASTER:
        if (!Master()) { return false; }
        phase = COMMAND_RX;
        break;
      case BUS_CLEAR:
        if (!Recovery()) { return false; }
        phase = COMMAND_RX;
        break;
    }
    // Commit the next phase before acknowledging the end of this handshake.
    Board_Sync(false);
  }
}

// The worker owns the peripheral until it releases the bus and exits.
static void I2C_Server_Thread (void *argument) {
  (void)argument;

  while (!stopping) {
    // A stale request at startup or after a fault cannot authorize a Master.
    while (Board_DutReady() && !stopping) {
      Board_SetError(true);
      (void)osDelay(1U);
    }
    if (stopping) { break; }

    (void)Session();
    Board_SetReady(false);
    Board_Stop(drv);
    Board_Sync(false);
    if (!stopping) {
      Board_SetError(true);
      (void)osDelay(1U);
    }
  }
  Board_SetError(false);
}

// Start the Server from an application thread after kernel startup.
int32_t I2C_Server_Start (void) {
  if (server_thread != NULL || !I2C_Server_PinsInitialize()) { return -1; }
  if (drv->Initialize(SignalEvent) != ARM_DRIVER_OK) { return -1; }

  stopping = false;
  server_thread = osThreadNew(I2C_Server_Thread, NULL, &server_attr);
  if (server_thread == NULL) {
    (void)drv->Uninitialize();
    return -1;
  }
  return 0;
}

// Join the worker before uninitializing the driver or reusing its stack.
int32_t I2C_Server_Stop (void) {
  if (server_thread == NULL || server_thread == osThreadGetId()) { return -1; }
  stopping = true;
  if (osThreadJoin(server_thread) != osOK) { return -1; }
  server_thread = NULL;
  return (drv->Uninitialize() == ARM_DRIVER_OK) ? 0 : -1;
}
