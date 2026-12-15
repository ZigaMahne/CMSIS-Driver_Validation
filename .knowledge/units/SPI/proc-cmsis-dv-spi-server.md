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
The Server provides the physical test environment for the device under test (DUT).
It supplies the signals and data for extensive communication tests.
A separate DUT project runs the CMSIS-Driver SPI validation tests and produces the report.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.
Keep all Server changes in the Server project.
Do not change unrelated DUT files, the shared board layer or installed pack files.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Tools/SPI_Server/Template` | Portable structure for the Server project |
| `Tools/SPI_Server/STM32F429I-DISC1` | Example of Server configuration and connections |
| `Examples/SPI` | Examples of DUT configuration and connections |

Use the available documentation and project settings to identify the Server project and its folder.
Identify the board model, revision, microcontroller (MCU) and processor core.

- If essential information is missing, ask the user for it.
- If you cannot determine a configuration detail, ask the user about it.
- If several choices meet the requirements, ask the user to select one.

## Procedure

### 1. Identify the Server and plan the wiring

Find the board manual and schematic.
Find the MCU datasheet, reference manual and errata.
Check the board model, revision, MCU and core against these documents.

1. Identify the available SPI peripherals.
2. Trace each possible route from the MCU pins to the connector pins.
3. Identify the jumpers and solder bridges on each route.
4. Check for conflicts with the debug probe's Virtual COM Port, diagnostics and other board functions.
5. If several routes remain valid, ask the user to select one.

#### Locate the SPI DUT project

If the workspace does not contain the DUT project, ask the user for its path.
If the user does not supply a path, follow these steps.

1. Use the pack documentation to determine the required signals and voltage levels.
2. Mark the DUT connector mapping and compatibility checks as pending.

#### Plan the connections

During command exchange, the DUT acts as master and the Server acts as slave.
Use these signal directions for commands.

| Signal | DUT pin | Server pin |
| --- | --- | --- |
| Serial clock | SCK output | SCK input |
| Master output, slave input | MOSI output | MOSI input |
| Master input, slave output | MISO input | MISO output |
| Slave select | SS output | SS input |
| Common ground | GND | GND |

For tests that reverse the roles, check the direction of each signal.
Check which device drives SS in each role.
Do not let both devices drive the same line at the same time.

Check the documented I/O voltage levels for compatibility.
Determine whether the connections require voltage level translation.
Consider the board layout and any existing pull-ups.

Plan an external pull-up resistor from SS to a compatible I/O supply.
The reference circuit uses approximately 10 kΩ at 3.3 V.

Resolve conflicts between pin assignments and between output drivers before you record the connections.
Identify any wiring changes that additional test modes require.

Record the Server pin assignments and planned connections in a wiring table.
Match the connections to the DUT wiring table.
Cite the documents and sections that describe the connections.
Record any missing DUT pin assignments and pending hardware checks.

#### Before hardware tests

Before the SPI validation tests, ask the user to check all four conditions.

- The wires are short.
- The ground connection is reliable.
- Where practical, the SCK wire forms a pair with a GND wire.
- The other signal wires remain separate.

### 2. Select the CMSIS-Packs and board support

Select compatible releases of these packs.

- Device Family Pack (DFP)
- Board Support Pack (BSP)
- `CMSIS-Driver_Validation`

Prefer the latest releases that meet the existing constraints.
Check that the packs support the board model, revision, MCU and core.
Check compatibility with the validation release and command protocol that the DUT uses.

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

#### Driver and peripheral

Resolve the dependencies on CMSIS, CMSIS-RTX and CMSIS-Compiler.
Select the SPI driver implementation.
Check that `Driver_SPI<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.
The Server and DUT use independent driver instance numbers.

Identify the SPI clock source and the bus speeds that the Server can support in each role.
Check the driver and hardware documentation for these capabilities.

- Master and slave operation
- SS modes
- Clock and frame formats
- Data widths and bit orders
- Callbacks, transfers, transfer counts, aborts and events

For commands, the Server must operate as a slave with hardware that monitors SS.
The Server must also support each role that the enabled tests require.

Compare the Server capabilities with the planned DUT tests and wiring.
Record the supported features and wiring requirements.
If DUT details are missing, record the compatibility checks for later.

### 3. Create or adapt the Server project

Use the SPI Server template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Keep only the SPI context and the selected board layer. Keep the filenames `SPI_Server.csolution.yml` and `SPI_Server.cproject.yml`. |
| Existing | Use the template to add the missing Server components. |

Do not replace the original `app_main` entry point.
Do not add a second copy of `app_main`.
Check that the project includes the selected SPI driver and the required device support.
Check that the project includes CMSIS RTOS2 RTX5 and CMSIS OS Tick SysTick.

#### Project files

Keep the following files and board folder in the Server project.

| Purpose | Paths |
| --- | --- |
| Application | `app_main.c`, `app_main.h` |
| Configuration | `Config/SPI_Server_Config.h` |
| Header | `Include/SPI_Server.h` |
| Server | `Source/SPI_Server.c` |
| RTOS | `RTE/CMSIS/RTX_Config.h`, `RTE/CMSIS/RTX_Config.c` |
| Board | `Board/<board_given_by_user>` |
| Documentation | `README.md` |

#### Timing and peripherals

Keep the RTOS tick frequency at 1 kHz to preserve the reference timing.
The RTOS uses ticks for delays and for timeouts when a thread waits for flags.
If the project requires a different tick frequency, recalculate each delay and timeout in ticks.
Keep the resulting times consistent with the timing that the DUT expects.

Configure the pins, clocks, interrupts and any required direct memory access (DMA) channels.
Use interrupt priorities that the RTOS supports.
For DMA transfers, check that the DMA controller can access the buffers.
Configure cache handling for these transfers.

Check that the driver can switch the DMA and peripheral widths between 8-bit commands and the enabled transfer widths.
Check the channel state before you change the configuration.
Preserve active transfers.
Record the checks that still require a hardware test.

#### Buffers and memory

Determine how much memory the Server buffers need.
Check that the startup code, linker settings and heap provide enough memory.

- The two 4096-byte reference buffers require two allocations of 4100 bytes each.
- Size the C runtime heap for both buffers, alignment and other allocations.
- Reserve memory for the RTOS objects.
- Provide enough stack space for the application thread and the Server thread.
  Include the 512-byte stack allocation for the reference Server thread.

Review the startup code for the receive (RX) buffer and the transmit (TX) buffer.

- The code must check each allocation result before it uses the buffer.
- The code must initialize both buffers.

Mark both allocations as unverified until you check them on the hardware.

Check that the resolved CMSIS memory map matches the board and linker layout.
Explicitly declare any external flash or RAM that the packs omit.
Check that the programming algorithm matches each flash region that you program.

#### Startup and diagnostics

Configure the existing `app_main` sequence to call `SPI_Server_Start()` once from an RTOS thread after board initialization.
Resolve any remaining dependencies for the SPI Server context.

Keep the diagnostic method from the template or example.
Use the VIO and STDIO initialization and retargeting that the board supports.
Keep diagnostics separate from the SPI test link.
Account for the effect of diagnostics on timing.

### 4. Configure the SPI Server

Update `Config/SPI_Server_Config.h` to match the hardware, required test coverage and timing capabilities.

| Setting | Required value |
| --- | --- |
| `SPI_SERVER_DRV_NUM` | Server driver instance number from step 2 |
| `SPI_SERVER_BUF_SIZE` | `4096` |
| `SPI_SERVER_CMD_TIMEOUT` | `100` |

#### Command exchange

Check the fixed command settings in `Source/SPI_Server.c`.
The Server driver must support these settings.

| Parameter | DUT | Server |
| --- | --- | --- |
| Role | Master | Slave |
| Slave select (SS) | Software or hardware controls the output | Hardware monitors the input |
| Clock polarity (`CPOL`) | 0 | 0 |
| Clock phase (`CPHA`) | 0 | 0 |
| Data bits | 8 | 8 |
| Bit order | Most significant bit (MSB) first | MSB first |

The DUT generates SCK at `SPI_CFG_SRV_BUS_SPEED`.
Check that the Server in slave mode and the wiring support this speed.
Use 1 MHz as a starting point only if the setup supports it.

#### Command protocol

Keep the wire protocol unchanged.
Each command must contain 32 bytes.
Pad shorter commands with zeros to a length of 32 bytes.

| Command | Required behavior |
| --- | --- |
| `GET VER` | The Server returns a 16-byte reply. |
| `GET CNT` | The Server returns a 16-byte reply. |
| `GET CAP` | The Server returns a 32-byte reply. |
| `SET BUF` and `GET BUF` | Keep the existing buffer operations. Both commands specify lengths in bytes. |
| `SET COM` | The command selects the settings for the transfer. |
| `XFER` | The count specifies data items. The Server applies the transfer settings temporarily. It must restore the fixed slave settings after the transfer. |

Check the `GET CAP` reply against the actual driver and hardware capabilities.
A successful `Control` call does not establish that transfers work reliably over the board wiring.

#### Compare the Server and DUT settings

When the DUT configuration is available, compare these settings with the Server requirements.

- `SPI_CFG_TEST_MODE = 1` and the DUT setting for `SPI_CFG_SRV_SS_MODE`
- Defaults for data exchange
- Minimum and maximum bus speeds
- Enabled data widths and item counts
- Command and transfer timeouts

Compare `SPI_CFG_SRV_CMD_TOUT` and `SPI_CFG_XFER_TIMEOUT` with the actual Server timing.
Check the meaning of each SS mode in the DUT settings, Server source code and command parameters.
Do not assume that the same number has the same meaning in all three places.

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

1. Check that `GET CAP` probes use supported clock settings, roles and SS modes.
2. Check recovery after the driver rejects a `Control` call.
3. Check that the Server restores the fixed command settings.
4. Check that the Server outputs do not conflict with the DUT outputs after a capability probe.

Check how the Server propagates errors in configuration, transfers and SS control.
Review how the Server handles completion flags, error flags and partial commands.
Check recovery after timeouts and aborts.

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

Include the time for bus transfers, RTOS scheduling and diagnostics in the timing budget.
Keep the reference timing unless you establish that a change is necessary.
A longer Server timeout does not extend the DUT deadline.
If timing changes are necessary, agree on the changes for both devices.

After any portability or timing correction, check the paired configuration again.
List the checks that still require hardware.

### 6. Build and check the Server project

1. Select the Server solution and the SPI build context.
2. Build the project with CMSIS Developer Assistant.
3. Resolve any build errors.
4. Explain any relevant warnings.

Check the following items in the project settings.

- Resolved target, Server driver instance and fixed command settings
- RTOS integration and memory requirements
- Board layer connections and diagnostic settings

If the DUT project is available, check the DUT test mode and the settings that must match.
Record the build context, build result, output paths and remaining limitations.
Deliver the Server project and its supporting files after a successful build.
The DUT saves the validation report in its semihosting file.

#### Pending hardware tests

Record these checks for a separate run with both boards.

- Server startup and both buffer allocations
- `GET VER`, `GET CAP` and `GET CNT` replies
- Transfers with the Server as master and as slave
- Maximum buffer sizes and item counts
- SS behavior and restoration of command settings
- Recovery after timeouts and aborts

A successful build alone cannot show that the Server runs or communicates with the DUT.
Do not report these checks as complete without a hardware run.

#### Troubleshooting during hardware tests

| Symptom | Action |
| --- | --- |
| The Server does not respond. | Check Server startup, driver mapping and wiring. Then consider a Server reset and a lower command speed. |
| `Server Start failed!` | Check both heap allocations and the memory for RTOS threads. Check support for slave mode with hardware monitoring of SS. |
| The data do not match. | Check the SS pull-up and the signal states when the interface is inactive. Check the wiring and signal quality. Consider a lower bus speed. |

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
