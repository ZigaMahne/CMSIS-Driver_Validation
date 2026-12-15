---
id: proc-cmsis-dv-usart-server
type: procedure
title: "Create or update a USART Server project for CMSIS-Driver validation"
summary: "Build a USART Server with command settings, reply timing and buffers that support the planned DUT tests."
status: draft
domain: project
license: Apache-2.0
triggers:
  - "Create a USART Server project for CMSIS-Driver validation"
  - "Configure the USART Server in USART_Server_Config.h"
  - "Check USART Server reply timing and timeout recovery"
  - "Configure DCD and RI signals on the USART Server"
references:
  - proc-cmsis-dv-usart-dut
---

# Create or update the Server project for CMSIS-Driver USART validation

Use `<board_given_by_user>` as the USART Server.
The Server supplies the signals and data for the communication tests.
The device under test (DUT) runs the CMSIS-Driver USART validation tests and produces the report.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.
Keep changes in the Server project.
Do not change shared board layers or installed pack files.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Tools/USART_Server/Template` | Portable structure for the Server project |
| `Tools/USART_Server/STM32F429I-DISC1` | Example of Server configuration and connections |
| `Examples/USART` | Example of DUT configuration and connections |

Use the documentation and project settings to identify the Server project and its folder.
Identify the board model, revision, microcontroller (MCU) and processor core.

- Ask the user for essential information that the project and documentation do not provide.
- If several choices meet the requirements, ask the user to select one.

## Procedure

### 1. Identify the Server and plan the wiring

Find the board manual and schematic.
Find the MCU datasheet, reference manual and errata.
Check the board model, revision, MCU and core against these documents.

1. Identify the available USART peripherals.
2. Trace each route from the MCU pins to the connector pins.
3. Identify the jumpers and solder bridges on each route.
4. Check for conflicts with the debug probe's Virtual COM Port, diagnostics and other board functions.
5. If several routes remain valid, ask the user to select one.

#### Locate the DUT project

If the workspace does not contain the DUT project, ask the user for its path.
If the path is unavailable, use the pack documentation to identify the signals and voltage levels.
Record the DUT pin assignments and compatibility checks that remain open.

#### Plan the connections

For asynchronous command exchange, connect each transmit output to the other device's receive input.

| Signal | DUT pin | Server pin |
| --- | --- | --- |
| Data from the DUT | Tx output | Rx input |
| Data from the Server | Rx input | Tx output |
| Common ground | GND | GND |

Check the documented I/O voltage levels for compatibility.
Determine whether the connections require voltage level translation.

For synchronous tests, check that one device operates as master and the other as slave.
Add the clock, modem and flow control connections that each test mode requires.

Do not let both devices drive the same line at the same time.
Identify the wiring changes that each additional test mode requires.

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

Select the USART driver implementation.
Check that `Driver_USART<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.
The DUT and Server use independent driver instance numbers.

Identify the USART clock source, frequency and oversampling settings.
Use these values to determine which baud rates the Server can support.

Check the driver and hardware documentation for these capabilities.

- Communication modes and data formats
- Clock and flow control signals
- Break signals and modem operations
- Callbacks, transfers, transfer counts, aborts and events

Compare the documented capabilities with the planned tests and wiring.
Record the supported features, wiring requirements and limitations.
If DUT details are missing, record the compatibility checks for later.

### 3. Create or adapt the Server project

Use the USART Server template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Select the target and board layer for the USART Server. Keep the filenames `USART_Server.csolution.yml` and `USART_Server.cproject.yml`. |
| Existing | Use the template to add the missing Server components. |

Keep one copy of the original `app_main` entry point.

Use the component identifiers from the selected packs.
Check that the project includes the selected USART driver and the required device support.
Check that the project includes these components.

- CMSIS RTOS2 RTX5
- CMSIS OS Tick SysTick

#### Project files

Keep these files and the board folder in the Server project.

| Purpose | Paths |
| --- | --- |
| Application | `app_main.c`, `app_main.h` |
| Configuration | `Config/USART_Server_Config.h`, `Config/USART_Server_HW.c` |
| Headers | `Include/USART_Server.h`, `Include/USART_Server_HW.h` |
| Server | `Source/USART_Server.c` |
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

For 9-bit transfers, check that the driver can switch DMA widths between 8-bit commands and 9-bit data items.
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
Call `USART_Server_Start()` once from an RTOS thread after board initialization.
Resolve any remaining dependencies for the USART Server context.

Keep the diagnostic method from the template or example.
Use the VIO and STDIO initialization and retargeting that the board supports.
Keep diagnostics separate from the USART test link.
Account for the effect of diagnostics on timing.

### 4. Configure the USART Server

Update `Config/USART_Server_Config.h` in the Server project.
Match the settings to the Server hardware, driver capabilities and planned tests.

| Setting | Required value |
| --- | --- |
| `USART_SERVER_DRV_NUM` | Driver instance number from step 2 |
| `USART_SERVER_MODE` | `1` for asynchronous commands |
| `USART_SERVER_BUF_SIZE` | `4096` bytes |
| `USART_SERVER_CMD_TIMEOUT` | `100` ticks (100 ms at 1 kHz) |

Enable only features that both the selected USART peripheral and the board support.

#### Command exchange

Check the command settings in `Source/USART_Server.c`.
Both drivers must support these settings.

| Parameter | DUT | Server |
| --- | --- | --- |
| Mode | Asynchronous | Asynchronous |
| Baud rate | 115200 baud | 115200 baud |
| Data bits | 8 | 8 |
| Parity | None | None |
| Stop bits | 1 | 1 |
| Flow control | None | None |

For synchronous data transfers, check the clock source, polarity and phase on both devices.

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
| `SET BRK` and `GET BRK` | Generate a break signal or read its status. |
| `SET MDM` and `GET MDM` | Control the modem lines or read their status. |

Check the `GET CAP` reply against the actual driver and hardware capabilities.
A successful `Control` call does not prove that transfers work reliably with the board wiring.

#### Compare the Server and DUT settings

If the DUT project is available, check these settings against the Server configuration.

- `USART_CFG_TEST_MODE = 1`
- Matching values for `USART_CFG_SRV_MODE` and `USART_SERVER_MODE`
- Defaults for data exchange
- Minimum and maximum baud rates
- Enabled data widths and item counts
- Command and transfer timeouts

Compare `USART_CFG_SRV_CMD_TOUT` and `USART_CFG_XFER_TIMEOUT` with the actual Server timing.
Check the agreed baud rates and data formats.
Allow two bytes for each 9-bit item.
Check that both devices and the wiring support each planned test.
Keep applicable tests that check whether the driver rejects unsupported operations.
Record the scope of the hardware tests for the paired DUT and Server.

#### References

- [USART validation settings](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__usart__config.html)
- [USART validation and connections](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__dv__usart.html)
- [USART Server documentation](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__usart__server.html)

### 5. Check Server portability and timing

Review the selected Server source code.
Make only the corrections that this implementation requires.
Keep the corrections in the Server project.
Preserve the wire protocol.
Record each local change.

#### Capabilities and recovery

Limit `GET CAP` probes to the baud rates that the hardware and driver support.
Include the agreed baud rates.
Do not probe extreme rates without evidence of support.
A rejected setting can leave the hardware abstraction layer (HAL) busy or disabled.

1. Check recovery after the driver rejects a `Control` call.
2. Check that the Server reports errors in configuration, transfers and RX or TX activation.
3. Check that the Server restores the command settings after `GET CAP` and `XFER`.
4. Check how the Server handles completion flags and error flags.
5. Check recovery after incomplete commands, timeouts and aborts.

#### Signal control

Implement the hardware functions in `Config/USART_Server_HW.c`.
Check how the Server uses the data carrier detect (DCD) and ring indicator (RI) signals.

| Signal use | Action |
| --- | --- |
| In use | Implement the hook. Enable the required GPIO clock. Set the signal to its inactive level at startup. Use active-low signaling. |
| Not in use | Keep the weak fallback or use an equivalent method that reports the capability accurately. |

An empty template override can make the Server report support for a signal it cannot control.

#### Command timing

Check the DUT sequence separately for each command.
Distinguish the delay before the DUT enables reception from the receive timeout.

- Start the reply after the DUT receiver is ready.
- Finish the reply before the deadline for that command.
- Do not use the same shortened delay for all commands.

Include the time for transfers, RTOS scheduling and diagnostics in the timing budget.
Keep the reference timing unless you establish that a change is necessary.
A longer Server timeout does not extend the DUT deadline.
If timing changes are necessary, agree on the changes for both devices.

After any portability or timing correction, check the paired configuration again.
Record the recovery and timing checks that still require hardware.

### 6. Build and check the Server project

1. Select the USART Server solution, target and build context.
2. Build the project with CMSIS Developer Assistant.
3. Resolve any build errors.
4. Explain any relevant warnings.

Check these items in the project settings.

| Area | Items to check |
| --- | --- |
| Target and drivers | Resolved target and USART driver instance |
| Interface | Board connections, communication mode, data format and baud rate |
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
- Transfers in both directions at the selected baud rates
- Reply timing, flow control, break and modem signals where applicable
- Restoration of command settings after transfers
- Recovery after timeouts and aborts
- Any pending checks from steps 1 to 5

A successful build alone cannot show that the Server runs or communicates with the DUT.
Keep these checks open until you verify them on the hardware.

#### Troubleshooting during hardware tests

| Symptom | Action |
| --- | --- |
| `Server Start failed!` | Check both buffer allocations and the RTOS thread memory. |
| The Server does not respond. | Check Server startup, driver mapping, Tx and Rx connections, command format and baud rate. |
| The data do not match. | Check the data format, flow control and reply timing. Check the item size for 9-bit transfers. |

### 7. Write the Server documentation

Use the [USART Server example README.md](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Tools/USART_Server/STM32F429I-DISC1/README.md) from the pack as the reference.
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
