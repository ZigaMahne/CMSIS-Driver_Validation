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
 * Title:       I2C Server communication protocol
 *
 * -----------------------------------------------------------------------------
 */

#ifndef I2C_SERVER_PROTOCOL_H_
#define I2C_SERVER_PROTOCOL_H_

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "Driver_I2C.h"

// Requests contain 30 printable ASCII characters, padded with spaces.
// Responses use explicit little-endian fields. Both end in CRC-16/CCITT-FALSE.
#define DV_VERSION     2U
#define DV_FRAME      32U
#define DV_TEXT       30U
#define DV_MAX      1024U
#define DV_BLOCK      16U
#define DV_LENGTHS    1U, 2U, 3U, 4U, 32U, 255U, 256U, 257U, 1024U

enum DV_Command { DV_INVALID, DV_INFO, DV_PREP, DV_RESULT, DV_RX, DV_RESET };
enum DV_Operation { DV_NONE, DV_MT, DV_MR, DV_ST, DV_SR, DV_RS, DV_BC };
enum DV_Result { DV_OK, DV_BAD_CRC, DV_BAD_COMMAND, DV_BAD_PARAM, DV_NO_RESULT,
                 DV_DRIVER, DV_TIMEOUT, DV_DATA, DV_SEQUENCE };

// Reply offsets. The last 16 payload bytes hold command-specific data.
enum DV_Field { DV_F_VERSION = 2, DV_F_COMMAND, DV_F_ID, DV_F_STATUS = 8, DV_F_OP, DV_F_FAST, DV_F_SEED, DV_F_LENGTH,
                DV_F_RETURN_CODE = 14, DV_F_EVENTS = 18, DV_F_COUNT = 22, DV_F_STATE = 26, DV_F_DONE, DV_F_DATA_CRC };
#define DV_STATE_ERROR  0x39U  // busy, general call, arbitration lost or bus error

typedef struct {
  uint32_t id;
  uint16_t length;
  uint8_t op;
  uint8_t fast;
  uint8_t seed;
} DV_Request;

static inline const char *DV_Name (unsigned op) {
  static const char *const names[] = { "--", "MT", "MR", "ST", "SR", "RS", "BC" };
  return (op <= DV_BC) ? names[op] : "??";
}

static inline uint16_t DV_Crc (const uint8_t *data, uint32_t len) {
  uint16_t crc = 0xFFFFU;
  while (len-- != 0U) {
    crc ^= (uint16_t)(*data++ << 8);
    for (unsigned i = 0U; i < 8U; ++i) {
      crc = (uint16_t)((crc << 1) ^ ((crc & 0x8000U) ? 0x1021U : 0U));
    }
  }
  return crc;
}

static inline void DV_Put16 (uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}

static inline void DV_Put32 (uint8_t *p, uint32_t v) {
  DV_Put16(p, (uint16_t)v);
  DV_Put16(p + 2, (uint16_t)(v >> 16));
}

static inline uint16_t DV_Get16 (const uint8_t *p) {
  return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t DV_Get32 (const uint8_t *p) {
  return DV_Get16(p) | ((uint32_t)DV_Get16(p + 2) << 16);
}

static inline void DV_Seal (uint8_t *p) {
  DV_Put16(p + DV_TEXT, DV_Crc(p, DV_TEXT));
}

static inline bool DV_Valid (const uint8_t *p) {
  return DV_Get16(p + DV_TEXT) == DV_Crc(p, DV_TEXT);
}

static inline uint8_t DV_Status (ARM_I2C_STATUS s) {
  return (uint8_t)(s.busy | (s.mode << 1) | (s.direction << 2) | (s.general_call << 3) |
                   (s.arbitration_lost << 4) | (s.bus_error << 5));
}

static inline uint8_t DV_Byte (uint32_t i, uint8_t seed) {
  return (uint8_t)(seed + 37U * i + (i >> 8));
}

static inline void DV_Pattern (uint8_t *data, uint32_t len, uint8_t seed) {
  for (uint32_t i = 0U; i < len; ++i) { data[i] = DV_Byte(i, seed); }
}

static inline bool DV_Matches (const uint8_t *p, const DV_Request *r) {
  return DV_Get32(p + DV_F_ID) == r->id && p[DV_F_OP] == r->op && p[DV_F_FAST] == r->fast &&
         p[DV_F_SEED] == r->seed && DV_Get16(p + DV_F_LENGTH) == r->length;
}
#endif
