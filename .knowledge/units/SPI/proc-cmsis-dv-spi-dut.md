---
id: proc-cmsis-dv-spi-dut
type: procedure
title: "Create or update an SPI DUT project for CMSIS-Driver validation"
summary: "Build an SPI DUT project that uses an SPI Server for driver tests and semihosting for reports."
status: draft
domain: project
license: Apache-2.0
triggers:
  - "Create an SPI DUT project for CMSIS-Driver validation"
  - "Configure SPI driver tests in DV_SPI_Config.h"
  - "Set SPI command speed and slave select on the DUT"
  - "Configure semihosting for the SPI validation report"
references:
  - proc-cmsis-dv-spi-server
---

# Create or update the DUT project for CMSIS-Driver SPI validation

Use `<board_given_by_user>` as the device under test (DUT).
The DUT project contains the SPI driver tests and runs the CMSIS-Driver Validation suite.
A separate project runs a compatible SPI Server on dedicated hardware.
The DUT and Server exchange commands and data for extensive communication tests.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Template` | Portable structure for the DUT project |
| `Examples/SPI` | Example of DUT configuration and connections |
| `Tools/SPI_Server` | SPI Server template and example |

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

1. Identify the available SPI peripherals.
2. Trace each possible route from the MCU pins to the connector pins.
3. Identify the jumpers and solder bridges on each route.
4. Check for conflicts with other board functions.
5. If several routes remain valid, ask the user to select one.

#### Locate the SPI Server project

If the workspace does not contain the Server project, ask the user for its path.
If the user does not supply a path, follow these steps.

1. Use the pack documentation to determine the required signals and voltage levels.
2. Mark the creation of the Server project as pending.
3. Mark the Server connector mapping and compatibility checks as pending.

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

Record the DUT pin assignments and planned connections in a wiring table.
Cite the documents and sections that describe the connections.
Record any missing Server pin assignments and pending hardware checks.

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

#### Driver and peripheral

Resolve the dependencies on CMSIS, CMSIS-RTX and CMSIS-Compiler.
Select the SPI driver implementation.
Check that `Driver_SPI<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.

Identify the SPI clock source and the bus speeds that the DUT can achieve.
Check the driver and peripheral documentation for the following capabilities.

- Master and slave operation
- SS modes
- Clock and frame formats
- Data widths and bit orders
- Transfers and events

Compare these capabilities with the planned Server configuration, wiring and tests.
Record any unresolved questions about capabilities, wiring or test coverage.

### 3. Create or adapt the DUT project

Use the Driver Validation template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Keep only the SPI context and the selected board layer. Keep the filenames `CMSIS_DV.csolution.yml` and `CMSIS_DV.cproject.yml`. |
| Existing | Use the template to add the missing validation components. |

Do not replace the original `app_main` entry point.
Do not add a second copy of `app_main`.

Check that the project includes the selected SPI driver and the required device support.
Check that the project includes all four components.

- CMSIS Driver Validation Framework
- CMSIS Driver Validation SPI
- CMSIS RTOS2 RTX5
- CMSIS OS Tick SysTick

#### Hardware and memory

Check the SPI pins, clocks, interrupts and any required direct memory access (DMA) configuration.
Do not duplicate the startup code or the initialization of the peripheral.

Where applicable, check the following items.

- Interrupt priorities for the RTOS
- Memory that the DMA controller can access
- Buffer alignment and cache handling

Check the buffer, heap and stack requirements of the selected validation code.
If the Server configuration is available, check that its buffers can hold the planned transfers.

#### Timing and startup

Check the validation timing and the RTOS tick frequency.
Keep the timing assumptions of the selected implementation.
If the project requires a different tick frequency, convert all delays and timeouts consistently.

Configure the existing `app_main` sequence to call `cmsis_dv(NULL)` once from an RTOS thread after board initialization.
Resolve any remaining dependencies for the SPI validation context.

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

### 5. Configure the SPI tests

Update [`DV_SPI_Config.h`](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Config/DV_SPI_Config.h) from the selected CMSIS Driver Validation SPI component.
Match the settings to the DUT hardware and driver capabilities.

| Setting | Value to use |
| --- | --- |
| `DRV_SPI` | DUT driver instance number from step 2 |
| `SPI_CFG_TEST_MODE` | `1` for SPI Server tests |
| `SPI_CFG_SRV_SS_MODE` | A supported mode for software or hardware control of the DUT SS output |
| `SPI_CFG_SRV_BUS_SPEED` | A bus speed for reliable command exchange with the selected Server |

#### Command exchange

Check the fixed command settings for the DUT and Server.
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
Check that the DUT, the Server in slave mode and the wiring support this speed.

#### Defaults for data exchange

Set the defaults for data exchange separately from the command settings.

| Parameter | Default to use |
| --- | --- |
| SS mode | A supported SS mode |
| Clock format | `CPOL = 0` and `CPHA = 0` |
| Data bits | 8 |
| Bit order | MSB first |
| Bus speed | A speed that both devices and the wiring support |
| Item count | A count that fits the planned transfer and available buffer space |

Use the template value of 1 MHz as a starting point only if the setup supports it.

#### Test limits and coverage

Set the minimum and maximum test speeds.
Use the DUT clock, driver capabilities, documented Server capabilities and planned wiring to select the limits.
Check which speeds the hardware can achieve.
Record any limits that the Server or test setup places on coverage.

1. Set the item counts and the data width mask.
2. Set the command and transfer timeouts.
3. Configure enough memory for the selected tests.
4. Configure the features that both devices support.

Use the driver and Server documentation to check the following test requirements.

- Master and slave roles, role changes and SS behavior in each mode
- Clock and frame formats, data widths and bit orders
- Transfers, aborts and events

Keep applicable tests that check whether the driver rejects unsupported operations.
If the Server capabilities are unknown, list the pending checks and unresolved settings before hardware tests.
Record the planned coverage, each excluded test and the reason for its exclusion.
Identify any additional wiring or Server support that each excluded test requires.

#### Optional preliminary test

For a preliminary loopback test, connect MOSI to MISO.
Loopback covers only part of the driver functionality.
The full validation still requires the SPI Server.

#### References

- [SPI validation settings](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__spi__config.html)
- [SPI validation and connections](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__dv__spi.html)
- [SPI Server documentation](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__spi__server.html)

### 6. Build and check the DUT project

1. Select the DUT solution and the SPI build context.
2. Build the project with CMSIS Developer Assistant.
3. Resolve any build errors.
4. Explain any relevant warnings.

Check the following items in the project settings.

- Resolved target and SPI driver instance
- SPI Server test mode and command settings
- RTOS integration and memory requirements
- Semihosting settings in the firmware and debugger

Record the build context, build result, selected tests and remaining limitations.
Deliver the DUT project and its supporting files after a successful build.

#### Pending hardware tests

Record these checks for a separate run with both boards.

- Wiring and SS pull-up
- Server startup
- Command exchange

A successful build alone cannot show that the DUT runs or communicates with the Server.

#### Troubleshooting during hardware tests

| Symptom | Action |
| --- | --- |
| The Server does not respond. | Check the driver mapping, Server readiness and command speed. |
| The data do not match. | Check the SS pull-up, wiring and signal quality. Consider a lower bus speed. |

### 7. Write the DUT documentation

Use the [SPI example README.md](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Examples/SPI/B-U585I-IOT02A/README.md) from the pack as the reference.
Create or update the DUT `README.md` for `<board_given_by_user>`.
Use the DUT configuration from steps 1 to 6.

Keep the section headings, order and structure of the reference document.
Do not add sections or information beyond the required updates.
