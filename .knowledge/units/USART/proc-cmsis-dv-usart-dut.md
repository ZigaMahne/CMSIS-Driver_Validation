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
The DUT project contains the USART driver tests and runs the CMSIS-Driver Validation suite.
A separate project runs a compatible USART Server on dedicated hardware.
The Server supplies the signals and data for extensive communication tests.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Template` | Portable structure for the DUT project |
| `Examples/USART` | Example of DUT configuration and connections |

Use the available documentation and project settings to identify the DUT project and its folder.
Identify the board model, revision, microcontroller (MCU) and processor core.

- If essential information is missing, ask the user for it.
- If you cannot determine a configuration detail, ask the user about it.
- If several choices meet the requirements, ask the user to select one.

## Procedure

### 1. Identify the DUT and plan the wiring

Find the board manual and schematic.
Find the MCU datasheet, reference manual and errata.
Check the board model, revision, MCU and core against these documents.

1. Identify the available USART peripherals.
2. Trace each possible route from the MCU pins to the connector pins.
3. Identify the jumpers, solder bridges and pin conflicts on each route.
4. If several routes remain valid, ask the user to select one.

#### Locate the Server project

If the workspace does not contain the Server project, ask the user for its path.
If the user does not supply a path, follow these steps.

1. Use the pack documentation to determine the required signals and voltage levels.
2. Mark the creation of the Server project and the mapping of its connector pins as pending.

#### Plan the connections

Record the DUT pin assignments and the planned connections in a wiring table.
Cite the relevant documents and sections for the connections.

| Connection | DUT | Server |
| --- | --- | --- |
| Data from the DUT | Tx output | Rx input |
| Data from the Server | Rx input | Tx output |
| Common ground | GND | GND |

Add the clock, modem and flow control connections that each test mode requires.
Check the documented I/O voltage levels for compatibility.
Identify the wiring changes that you must make before you enable each additional test mode.

### 2. Select the CMSIS-Packs and board support

Select compatible releases of these packs.

- Device Family Pack (DFP)
- Board Support Pack (BSP)
- `CMSIS-Driver_Validation`

Prefer the latest releases that meet the existing constraints.
Check that the packs support the board model, revision, MCU and core.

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
Reuse the board layer from the pack without changes.
Change the layer only when necessary to resolve a problem that you find during validation.

#### Driver and dependencies

Resolve the dependencies on CMSIS, CMSIS-RTX and CMSIS-Compiler.
Select the USART driver implementation.
Check that `Driver_USART<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.

### 3. Create or adapt the DUT project

Use the Driver Validation template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Keep only the USART context and the selected board layer. Keep the filenames `CMSIS_DV.csolution.yml` and `CMSIS_DV.cproject.yml`. |
| Existing | Use the template to add the missing validation components. |

Do not replace the original `app_main` entry point.
Do not add a second copy of `app_main`.

Check that the project supports the USART peripheral.
Check that the project includes all four components.

- CMSIS Driver Validation Framework
- CMSIS Driver Validation USART
- CMSIS RTOS2 RTX5
- CMSIS OS Tick SysTick

Determine how much memory the DUT data buffers need.
Adjust the startup and linker settings in the board layer to provide that memory.

Configure the existing `app_main` sequence to call `cmsis_dv(NULL)` once from an RTOS thread after board initialization.
Resolve any remaining dependencies for the USART validation context.

### 4. Configure semihosting for the DUT

Configure standard input and output (STDIO) to use semihosting with the selected compiler and runtime.
Apply the changes to all affected files in the board layer.

#### Remove UART retargeting

The UART module for STDIO retargeting implements `stdio_init`, `stderr_putchar`, `stdout_putchar` and `stdin_getchar`.

1. If the project contains this module, remove it.
2. Remove calls to `stdio_init()` from the application initialization code.
3. Remove the associated `CMSIS-Compiler:STDOUT`, `CMSIS-Compiler:STDIN` and `CMSIS-Compiler:STDERR` component references.

Do not create a component called `Semihosting`.
The project allows some validation dependencies to remain unresolved after you remove these components.

#### Configure the debug adapter

Configure the debug adapter in the DUT solution file (`csolution.yml`).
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

Update [`DV_USART_Config.h`](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Config/DV_USART_Config.h) from the CMSIS Driver Validation USART component.
Match the settings to the DUT hardware and driver capabilities.
See the [USART configuration guide](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__usart__config.html).

| Setting | Required value |
| --- | --- |
| `DRV_USART` | Driver instance number from step 2 |
| `USART_CFG_TEST_MODE` | `1` (USART Server) |
| `USART_CFG_SRV_MODE` | `1` (asynchronous) |

#### Commands and data exchange

Specify the Server command settings that the DUT must match.
Set the defaults for data exchange separately.

| Parameter | Server commands | Data exchange defaults |
| --- | --- | --- |
| Mode | Asynchronous | Asynchronous |
| Baud rate | 115200 baud | 115200 baud |
| Data bits | 8 | 8 |
| Parity | None | None |
| Stop bits | 1 | 1 |
| Flow control | None | None |

For synchronous tests, set the default clock polarity (`CPOL`) to `0`.
Set the default clock phase (`CPHA`) to `0` for these synchronous tests.

#### Baud rates and test coverage

Set the minimum and maximum baud rates for the tests based on these factors.

- DUT clock configuration
- Driver capabilities
- Documented Server capabilities
- Planned wiring

Enable only features that both the selected USART peripheral and the board support.
Use the documentation to check driver and Server support for these features.
If the Server capabilities are unknown, record the required capabilities and the checks to complete before hardware tests.

Record the scope of the hardware tests.
List each excluded test and the reason for its exclusion.
Record any additional wiring or Server support that each excluded test requires.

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
