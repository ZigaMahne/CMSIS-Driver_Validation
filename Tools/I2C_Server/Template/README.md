# I2C Server Template Application

This template provides an **I2C Server** for CMSIS-Driver Validation on a board with a CMSIS I2C driver
and a compatible [Board Layer](https://open-cmsis-pack.github.io/cmsis-toolbox/ReferenceApplications/).

---

## Overview

The device under test (DUT) sends commands as Master. The Server listens as Slave.
For DUT Slave tests, the Server becomes Master for one transfer, then resumes listening.

[I2C_Server.cproject.yml](I2C_Server.cproject.yml) includes CMSIS-RTOS2 (RTX5) and SysTick.
The Board Layer calls [`app_main()`](app_main.c) to start the kernel.
`I2C_Server_Start()` creates the Server thread. Another application thread can call
`I2C_Server_Stop()` to release the bus and shut down the driver.

---

## Default I2C Configuration

| Parameter | Value |
|-----------|-------|
| I2C driver | `ARDUINO_UNO_I2C` or `CMSIS_DRIVER_I2C` from the board layer |
| GPIO driver | `Driver_GPIO0` |
| Server address (7-bit) | `0x50` |
| DUT Slave address (7-bit) | `0x30` |
| Command and response speed | Standard (100 kHz) |
| Data transfer speed | Standard or Fast, selected by `PREP` |
| Maximum transfer length | 1024 bytes |
| Transfer timeout | 1000 ms |
| Synchronization timeout | 2000 ms |

Set the driver instances, pins and timeouts in [I2C_Server_Config.h](Config/I2C_Server_Config.h).
Use the same addresses and synchronization timeout on the DUT.

---

## Hardware Connections

Connect the following signals with both boards powered off.

| Signal | Server | DUT |
|--------|--------|-----|
| SCL | I2C clock | I2C clock |
| SDA | I2C data | I2C data |
| DUT_READY | D4, input | Output |
| SERVER_SYNC | D5, output | Input |
| GND | Ground | Ground |

SCL and SDA need pull-ups. Both synchronization pins idle low.
The defaults use `BOARD_I2C_SCL` and `BOARD_I2C_SDA`. If the board header omits these definitions,
set `I2C_SCL_PIN` and `I2C_SDA_PIN` in the configuration file to the GPIO identifiers of the active I2C pins.
[I2C_Server_HW.c](Config/I2C_Server_HW.c) samples both lines and temporarily controls them during bus recovery.
The driver must restore their I2C function on power-up.

For repeated START, the Server checks the seed byte and two transfer completions.
To detect an intervening STOP, define `I2C_SERVER_RX_STOP_COUNT()` in the board header.
It must count STOPs following writes to the Server. CMSIS-Driver I2C has no separate STOP event.

---

## Command Protocol

The DUT writes a **32-byte command** to `0x50`, then reads a **32-byte response** in a separate transaction.
Each transaction ends with STOP. Commands contain 30 ASCII characters padded on the right with spaces.
Both commands and binary responses end with a little-endian CRC-16/CCITT-FALSE over the first 30 bytes.

Two additional GPIO signals synchronize each phase. The DUT raises `DUT_READY` to request the phase.

| Server operation | When the Server raises `SERVER_SYNC` |
|------------------|-------------------------------------|
| Slave | After preparing its buffer, before the DUT starts the transfer. |
| Master | After completing the transfer and returning to Slave mode. |
| Bus clear | After pulling SDA low. The Server releases SDA after three SCL pulses or a 100 ms timeout. |

The DUT lowers `DUT_READY`, then the Server lowers `SERVER_SYNC`. Both must be low before the next request.

### Supported Commands

| Command | Description |
|---------|-------------|
| `DV2 GET INFO` | Read Server capabilities and addresses. |
| `DV2 PREP id op speed len seed` | Prepare one data transfer or bus clear operation. |
| `DV2 GET RESULT id` | Read the saved result for this transfer. |
| `DV2 GET RX id offset count` | Read bytes received by the Server during `MT` or `ST`. |
| `DV2 RESET` | Discard the saved result. |

## Command Parameters

Pad numeric fields with leading zeros. Use uppercase letters for hexadecimal values.

| Parameter | Description |
|-----------|-------------|
| `id` | Nonzero transfer ID, 8 hexadecimal digits. |
| `op` | DUT operation. `MT` / `MR` = Master Transmit / Receive, `ST` / `SR` = Slave Transmit / Receive, `RS` = repeated START, `BC` = bus clear. |
| `speed` | `S` = Standard (100 kHz), `F` = Fast (400 kHz nominal). |
| `len` | Transfer length in bytes, 4 decimal digits (1 to 1024). |
| `seed` | Data pattern seed, 2 hexadecimal digits. |
| `offset` | Zero-based receive buffer offset, 4 decimal digits. |
| `count` | Bytes to read, 2 decimal digits (1 to 16). |

## Response Formats

Each binary response starts with `DV`, version `0x02`, a response code, a 32-bit transfer ID and a status byte (`0` = success).
Multi-byte fields use little-endian order. [I2C_Server_Protocol.h](Include/I2C_Server_Protocol.h) defines the byte offsets and status codes.

| Command | Code | Response data |
|---------|------|---------------|
| `GET INFO` | `0x81` | Maximum length, Server and DUT addresses, supported roles and speeds. |
| `PREP` | `0x82` | Accepted operation, speed, seed and length. |
| `GET RESULT` | `0x83` | Transfer parameters, driver return code, events, byte count, driver status, completion count and data CRC. For `BC`, the count reports SCL pulses. |
| `GET RX` | `0x84` | Number of bytes returned and up to 16 received bytes. |
| `RESET` | `0x85` | Status only. |

---

## Communication Example

The DUT writes four bytes at 100 kHz and reads them back. Arrows show DUT writes (`->`) and reads (`<-`).
The example shows decoded responses and omits padding and frame CRCs.

```text
-> DV2 GET INFO                     <- Server 0x50, DUT 0x30, max 1024 bytes
-> DV2 PREP 0000002A MT S 0004 84   <- OK, ID 0000002A
-> 84 A9 CE F3                         (four data bytes, hex)
-> DV2 GET RESULT 0000002A          <- OK, count 4, data CRC 0x5A23
-> DV2 GET RX 0000002A 0000 04      <- 84 A9 CE F3
-> DV2 RESET                        <- OK
```

---

## Build Targets

1. Open [I2C_Server.csolution.yml](I2C_Server.csolution.yml), select a target and assign its Board Layer.
2. Choose a Board Layer that calls `app_main()` and provides I2C, GPIO, virtual I/O and standard output.
   Reserve SysTick for RTX5. Supply a separate HAL time base if the board needs one.
   The driver must support Standard and Fast speeds and allow both Slave buffers to be registered for repeated START.
   Check the pin mappings in the configuration file before running the Server.
3. Build with Arm Compiler 6, flash the Server and start it before the DUT.

| Target | Description |
|--------|-------------|
| **Debug** | Debug information and startup message on standard output. |
| **Release** | Balanced optimization without console output. |

With the default configuration, `vioLED0` indicates readiness and `vioLED1` indicates a fault.
The DUT prints the test report.

To port the Server, adapt [I2C_Server_HW.c](Config/I2C_Server_HW.c) and the board connections
in [I2C_Server.cproject.yml](I2C_Server.cproject.yml). Keep the [hardware interface](Include/I2C_Server_HW.h)
and [DV2 protocol](Include/I2C_Server_Protocol.h) unchanged.
