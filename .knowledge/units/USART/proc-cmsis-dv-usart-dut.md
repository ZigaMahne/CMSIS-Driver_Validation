---
id: proc-cmsis-dv-usart-dut
type: procedure
title: "Create or update a USART DUT project for CMSIS-Driver validation"
summary: "Build a USART DUT project that uses a USART Server for driver tests and semihosting for reports."
status: draft
domain: project
license: Apache-2.0
triggers:
  - "Create a USART DUT project for CMSIS-Driver validation"
  - "Configure USART driver tests in DV_USART_Config.h"
  - "Set command and data exchange defaults for the USART DUT"
  - "Configure semihosting for the USART validation report"
references:
  - proc-cmsis-dv-usart-server
---

# Create or update the DUT project for CMSIS-Driver USART validation

Use `<board_given_by_user>` as the device under test (DUT).
The DUT runs the CMSIS-Driver USART validation tests and produces the report.
A separate project runs the USART Server on a second board.
The DUT and Server exchange commands and data during communication tests.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.
Keep changes in the DUT project.
Do not change shared board layers or installed pack files.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Template` | Portable structure for the DUT project |
| `Examples/USART` | Example of DUT configuration and connections |
| `Tools/USART_Server` | USART Server template and example |

Use the documentation and project settings to identify the DUT project and its folder.
Identify the board model, revision, microcontroller (MCU) and processor core.

- Ask the user for essential information that the project and documentation do not provide.
- If several choices meet the requirements, ask the user to select one.

## Procedure

### 1. Identify the DUT and plan the wiring

Find the board manual and schematic.
Find the MCU datasheet, reference manual and errata.
Check the board model, revision, MCU and core against these documents.

1. Identify the available USART peripherals.
2. Trace each route from the MCU pins to the connector pins.
3. Identify the jumpers and solder bridges on each route.
4. Check for conflicts with the debug probe's Virtual COM Port, diagnostics and other board functions.
5. If several routes remain valid, ask the user to select one.

#### Locate the Server project

If the workspace does not contain the Server project, ask the user for its path.
If the path is unavailable, use the pack documentation to identify the signals and voltage levels.
Mark creation of the Server project as pending if it does not exist.
Record the Server pin assignments and compatibility checks that remain open.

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
Record the DUT pin assignments and planned connections in a wiring table.
Check the connections against the Server wiring table when it is available.
Cite the documents and sections that describe the connections.
Record any missing pin assignments and pending hardware checks.

### 2. Select the CMSIS-Packs and board support

Select compatible releases of these packs.

- Device Family Pack (DFP)
- Board Support Pack (BSP)
- `CMSIS-Driver_Validation`

Prefer the latest releases that meet the existing constraints.
Check that the packs support the board model, revision, MCU and core.
Check compatibility with the validation release and command protocol that the Server uses.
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
If the layer needs changes, copy it into the DUT project first.
Keep board-specific changes and workarounds in the DUT project.

#### Drivers and peripherals

Select the USART driver implementation.
Check that `Driver_USART<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.
The DUT and Server use independent driver instance numbers.

Identify the USART clock source, frequency and oversampling settings.
Use these values to determine which baud rates the DUT can support.

Check the driver and hardware documentation for these capabilities.

- Communication modes and data formats
- Clock and flow control signals
- Break signals and modem operations
- Callbacks, transfers, transfer counts, aborts and events

Compare the documented capabilities with the planned tests and wiring.
Record the supported features, wiring requirements and limitations.
If Server details are missing, record the compatibility checks for later.

### 3. Create or adapt the DUT project

Use the Driver Validation template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Keep only the USART context and the selected board layer. Keep the filenames `CMSIS_DV.csolution.yml` and `CMSIS_DV.cproject.yml`. |
| Existing | Use the template to add the missing validation components. |

Keep one copy of the original `app_main` entry point.

Use the component identifiers from the selected packs.
Check that the project includes the selected USART driver and the required device support.
Check that the project includes these components.

- CMSIS Driver Validation Framework
- CMSIS Driver Validation USART
- CMSIS RTOS2 RTX5
- CMSIS OS Tick SysTick

#### Hardware and memory

Configure the pins, clocks, interrupts and any required direct memory access (DMA) channels.
Use interrupt priorities that the RTOS supports.
For DMA transfers, check that the DMA controller can access the buffers.
Check buffer alignment and cache handling.

Check the buffer, heap and stack requirements of the selected tests.
Adjust the startup and linker settings in the board layer if necessary.
If the Server configuration is available, check that its buffers can hold the planned transfers.

#### Timing and startup

Check the RTOS tick frequency against the timing requirements of the selected implementation.
If the project requires a different tick frequency, recalculate each delay and timeout in ticks.
Keep the resulting times consistent with the validation tests.

Keep the existing `app_main` sequence.
Call `cmsis_dv(NULL)` once from an RTOS thread after board initialization.
Resolve any remaining dependencies for the USART validation context.

### 4. Configure semihosting for the DUT

Configure standard input and output (STDIO) to use semihosting with the selected compiler and runtime.
Apply the changes to the local copy of the board layer.

#### Remove UART retargeting

The UART module for STDIO retargeting implements `stdio_init`, `stderr_putchar`, `stdout_putchar` and `stdin_getchar`.

1. Remove the UART retargeting module if the project contains it.
2. Remove calls to `stdio_init()` from the application initialization code.
3. Remove the associated `CMSIS-Compiler:STDOUT`, `CMSIS-Compiler:STDIN` and `CMSIS-Compiler:STDERR` component references.
4. Check that no obsolete UART provider remains for `STDOUT`.

Keep the drivers and pins that the validation tests use.
Do not create a component called `Semihosting`.
Record any validation dependencies that remain unresolved after you remove the UART components.

#### Configure the debug adapter

Configure the debug adapter in the DUT solution file (`CMSIS_DV.csolution.yml`).
For a supported pyOCD debugger, add or update the following settings.
Use the actual adapter name and the intended report path.

```yaml
debugger:
  name: <actual supported adapter>@pyOCD
  protocol: swd
  stdio:
    - mode: file
      file-out: <report-path>
```

Record where the debugger will save the semihosting report during later tests.
See the [pyOCD documentation for STDIO](https://open-cmsis-pack.github.io/cmsis-toolbox/pyOCD-Debugger/#stdio).

### 5. Configure the USART tests

Update [`DV_USART_Config.h`](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Config/DV_USART_Config.h) in the DUT project.
Use the configuration file from the selected CMSIS Driver Validation USART component.
Match the settings to the DUT hardware and driver capabilities.

| Setting | Required value |
| --- | --- |
| `DRV_USART` | Driver instance number from step 2 |
| `USART_CFG_TEST_MODE` | `1` for USART Server tests |
| `USART_CFG_SRV_MODE` | `1` for asynchronous commands |

#### Command exchange

Check the command settings for the DUT and Server.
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

#### Defaults for data exchange

Set the defaults for data exchange separately from the command settings.

| Parameter | Default |
| --- | --- |
| Mode | Asynchronous |
| Baud rate | 115200 baud |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Flow control | None |
| Synchronous clock format | `CPOL = 0` and `CPHA = 0` |
| Item count | A count that fits the planned transfer and available buffer space |

#### Test limits and coverage

Set the minimum and maximum baud rates for the tests.
Use the DUT clock, driver capabilities, documented Server capabilities and planned wiring to select the limits.
Check which baud rates the hardware can achieve.

1. Set the item counts.
2. Set the command and transfer timeouts.
3. Configure enough memory for the selected tests.
4. Enable the features that both devices and the wiring support.

Use the driver and Server documentation to check these test requirements.

- Asynchronous and synchronous modes, baud rates and data formats
- Clock, flow control, break and modem signals
- Transfers, aborts and events

Keep applicable tests that check whether the driver rejects unsupported operations.
If the Server capabilities are unknown, record the required capabilities and pending hardware checks.
Record the planned test coverage.
List each excluded test and the reason for its exclusion.
Record any additional wiring or Server support that each excluded test requires.

#### Optional preliminary test

Disconnect the Server before you install the loopback connection.
Set `USART_CFG_TEST_MODE` to `0`.
Connect Tx to Rx.
Set `USART_CFG_DEF_MODE` to `1` for the asynchronous default mode.
Loopback checks only part of the driver functionality.
Remove the loopback connection before you reconnect the Server.
Set `USART_CFG_TEST_MODE` to `1` for the full validation tests.

#### References

- [USART validation settings](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__usart__config.html)
- [USART validation and connections](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__dv__usart.html)
- [USART Server documentation](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__usart__server.html)

### 6. Build and check the DUT project

1. Select the DUT solution and the USART build context.
2. Build the project with CMSIS Developer Assistant.
3. Resolve any build errors.
4. Explain any relevant warnings.

Check these items in the project settings.

- The resolved target and the USART driver instance
- The USART Server test mode
- The RTOS integration
- The semihosting settings in the firmware and the debugger

Record the build context, build result and remaining limitations.
Deliver the DUT project and its supporting files after a successful build.

**Hardware tests remain pending.** A successful build does not show that the DUT runs or communicates with the Server.

### 7. Write the DUT documentation

Use the [USART example README.md](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Examples/USART/B-U585I-IOT02A/README.md) from the pack as the reference.
Create or update the DUT `README.md` for `<board_given_by_user>`.
Use the DUT configuration from steps 1 to 6.

Keep the section headings, order and structure of the reference document.
Do not add sections or information beyond the required updates.
