# I2C CMSIS-Driver Validation Example

This example validates the **I2C1 driver** on the STMicroelectronics [**B-U585I-IOT02A**](https://www.st.com/en/evaluation-tools/b-u585i-iot02a.html) development board.

---

## Overview

The application tests the driver against the [CMSIS-Driver I2C Interface Specification](https://arm-software.github.io/CMSIS_6/latest/Driver/group__i2c__interface__gr.html).
The device under test (DUT) operates as both Master and Slave. The [I2C Server](../../../Tools/I2C_Server/STM32F429I-DISC1/README.md) takes the opposite role during each data transfer.

This example was created using the CMSIS-Driver Validation [**Template**](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Template/README.md) application.

---

## Configuration

Select tests, bus speed, addresses and timeouts in [DV_I2C_Config.h](RTE/CMSIS_Driver_Validation/DV_I2C_Config.h).

I2C1 uses GPDMA1 Channel 0 for receive and Channel 1 for transmit in both Master and Slave modes.

The default configuration enables 21 of 23 tests. Address NACK and Active Abort are disabled.
The Server listens at `0x50` and the DUT uses `0x30` in Slave mode.
Keep `0x43` unused for the address NACK test.

---

## Requirements

### **Hardware**

- STMicroelectronics [**B-U585I-IOT02A**](Board/B-U585I-IOT02A/README.md) board (DUT)
- STMicroelectronics [**STM32F429I-DISC1**](https://www.st.com/en/evaluation-tools/32f429idiscovery.html) board (I2C Server)
- One ST-LINK USB data cable per board

### **Software**

- [Visual Studio Code](https://code.visualstudio.com/) with the [Arm Keil Studio Pack](https://marketplace.visualstudio.com/items?itemName=Arm.keil-studio-pack)
- Arm Compiler 6
- Serial terminal such as PuTTY or Tera Term

---

## Usage Instructions

1. With both boards powered off, connect the DUT to the I2C Server.

   | Signal | B-U585I-IOT02A (DUT) | STM32F429I-DISC1 (I2C Server) |
   |--------|-----------------------|-------------------------------|
   | SCL | CN13 pin 10, D15 / PB8 | P1 pin 53 / PA8 |
   | SDA | CN13 pin 9, D14 / PB9 | P1 pin 54 / PC9 |
   | DUT_READY | CN14 pin 5, D4 / PE7, output | P1 pin 44 / PC11, input |
   | SERVER_SYNC | CN14 pin 6, D5 / PE0, input | P1 pin 43 / PC12, output |
   | GND | CN13 pin 7 | P1 pin 63 |

   Keep the wires short. SCL and SDA require pull-ups. Account for the pull-ups on the Server board.
2. Connect each board to the PC through its own ST-LINK USB port. Keep the supply rails separate.
3. Build and flash the [I2C Server solution](../../../Tools/I2C_Server/STM32F429I-DISC1/I2C_Server.csolution.yml) on the STM32F429I-DISC1.
   Start the Server and wait for green LED **LD3**.
4. Open the DUT's **ST-LINK Virtual COM Port** (USART1) at **115200 baud, 8-N-1** with no flow control.
5. Open the [CMSIS_DV solution](CMSIS_DV.csolution.yml) in Visual Studio Code. Build and run **I2C** for **STM32U585AIIx**.
6. Read the test report in the terminal. Once both synchronization signals are low, reset the DUT to repeat the tests.

---

## Example Test Results

The following example shows a successful run with all 21 tests enabled.

```
CMSIS-Driver_Validation v3.1.0 CMSIS-Driver I2C Test Report   Dec 17 2026   15:10:07 

TEST 01: I2C_GetCapabilities              PASSED
TEST 02: I2C_Initialization               PASSED
TEST 03: I2C_PowerControl                 
  DV_I2C.c (194): [WARNING] Low power is not supported
                                          PASSED
TEST 04: I2C_SetBusSpeed                  
  DV_I2C.c (241): [WARNING] High speed is not supported
                                          PASSED
TEST 05: I2C_SetOwnAddress                PASSED
TEST 06: I2C_BusClear                     PASSED
TEST 07: I2C_AbortTransfer                PASSED
TEST 08: I2C_CheckInvalidInit             PASSED
TEST 09: I2C_ServerIdentity               PASSED
TEST 10: I2C_MasterWrite                  PASSED
TEST 11: I2C_MasterRead                   PASSED
TEST 12: I2C_RepeatedStart                PASSED
TEST 13: I2C_AddressNack                  NOT EXECUTED
TEST 14: I2C_ActiveAbort                  NOT EXECUTED
TEST 15: I2C_BusRecovery                  PASSED
TEST 16: I2C_GetVersion                   PASSED
TEST 17: I2C_GetStatus                    PASSED
TEST 18: I2C_CheckInvalidParameter        PASSED
TEST 19: I2C_MasterBusy                   PASSED
TEST 20: I2C_ServerProtocol               PASSED
TEST 21: I2C_SlaveTransmit                PASSED
TEST 22: I2C_SlaveReceive                 PASSED
TEST 23: I2C_RoleSwitch                   PASSED

Test Summary: 23 Tests, 21 Passed, 0 Failed.
Test Result: PASSED
```

> Note: Some warnings may indicate optional features not supported by the hardware.