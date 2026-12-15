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
The Server provides the physical test environment for the device under test (DUT).
It supplies the signals and data for extensive communication tests.
A separate DUT project runs the CMSIS-Driver USART validation tests and produces the report.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.
Keep all Server changes in the Server project.
Do not change unrelated DUT files, the shared board layer or installed pack files.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Tools/USART_Server/Template` | Portable structure for the Server project |
| `Tools/USART_Server/STM32F429I-DISC1` | Example of Server configuration and connections |
| `Examples/USART` | Examples of DUT configuration and connections |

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

1. Identify the available USART peripherals.
2. Trace each possible route from the MCU pins to the connector pins.
3. Identify the jumpers and solder bridges on each route.
4. Check for conflicts with the debug probe's Virtual COM Port, diagnostics and other board functions.
5. If several routes remain valid, ask the user to select one.
6. Resolve pin conflicts before you record the connections.

#### Locate the DUT project

If the workspace does not contain the DUT project, ask the user for its path.
If the user does not supply a path, follow these steps.

1. Use the pack documentation to determine the required signals and voltage levels.
2. Mark the DUT connector mapping and the compatibility checks as pending.

#### Plan the connections

Record the Server pin assignments and the planned connections in a wiring table.
Mark any missing DUT pin assignments as pending.

| Connection | DUT | Server |
| --- | --- | --- |
| Data from the DUT | Tx output | Rx input |
| Data from the Server | Rx input | Tx output |
| Common ground | GND | GND |

Check the documented I/O voltage levels for compatibility.
Determine whether the connection requires voltage level translation.

- For synchronous tests, check that one end acts as master and the other as slave.
- Check which clock, modem and flow control signals each mode requires.
- Add the required connections to the wiring table.
- Identify the wiring changes that you must make before you enable each additional test mode.

### 2. Select the CMSIS-Packs and board support

Select compatible releases of these packs.

- Device Family Pack (DFP)
- Board Support Pack (BSP)
- `CMSIS-Driver_Validation`

Prefer the latest releases that meet the existing constraints.
Check that the packs support the board model, revision, MCU and core.
Record the resolved versions of the packs, USART driver and compiler.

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

#### Driver and capabilities

Resolve the dependencies on CMSIS, CMSIS-RTX and CMSIS-Compiler.
Select the USART driver implementation.
Check that `Driver_USART<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.

Determine the actual USART clock source, clock frequency and oversampling settings.
Use these values to determine which baud rates the Server can support.

Use the documentation to check driver and hardware support for these features.

- Communication modes and data formats
- Callbacks
- Transfers, transfer counts and aborts
- Break signals and modem operations

Compare the documented capabilities with the planned DUT tests and wiring.
Record the supported functions, wiring requirements, limitations and unknowns.
If DUT details are missing, record the compatibility checks for later.

### 3. Create or adapt the Server project

Use the Server template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Keep only the USART context and the selected board layer. Keep the filenames `USART_Server.csolution.yml` and `USART_Server.cproject.yml`. |
| Existing | Use the template to add the missing Server components. |

Do not replace the original `app_main` entry point.
Do not add a second copy of `app_main`.
Check that the project includes USART peripheral support, CMSIS RTOS2 RTX5 and CMSIS OS Tick SysTick.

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

Keep the RTOS tick frequency at 1 kHz to preserve the reference timing.
The RTOS uses ticks for delays and for timeouts when a thread waits for flags.
If the project requires a different tick frequency, recalculate each delay and timeout in ticks.

Configure the pins, clocks, interrupts and any required direct memory access (DMA) channels.
Use interrupt priorities that the RTOS supports.
For DMA transfers, check that the DMA controller can access the buffers.
Configure the cache for these transfers as necessary.

If you plan to use 9-bit DMA transfers, follow these steps.

1. Check that the driver can switch DMA widths between 8-bit commands and 9-bit data items.
2. Check the channel state before you change its configuration.
3. Preserve active transfers.
4. Record the DMA checks that still require a hardware test.

#### Buffers and memory

Determine how much memory the Server buffers need.
Check that the startup code, linker settings and heap provide enough memory.

- The two 4096-byte reference buffers require two allocations of 4100 bytes each.
- Size the C runtime heap for both buffers, alignment and other allocations.
- Reserve memory for the RTOS objects.
- Provide enough stack space for the application thread and the Server thread.

Review the startup code for both the receive (RX) buffer and the transmit (TX) buffer.

- The code must check each allocation result before it uses the buffer.
- The code must initialize both buffers.

Mark both allocations as unverified until you check them on the hardware.

Check that the resolved CMSIS memory map matches the board and linker layout.
Explicitly declare any external flash or RAM that the packs omit.
Check that each flash region you program uses the correct programming algorithm.

#### Startup and diagnostics

Configure the existing `app_main` sequence to call `USART_Server_Start()` once from an RTOS thread after board initialization.

Keep the diagnostic method from the template or example.
Use the VIO and STDIO initialization and retargeting that the board supports.
Keep diagnostics separate from the USART test link.
Account for the effect of diagnostics on timing.

Resolve any remaining dependencies for the USART Server context.

### 4. Configure the USART Server

Use the [USART Server documentation](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__usart__server.html) as a reference.
Update `Config/USART_Server_Config.h` to match the Server hardware, required test coverage and timing capabilities.

| Setting | Required value |
| --- | --- |
| `USART_SERVER_DRV_NUM` | Driver instance number from step 2 |
| `USART_SERVER_MODE` | `1` (asynchronous) |
| `USART_SERVER_BUF_SIZE` | `4096` |
| `USART_SERVER_CMD_TIMEOUT` | `100` |

Enable only features that both the selected USART peripheral and the board support.

#### Modem signals

Implement the hardware functions in `Config/USART_Server_HW.c`.
Check how the Server uses the data carrier detect (DCD) and ring indicator (RI) signals.

| Signal use | Action |
| --- | --- |
| In use | Implement the hook. Enable the required GPIO clock. Set the signal to its inactive level at startup. Use active-low signaling. |
| Not in use | Keep the weak fallback or use an equivalent method that reports the capability accurately. |

An empty template override can make the Server report support for a signal it cannot control.

#### Command settings and protocol

Keep these command defaults in `Source/USART_Server.c`.

| Parameter | Server commands |
| --- | --- |
| Mode | Asynchronous |
| Baud rate | 115200 baud |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Flow control | None |

Keep the wire protocol unchanged.
Each command must contain 32 bytes.
Pad shorter commands with zeros to a length of 32 bytes.

| Command | Required behavior |
| --- | --- |
| `GET VER` | The Server returns a 16-byte reply. |
| `GET CAP` | The Server returns a 32-byte reply. |
| `SET COM` | `SET COM` selects the settings for the transfer. |
| `XFER` | The Server must restore the command settings after the transfer. |

#### Capabilities and DUT requirements

Check the `GET CAP` reply against the actual driver and hardware capabilities.
A successful `Control` call does not prove that a format or baud rate works reliably with the board wiring.
Check the agreed baud limits and data formats.
Allow two bytes for each 9-bit item.

Check how the driver and hardware abstraction layer (HAL) respond when the driver rejects a `Control` call.
An unsupported setting must not prevent a subsequent valid configuration or communication.

Check these requirements against the DUT project when it is available.

- The DUT uses `USART_CFG_TEST_MODE = 1`.
- `USART_CFG_SRV_MODE` on the DUT matches `USART_SERVER_MODE` on the Server.
- The DUT and Server use compatible command timing.
- The DUT, Server and wiring support each planned test.

Record the scope of the remaining hardware tests.

### 5. Check Server portability and timing

Review the selected Server source code.
Make only the corrections that this implementation requires.
Keep the corrections in the Server project.
Preserve the wire protocol.
Record each local change.

#### Baud rate probes and recovery

Limit `GET CAP` probes to the range that the hardware and driver support.
Include the agreed baud rates in that range.
Do not probe extreme rates without evidence of support.
A rejected setting can leave some HALs busy or disabled.

1. Check how the Server recovers after a rejected setting.
2. Propagate any error that occurs when the Server configures the USART or enables RX or TX.
3. Check that the Server restores the command settings after both `GET CAP` and `XFER`.
4. Check recovery after incomplete commands, timeouts and aborts.

Record the recovery checks for the hardware tests.
Mark recovery at run time as unverified until you test it on the hardware.

#### Reply timing for each command

Check the DUT receive sequence separately for each command.
Distinguish any delay before the DUT enables reception from the receive timeout.

- The Server must start its reply after the DUT receiver is ready.
- The Server must finish its reply before the deadline for that command.
- Do not use the same shortened delay for all commands.

A longer Server timeout does not extend the DUT deadline.
If timing changes are necessary, agree on the changes for both the DUT and the Server.
Otherwise, record the timing requirements.
During later hardware tests, check that each reply meets its timing requirements.

### 6. Build and check the Server project

1. Select the Server solution and the USART build context.
2. Build the project with CMSIS Developer Assistant.
3. Resolve any build errors.
4. Explain any relevant warnings.

Check these items in the project settings.

- The resolved target and the Server driver instance
- The command mode
- The RTOS integration
- The board layer connections
- The diagnostic settings

Check the DUT test mode and matching settings only if the DUT project is available.
Record the build context, build result, output paths and remaining limitations.
Deliver the Server project and its supporting files after a successful build.

#### Pending hardware tests

Record these checks for a separate run with the Server and DUT hardware.

- Server startup and both buffer allocations
- `GET VER` and `GET CAP` replies
- Transfers in both directions
- Replies of maximum length
- Buffer contents and transfer counts
- Restoration of command settings
- Recovery after timeouts and aborts
- Any pending checks from steps 1 to 5

**Hardware tests remain pending.** A successful build does not show that the Server runs or communicates with the DUT.
Do not report these checks as complete without a separate hardware run.

### 7. Write the Server documentation

Use the [USART Server example README.md](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Tools/USART_Server/STM32F429I-DISC1/README.md) from the pack as the reference.
Create or update the Server `README.md` for `<board_given_by_user>`.
Use the Server configuration from steps 1 to 6.

Update the following information to match the project.

- Board and wiring
- Command mode and supported features
- Diagnostics
- Build instructions

Keep the section headings, order and structure of the reference document.
Do not add sections or information beyond the required updates.
