---
id: proc-cmsis-dv-spi-server
type: procedure
title: "Create or update an SPI Server project for CMSIS-Driver validation"
summary: "Build an SPI Server with command timing, slave select and transfer settings that match the DUT."
status: draft
domain: project
license: Apache-2.0
triggers:
  - "Create an SPI Server project for CMSIS-Driver validation"
  - "Configure the SPI Server in SPI_Server_Config.h"
  - "Check SPI Server role changes and XFER timing"
  - "Check SPI Server buffer sizes and command timeouts"
references:
  - proc-cmsis-dv-spi-dut
---

# Create or update the Server project for CMSIS-Driver SPI validation

Use `<board_given_by_user>` as the SPI Server.
The Server supplies the signals and data for the communication tests.
The device under test (DUT) runs the CMSIS-Driver SPI validation tests and produces the report.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.
Keep changes in the Server project.
Do not change shared board layers or installed pack files.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Tools/SPI_Server/Template` | Portable structure for the Server project |
| `Tools/SPI_Server/STM32F429I-DISC1` | Example of Server configuration and connections |
| `Examples/SPI` | Example of DUT configuration and connections |

Use the documentation and project settings to identify the Server project and its folder.
Identify the board model, revision, microcontroller (MCU) and processor core.

- Ask the user for essential information that the project and documentation do not provide.
- If several choices meet the requirements, ask the user to select one.

## Procedure

### 1. Identify the Server and plan the wiring

Find the board manual and schematic.
Find the MCU datasheet, reference manual and errata.
Check the board model, revision, MCU and core against these documents.

1. Identify the available SPI peripherals.
2. Trace each route from the MCU pins to the connector pins.
3. Identify the jumpers and solder bridges on each route.
4. Check for conflicts with the debug probe's Virtual COM Port, diagnostics and other board functions.
5. If several routes remain valid, ask the user to select one.

#### Locate the DUT project

If the workspace does not contain the DUT project, ask the user for its path.
If the path is unavailable, use the pack documentation to identify the signals and voltage levels.
Record the DUT pin assignments and compatibility checks that remain open.

#### Plan the connections

For command exchange, the DUT operates as master and the Server operates as slave.

| Signal | DUT pin | Server pin |
| --- | --- | --- |
| Serial clock | SCK output | SCK input |
| Master output, slave input | MOSI output | MOSI input |
| Master input, slave output | MISO input | MISO output |
| Slave select | SS output | SS input |
| Common ground | GND | GND |

Check the documented I/O voltage levels for compatibility.
Determine whether the connections require voltage level translation.

For tests that reverse the roles, check the direction of each signal.
Check which device drives SS in each role.
Check the board layout and any existing pull-ups.
Plan an external pull-up resistor from SS to a compatible I/O supply.
The reference circuit uses approximately 10 kΩ at 3.3 V.

Do not let both devices drive the same line at the same time.
Identify the wiring changes that each additional test mode requires.

Resolve pin conflicts before you record the connections.
Record the Server pin assignments and planned connections in a wiring table.
Check the connections against the DUT wiring table when it is available.
Cite the documents and sections that describe the connections.
Record any missing pin assignments and pending hardware checks.

#### Before hardware tests

Ask the user to check the wiring before the hardware tests.

- Use short wires and a reliable ground connection.
- Where practical, pair the SCK wire with a GND wire.
- Keep the other signal wires separate.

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

Select the SPI driver implementation.
Check that `Driver_SPI<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.
The DUT and Server use independent driver instance numbers.

Identify the SPI clock source and the bus speeds that the Server can support in each role.

Check the driver and hardware documentation for these capabilities.

- Master and slave operation
- SS modes
- Clock and frame formats
- Data widths and bit orders
- Callbacks, transfers, transfer counts, aborts and events

For commands, the Server must operate as a slave with hardware that monitors SS.
Both devices must support the roles that the selected tests require.

Compare the documented capabilities with the planned tests and wiring.
Record the supported features, wiring requirements and limitations.
If DUT details are missing, record the compatibility checks for later.

### 3. Create or adapt the Server project

Use the SPI Server template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Select the target and board layer for the SPI Server. Keep the filenames `SPI_Server.csolution.yml` and `SPI_Server.cproject.yml`. |
| Existing | Use the template to add the missing Server components. |

Keep one copy of the original `app_main` entry point.

Use the component identifiers from the selected packs.
Check that the project includes the selected SPI driver and the required device support.
Check that the project includes these components.

- CMSIS RTOS2 RTX5
- CMSIS OS Tick SysTick

#### Project files

Keep these files and the board folder in the Server project.

| Purpose | Paths |
| --- | --- |
| Application | `app_main.c`, `app_main.h` |
| Configuration | `Config/SPI_Server_Config.h` |
| Headers | `Include/SPI_Server.h` |
| Server | `Source/SPI_Server.c` |
| RTOS | `RTE/CMSIS/RTX_Config.h`, `RTE/CMSIS/RTX_Config.c` |
| Board | `Board/<board_given_by_user>` |
| Documentation | `README.md` |

#### Timing and peripherals

Use a 1 kHz RTOS tick to preserve the reference timing.
If the project requires a different tick frequency, recalculate each delay and timeout in ticks.
Keep the resulting times consistent with the timing that the DUT expects.

Configure the pins, clocks, interrupts and any required direct memory access (DMA) channels.
Use interrupt priorities that the RTOS supports.
For DMA transfers, check that the DMA controller can access the buffers.
Check buffer alignment and cache handling.

Check that the driver can switch DMA and peripheral widths between 8-bit commands and the selected data widths.
Check the channel state before you change the configuration.
Preserve active transfers.
Record the DMA checks that still require a hardware test.

#### Buffers and memory

Determine how much memory the Server buffers need.
Check that the startup code, linker settings and heap provide enough memory.

- The template allocates 4100 bytes for each 4096-byte buffer.
- Size the C runtime heap for both buffers, alignment and other allocations.
- Reserve memory for the RTOS objects.
- Provide enough stack space for the application thread and the Server thread.
- Allow 512 bytes for the Server thread stack in the template.

Review the startup code for the receive (RX) buffer and the transmit (TX) buffer.

- The code must check each allocation result before it uses the buffer.
- The code must initialize both buffers.

Mark both allocations as unverified until you check them on the hardware.

Check that the resolved CMSIS memory map matches the board and linker layout.
Explicitly declare any external flash or RAM that the packs omit.
Check that the programming algorithm matches each flash region that you program.

#### Startup and diagnostics

Keep the existing `app_main` sequence.
Call `SPI_Server_Start()` once from an RTOS thread after board initialization.
Resolve any remaining dependencies for the SPI Server context.

Keep the diagnostic method from the template or example.
Use the VIO and STDIO initialization and retargeting that the board supports.
Keep diagnostics separate from the SPI test link.
Account for the effect of diagnostics on timing.

### 4. Configure the SPI Server

Update `Config/SPI_Server_Config.h` in the Server project.
Match the settings to the Server hardware, driver capabilities and planned tests.

| Setting | Required value |
| --- | --- |
| `SPI_SERVER_DRV_NUM` | Driver instance number from step 2 |
| `SPI_SERVER_BUF_SIZE` | `4096` bytes |
| `SPI_SERVER_CMD_TIMEOUT` | `100` ticks (100 ms at 1 kHz) |

Enable only features that both the selected SPI peripheral and the board support.

#### Command exchange

Check the command settings in `Source/SPI_Server.c`.
Both drivers must support these settings.

| Parameter | DUT | Server |
| --- | --- | --- |
| Role | Master | Slave |
| Slave select (SS) | Software or hardware controls the output | Hardware monitors the input |
| Clock polarity (`CPOL`) | 0 | 0 |
| Clock phase (`CPHA`) | 0 | 0 |
| Data bits | 8 | 8 |
| Bit order | Most significant bit (MSB) first | MSB first |

The DUT generates SCK at `SPI_CFG_SRV_BUS_SPEED`.
Check that the DUT, the Server in slave mode and the wiring support this speed.
Use 1 MHz as a starting point only if the setup supports it.

#### Command protocol

Keep the wire protocol unchanged.
Each command must contain 32 bytes.
Pad shorter commands with zeros to a length of 32 bytes.

| Command | Required behavior |
| --- | --- |
| `GET VER` | Return the version in a 16-byte reply. |
| `GET CAP` | Return the capabilities in a 32-byte reply. |
| `SET BUF` and `GET BUF` | Set or read buffer data. Specify the length in bytes. |
| `SET COM` | Select the settings for the next transfer. |
| `XFER` | Transfer the specified number of data items. Restore the command settings after the transfer. |
| `GET CNT` | Return the transfer count in a 16-byte reply. |

Check the `GET CAP` reply against the actual driver and hardware capabilities.
A successful `Control` call does not prove that transfers work reliably with the board wiring.

#### Compare the Server and DUT settings

If the DUT project is available, check these settings against the Server configuration.

- `SPI_CFG_TEST_MODE = 1`
- DUT control of SS with `SPI_CFG_SRV_SS_MODE`
- Defaults for data exchange
- Minimum and maximum bus speeds
- Enabled data widths and item counts
- Command and transfer timeouts

Compare `SPI_CFG_SRV_CMD_TOUT` and `SPI_CFG_XFER_TIMEOUT` with the actual Server timing.
Check the meaning of each SS mode in the DUT settings, Server source code and command parameters.
Do not assume that the same number has the same meaning in all three places.
Check that both devices and the wiring support each planned test.
Keep applicable tests that check whether the driver rejects unsupported operations.
Record the scope of the hardware tests for the paired DUT and Server.

#### References

- [SPI validation settings](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__spi__config.html)
- [SPI validation and connections](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__dv__spi.html)
- [SPI Server documentation](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__spi__server.html)

### 5. Check Server portability and timing

Review the selected Server source code.
Make only the corrections that this implementation requires.
Keep the corrections in the Server project.
Preserve the wire protocol.
Record each local change.

#### Capabilities and recovery

Check that `GET CAP` probes use supported clock settings, roles and SS modes.
Check for conflicting outputs after each probe.

1. Check recovery after the driver rejects a `Control` call.
2. Check that the Server reports errors in configuration, transfers and SS control.
3. Check that the Server restores the command settings after `GET CAP` and `XFER`.
4. Check how the Server handles completion flags and error flags.
5. Check recovery after incomplete commands, timeouts and aborts.

#### Signal control

Check that the SPI driver releases SS when the interface is inactive.
Check for conflicting outputs on SCK, MOSI, MISO and SS when the devices exchange roles.
Keep the external SS pull-up.
Keep the required delays for SS deactivation and signal settling.

#### Command timing

Check the DUT sequence separately for each command.
For `XFER`, review the following intervals and events.

- The delay before configuration (`delay_c`)
- The delay between configuration and transfer (`delay_t`)
- The transfer window
- SS activation and deactivation
- Restoration of the command settings
- The DUT delay before the next command

Include the time for transfers, RTOS scheduling and diagnostics in the timing budget.
Keep the reference timing unless you establish that a change is necessary.
A longer Server timeout does not extend the DUT deadline.
If timing changes are necessary, agree on the changes for both devices.

After any portability or timing correction, check the paired configuration again.
Record the recovery and timing checks that still require hardware.

### 6. Build and check the Server project

1. Select the SPI Server solution, target and build context.
2. Build the project with CMSIS Developer Assistant.
3. Resolve any build errors.
4. Explain any relevant warnings.

Check these items in the project settings.

| Area | Items to check |
| --- | --- |
| Target and drivers | Resolved target and SPI driver instance |
| Interface | Board connections, SS mode, clock format and bus speed |
| Commands | Command settings and restoration after transfers |
| Timing | RTOS tick frequency, delays and timeouts |
| Memory | Heap, stacks, buffers and DMA access where applicable |
| Diagnostics | Board layer connections, VIO and STDIO settings |

If the DUT project is available, check the settings that both devices must share.
Record the build context, pack versions, build result, output paths and remaining limitations.
Deliver the Server project and its supporting files after a successful build.
The DUT saves the validation report in its semihosting file.

#### Pending hardware tests

Record these checks for a separate hardware run.

- Server startup and both buffer allocations
- `GET VER`, `GET CAP` and `GET CNT` replies
- Replies of maximum length, buffer contents and transfer counts
- Transfers with the Server as master and as slave
- SS behavior, maximum buffer sizes and item counts
- Restoration of command settings after transfers
- Recovery after timeouts and aborts
- Any pending checks from steps 1 to 5

A successful build alone cannot show that the Server runs or communicates with the DUT.
Keep these checks open until you verify them on the hardware.

#### Troubleshooting during hardware tests

| Symptom | Action |
| --- | --- |
| `Server Start failed!` | Check both buffer allocations and the RTOS thread memory. Check hardware monitoring of SS in slave mode. |
| The Server does not respond. | Check Server startup, driver mapping, wiring and command speed. Consider a Server reset and a lower command speed. |
| The data do not match. | Check the SS pull-up, idle signal levels and signal quality. Consider a lower bus speed. |

### 7. Write the Server documentation

Use the [SPI Server example README.md](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Tools/SPI_Server/STM32F429I-DISC1/README.md) from the pack as the reference.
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
