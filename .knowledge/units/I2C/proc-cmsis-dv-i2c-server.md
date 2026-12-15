---
id: proc-cmsis-dv-i2c-server
type: procedure
title: "Create or update an I2C Server project for CMSIS-Driver validation"
summary: "Configure an I2C Server for DUT commands, Master and Slave transfers, GPIO synchronization and bus recovery."
status: draft
domain: project
license: Apache-2.0
triggers:
  - "Create an I2C Server project for CMSIS-Driver validation"
  - "Configure the I2C Server in I2C_Server_Config.h"
  - "Check DUT_READY and SERVER_SYNC during I2C role changes"
  - "Check DV2 commands and bus recovery on the I2C Server"
references:
  - proc-cmsis-dv-i2c-dut
---

# Create or update the Server project for CMSIS-Driver I2C validation

Use `<board_given_by_user>` as the I2C Server.
The Server supplies the signals and data for the communication tests.
The device under test (DUT) runs the CMSIS-Driver I2C validation tests and produces the report.
The Server receives commands as Slave.
For a DUT Slave test, the Server becomes Master for one transfer.
It then returns to Slave mode.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.
Keep changes in the Server project.
Do not change shared board layers or installed pack files.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Tools/I2C_Server/Template` | Portable structure for the Server project |
| `Tools/I2C_Server/STM32F429I-DISC1` | Example of Server configuration and connections |
| `Examples/I2C` | Example of DUT configuration and connections |

Use the documentation and project settings to identify the Server project and its folder.
Identify the board model, revision, microcontroller (MCU) and processor core.

- Ask the user for essential information that the project and documentation do not provide.
- If several choices meet the requirements, ask the user to select one.

## Procedure

### 1. Identify the Server and plan the wiring

Find the board manual and schematic.
Find the MCU datasheet, reference manual and errata.
Check the board model, revision, MCU and core against these documents.

1. Identify the available I2C peripherals.
2. Trace each route from the MCU pins to the connector pins.
3. Identify the jumpers and solder bridges on each route.
4. Check for conflicts with the debug probe's Virtual COM Port, diagnostics and other board functions.
5. If several routes remain valid, ask the user to select one.

#### Locate the DUT project

If the workspace does not contain the DUT project, ask the user for its path.
Check the DUT settings in `DV_I2C_Config.h` when the project is available.
If the path is unavailable, use the pack documentation to identify the signals and voltage levels.
Record the DUT pin assignments and compatibility checks that remain open.

#### Plan the connections

For command exchange, the DUT operates as Master and the Server operates as Slave.
The table shows the B-U585I-IOT02A DUT and STM32F429I-DISC1 Server as an example.

| Signal | DUT pin | Server pin |
| --- | --- | --- |
| SCL | CN13 pin 10, PB8 | P1 pin 53, PA8 |
| SDA | CN13 pin 9, PB9 | P1 pin 54, PC9 |
| `DUT_READY` | CN14 pin 5, PE7 output | P1 pin 44, PC11 input |
| `SERVER_SYNC` | CN14 pin 6, PE0 input | P1 pin 43, PC12 output |
| Common ground | CN13 pin 7 | P1 pin 63 |

Check the documented I/O voltage levels for compatibility.
Determine whether the connections require voltage level translation.
Use open-drain outputs for SCL and SDA.
Use a pull-down on each synchronization input.

Resolve pin conflicts before you record the connections.
Record the Server pin assignments and planned connections in a wiring table.
Check the connections against the DUT wiring table when it is available.
Cite the documents and sections that describe the connections.
Record any missing pin assignments and pending hardware checks.

### 2. Select the CMSIS-Packs and board support

Select compatible releases of these packs.

- Device Family Pack (DFP)
- Board Support Pack (BSP)
- `CMSIS-Driver_Validation`

Prefer the latest releases that meet the existing constraints.
Check that the packs support the board model, revision, MCU and core.
Check compatibility with the validation release and command protocol that the DUT uses.
Resolve the dependencies on CMSIS, CMSIS-RTX and CMSIS-Compiler.
Record the pack, driver and compiler versions.

#### Board layer

First, search the workspace for a CMSIS template, example project or board layer.
Then search the selected packs.
Use the available components to prepare the board layer for the project.

Check that the board layer provides the following support.

- Startup code
- System and clock initialization
- Linker settings and memory configuration
- Board initialization

Use the `add-board-layer` skill when applicable.
Reuse a compatible board layer without changes if possible.
If the layer needs changes, copy it into the Server project first.
Keep board-specific changes and workarounds in the Server project.

#### Drivers and peripherals

Select the I2C driver implementation.
Check that `Driver_I2C<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.
The DUT and Server use independent driver instance numbers.

Identify the I2C clock source and the bus speeds that the Server can support in each role.

Check the driver and hardware documentation for these capabilities.

- Master and Slave operation with 7-bit addresses
- Standard mode at 100 kHz and Fast mode at 400 kHz for the selected tests
- Repeated START without an intermediate STOP
- Callbacks, transfers, transfer counts, aborts and events
- Switching between Master and Slave operation on the same bus

For repeated START, the driver must accept both Slave buffers before the transfer.
Check that the board can monitor SCL and SDA and release SDA after bus recovery.

Compare the documented capabilities with the planned tests and wiring.
Record the supported features, wiring requirements and limitations.
If DUT details are missing, record the compatibility checks for later.

### 3. Create or adapt the Server project

Use the I2C Server template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Select the target and board layer for the I2C Server. Keep the filenames `I2C_Server.csolution.yml` and `I2C_Server.cproject.yml`. |
| Existing | Use the template to add the missing Server components. |

Keep one copy of the original `app_main` entry point.

Use the component identifiers from the selected packs.
Check that the project includes the selected I2C driver and the required device support.
Check that the project includes these components.

- `CMSIS:RTOS2:Keil RTX5&Source`
- `CMSIS:OS Tick:SysTick`

#### Project files

Keep these files and the board folder in the Server project.

| Purpose | Paths |
| --- | --- |
| Application | `app_main.c`, `app_main.h` |
| Configuration | `Config/I2C_Server_Config.h`, `Config/I2C_Server_HW.c` |
| Headers | `Include/I2C_Server.h`, `Include/I2C_Server_HW.h` |
| Protocol | `Include/I2C_Server_Protocol.h` |
| Server | `Source/I2C_Server.c` |
| RTOS | `RTE/CMSIS/RTX_Config.h`, `RTE/CMSIS/RTX_Config.c` |
| Board | `Board/<board_given_by_user>` |
| Documentation | `README.md` |

Keep the protocol definitions consistent with the DUT.
Put changes for the selected board in its board layer or the hardware configuration files.

#### Timing and peripherals

Use a 1 kHz RTOS tick to preserve the reference timing.
If the project requires a different tick frequency, recalculate each delay and timeout in ticks.
Keep the resulting times consistent with the timing that the DUT expects.

Configure the pins, clocks, interrupts and any required direct memory access (DMA) channels.
Use interrupt priorities that the RTOS supports.
For DMA transfers, check that the DMA controller can access the buffers.
Check buffer alignment and cache handling.

#### Buffers and memory

Check that the linker settings provide enough memory for the static buffers and the RTOS objects.

- Reserve 32 bytes each for the command, response and saved result.
- Reserve 1024 bytes for the data buffer.
- Allow 4096 bytes for each thread stack in the template.

Check that the resolved CMSIS memory map matches the board and linker layout.
Explicitly declare any external flash or RAM that the packs omit.
Check that the programming algorithm matches each flash region that you program.

#### Startup and diagnostics

Call `app_main()` once after board initialization.
Call `I2C_Server_Start()` once from an RTOS thread.
Check the return value of `I2C_Server_Start()`.
Resolve any remaining dependencies for the I2C Server context.

Keep the diagnostic method from the template or example.
Use the board layer to initialize virtual I/O (VIO) and standard input and output (STDIO).
Keep diagnostics separate from the I2C test link.
Account for the effect of diagnostics on timing.

Keep the ready and fault indicators separate from the synchronization signals.
The Debug build sends a startup message to STDOUT.

### 4. Configure the I2C Server

Update `Config/I2C_Server_Config.h` in the Server project.
Match the settings to the Server hardware, driver capabilities and planned tests.

| Setting | Required value |
| --- | --- |
| `I2C_SERVER_DRV_NUM` | Driver instance number from step 2 |
| `I2C_SERVER_BOARD_HW` | `0` for GPIO support or `1` for board support |
| `I2C_SERVER_CHECK_STOP` | `0` by default or `1` for STOP detection |
| `I2C_SERVER_HOLD_MS` | Maximum time to hold SDA low for bus recovery, normally 100 ms |

Keep the hold time shorter than the transfer timeout.

#### Command exchange

Check the command settings in `Source/I2C_Server.c` and `Include/I2C_Server_Protocol.h`.
Both drivers must support these settings.

| Parameter | DUT | Server |
| --- | --- | --- |
| Role | Master | Slave |
| Bus speed | 100 kHz | 100 kHz |
| Command | Write 32 bytes | Receive 32 bytes |
| Response | Read 32 bytes | Transmit 32 bytes |

The DUT writes the command and reads the response in separate transactions.
Each transaction has a separate handshake and ends with STOP.
Check that both projects use the same protocol version in `I2C_Server_Protocol.h`.

#### Command protocol

Keep the wire protocol unchanged.
Pad the ASCII command with spaces on the right to 30 bytes.
The response contains 30 bytes of binary data.
Both frames end with a little-endian CRC-16/CCITT-FALSE over the first 30 bytes.

| Command | Required behavior |
| --- | --- |
| `DV2 GET INFO` | Return addresses, roles, speeds and maximum length. |
| `DV2 PREP id op speed len seed` | Prepare one transfer or bus clear operation. |
| `DV2 GET RESULT id` | Return the transfer status, events, byte count and data CRC. |
| `DV2 GET RX id offset count` | Return up to 16 bytes that the Server received during `MT` or `ST`. |
| `DV2 RESET` | Discard the saved result. |

The operation names describe the DUT.
Use `S` for 100 kHz or `F` for 400 kHz.
Use eight hexadecimal digits for the nonzero transfer ID and two for the seed.
Use four decimal digits for the length and offset, and two for the count.
Select a length from 1 to 1024 bytes.
Use uppercase hexadecimal letters and leading zeros.

| Operation | Server action |
| --- | --- |
| `MT` | Receive the DUT data as Slave. |
| `MR` | Transmit data to the DUT as Slave. |
| `ST` | Read from the DUT as Master. |
| `SR` | Write to the DUT as Master. |
| `RS` | Receive one byte. Transmit data after the repeated START. |
| `BC` | Hold SDA low for the bus clear test. |

For example, `DV2 PREP 0000002A MT S 0004 84` prepares a four-byte write at 100 kHz.
After a successful response, the DUT writes `84 A9 CE F3` in hexadecimal.
Check that `DV2 GET RESULT 0000002A` returns a byte count of four.
Use `DV2 GET RX 0000002A 0000 04` to read the four bytes back.

#### Compare the Server and DUT settings

Use distinct 7-bit addresses from `0x08` to `0x77`.
Do not shift the addresses.
Check that no other device uses either address.

| Parameter | Default |
| --- | --- |
| `I2C_SERVER_ADDRESS` | `0x50` for the Server in Slave mode |
| `I2C_DUT_ADDRESS` | `0x30` for the DUT in Slave mode |
| `I2C_TIMEOUT_MS` | 1000 ms for a transfer |
| `I2C_SYNC_TIMEOUT_MS` | 2000 ms for synchronization |

Match the addresses and timeouts on both boards.
Keep the synchronization timeout longer than the transfer timeout.
Check the addresses, roles, speeds and maximum length in the `DV2 GET INFO` response.

Check that the DUT uses `I2C_SERVER_EN = 1`.
Check that both boards support the data speeds selected with `I2C_SERVER_FAST`.
The DUT buffer size must not exceed the maximum length that the Server reports.

#### References

- I2C validation settings in `Config/DV_I2C_Config.h`
- I2C validation and connections in `Examples/I2C/B-U585I-IOT02A/README.md`
- I2C Server documentation in `Tools/I2C_Server/STM32F429I-DISC1/README.md`
- Command and response formats in `Tools/I2C_Server/Template/Include/I2C_Server_Protocol.h`

### 5. Check Server portability and timing

Review the selected Server source code.
Make only the corrections that this implementation requires.
Keep the corrections in the Server project.
Preserve the wire protocol.
Record each local change.

#### Capabilities and recovery

Check that the driver can change roles between transfers.
For repeated START, register the receive and transmit buffers before you raise `SERVER_SYNC`.
Check that the Server returns to Slave mode after each Master transfer.
After a fault, wait for `DUT_READY` to go low before you accept a new request.

#### Signal control

Select one implementation with `I2C_SERVER_BOARD_HW` in the template.

| Value | Action |
| --- | --- |
| `0` | Set `I2C_SERVER_GPIO_NUM`. Map `I2C_DUT_READY_PIN`, `I2C_SERVER_SYNC_PIN`, `I2C_SCL_PIN` and `I2C_SDA_PIN`. |
| `1` | Set `I2C_SERVER_BOARD_HEADER`. Define `VIO_DUT_READY` and `VIO_SERVER_SYNC`. Check initialization with `Board_VIO_Initialized()`. |

In GPIO mode (`0`), read SCL and SDA without changing their I2C function.
In board mode (`1`), use `vioInit()` to configure the pins and indicators.
For this mode, implement these functions from `I2C_Server_HW.h` in the board layer.

- `Board_Start()` and `Board_Stop()`
- `Board_MasterSpeed()` and `Board_BusIdle()`
- `Board_TimeMs()` and `Board_I2C_HoldSda()`

Enable `I2C_SERVER_CHECK_STOP` only if `Board_Stops()` counts STOP conditions.

#### Command timing

Check the DUT sequence separately for each command.

The DUT raises `DUT_READY` to request a command, response or data transfer.
It also uses this signal to request bus clear.
Check when the Server raises `SERVER_SYNC`.

| Phase | When to raise `SERVER_SYNC` |
| --- | --- |
| Server as Slave | After the driver accepts the required buffers, before the DUT starts the transfer. |
| Server as Master | After the transfer ends and the Server listens again as Slave at 100 kHz. |
| Bus clear | After the Server pulls SDA low. |

For bus clear, release SDA after three rising edges on SCL.
Also release SDA if the DUT cancels the request or the hold time expires.
Restore the I2C pins and Slave operation.
At the end of each phase, the DUT lowers `DUT_READY` first.
The Server then lowers `SERVER_SYNC`.

Include the time for transfers, RTOS scheduling and diagnostics in the timing budget.
Keep the reference timing unless you establish that a change is necessary.
A longer Server timeout does not extend the DUT deadline.
If timing changes are necessary, agree on the changes for both devices.

After any portability or timing correction, check the paired configuration again.
Record the recovery and timing checks that still require hardware.

### 6. Build and check the Server project

1. Select the I2C Server solution, target and build context.
2. Build the Debug and Release contexts with CMSIS Developer Assistant.
3. Resolve any build errors.
4. Explain any relevant warnings.

Check these items in the project settings.

| Area | Items to check |
| --- | --- |
| Target and drivers | Resolved target and I2C driver instance |
| Interface | SCL, SDA, synchronization pins, addresses and bus speeds |
| Commands | Command settings and restoration after transfers |
| Timing | RTOS tick frequency, delays and timeouts |
| Memory | Static buffers, both thread stacks and DMA access where applicable |
| Diagnostics | Board layer connections, VIO and STDIO settings |

If the DUT project is available, check the settings that both devices must share.
Record the build context, pack versions, build result, output paths and remaining limitations.
Deliver the Server project and its supporting files after a successful build.
The DUT saves the validation report in its semihosting file.

#### Pending hardware tests

Record these checks for a separate hardware run.

- Server startup, idle levels and the `DV2 GET INFO` response
- Transfers in both directions at each selected speed
- Role changes, repeated START and synchronization
- Restoration of Slave mode and command settings after transfers
- Recovery after timeouts, aborts and bus clear
- Any pending checks from steps 1 to 5

For communication tests, start the Server before the DUT.
A successful build alone cannot show that the Server runs or communicates with the DUT.
Keep these checks open until you verify them on the hardware.

#### Troubleshooting during hardware tests

| Symptom | Action |
| --- | --- |
| The Server does not reply to `DV2 GET INFO`. | Check the Server address, idle levels and GPIO directions. |
| The first DUT Slave transfer fails. | Check the DUT address and buffer setup before `DUT_READY` goes high. |
| SDA stays low after bus clear. | Check the hold timeout and restoration of the I2C pins. |

### 7. Write the Server documentation

Use `Tools/I2C_Server/STM32F429I-DISC1/README.md` from the pack as the reference.
Create or update the Server `README.md` for `<board_given_by_user>`.
Use the Server configuration from steps 1 to 6.

Update the following information to match the project.

- Board and wiring
- Command mode and supported features
- Diagnostics
- Build instructions

Keep the wiring, command settings and limitations consistent with the DUT documentation.
Keep the section headings, order and structure of the reference document.
Do not add sections or information beyond the required updates.
