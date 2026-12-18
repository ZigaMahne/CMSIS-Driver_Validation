# I2C Server Application for STM32F429I-DISC1

The **I2C Server** runs on the STMicroelectronics **STM32F429I-DISC1** board.
It supports CMSIS-Driver I2C validation in both Master and Slave modes.

---

## Overview

The Device Under Test (DUT) acts as Master for all commands and responses.
For DUT Slave tests, the Server becomes Master for one data transfer, then returns to Slave mode.

[I2C_Server.cproject.yml](I2C_Server.cproject.yml) includes CMSIS-RTOS2 (RTX5) and SysTick.
[main.c](Board/STM32F429I-DISC1/main.c) configures the clocks and initializes [STDOUT](Board/STM32F429I-DISC1/retarget_stdio.c) before starting RTX5.
[`app_main()`](app_main.c) starts RTX5 and calls `I2C_Server_Start()` from an application thread.
The Server thread handles DV2 commands and transfers. RTX5 supplies the 1 ms HAL tick after startup.
The Server uses [CMSIS-Driver VIO](Board/STM32F429I-DISC1/vio_STM32F429I.c) for the synchronization signals and status LEDs.

---

## Default I2C Configuration

| Parameter | Value |
|-----------|-------|
| Server peripheral | I2C3, DMA in Master and Slave modes |
| I2C3 RX | DMA1 Stream 2, Channel 3 |
| I2C3 TX | DMA1 Stream 4, Channel 3 |
| CPU clock | 168 MHz |
| I2C3 peripheral clock (APB1) | 42 MHz |
| Server address (7-bit) | `0x50` |
| DUT Slave address (7-bit) | `0x30` |
| Command and response speed | Standard (100 kHz) |
| Data transfer speed | Standard or Fast, selected by `PREP` |
| Maximum transfer length | 1024 bytes |
| Transfer timeout | 1000 ms |
| Synchronization timeout | 2000 ms |

[RTE_Device.h](Board/STM32F429I-DISC1/RTE/Device/STM32F429ZITx/RTE_Device.h) enables both DMA streams.
I2C3 event and error interrupts handle address matching, STOP and NACK.

Use the same addresses and synchronization timeout in [I2C_Server_Config.h](Config/I2C_Server_Config.h)
and the DUT's [DV_I2C_Config.h](../../../Examples/I2C/B-U585I-IOT02A/RTE/CMSIS_Driver_Validation/DV_I2C_Config.h).

---

## Hardware Connections

With both boards powered off, connect the [B-U585I-IOT02A DUT](../../../Examples/I2C/B-U585I-IOT02A/README.md) to the Server.

| Signal | B-U585I-IOT02A (DUT, I2C1) | STM32F429I-DISC1 (Server, I2C3) |
|--------|-----------------------------|--------------------------------|
| SCL | CN13 pin 10, D15 / PB8 | P1 pin 53 / PA8 |
| SDA | CN13 pin 9, D14 / PB9 | P1 pin 54 / PC9 |
| DUT_READY | CN14 pin 5, D4 / PE7, output | P1 pin 44 / PC11, input |
| SERVER_SYNC | CN14 pin 6, D5 / PE0, input | P1 pin 43 / PC12, output |
| GND | CN13 pin 7 | P1 pin 63 |

Power each board through its own ST-LINK USB connector. Keep the supply rails separate.
SCL and SDA need pull-ups. Account for the pull-ups already fitted on the Server board.
At idle, SCL and SDA are high and both GPIO signals are low.

Server STDOUT uses USART2 (PD5 TX, PD6 RX) at **115200 baud, 8-N-1**. The DUT provides the test report.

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

Open [I2C_Server.csolution.yml](I2C_Server.csolution.yml) and build for **STM32F429ZITx** with Arm Compiler 6.

| Target | Description |
|--------|-------------|
| **Debug** | Debug information enabled, optimized for debugging. |
| **Release** | Balanced optimization. |

Flash and start the Server before the DUT. Green LD3 indicates readiness. Red LD4 indicates a synchronization or transfer fault.
Read the test report on the DUT's ST-LINK virtual COM port at **115200 baud, 8-N-1**.
