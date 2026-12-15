---
id: proc-cmsis-dv-ethernet-dut
type: procedure
title: "Create or update an Ethernet DUT project for CMSIS-Driver validation"
summary: "Build an Ethernet DUT project to test MAC and PHY drivers with internal loopback and an external loopback plug."
status: draft
domain: project
license: Apache-2.0
triggers:
  - "Create an Ethernet DUT project for CMSIS-Driver validation"
  - "Configure Ethernet MAC and PHY loopback tests"
  - "Select the Ethernet driver pair in DV_ETH_Config.h"
  - "Configure Ethernet validation timeouts and PTP tolerance"
---

# Create or update the DUT project for CMSIS-Driver Ethernet validation

Use `<board_given_by_user>` as the device under test (DUT).
The DUT runs the CMSIS-Driver Ethernet validation tests and produces the report.
The tests cover the media access controller (MAC) and the physical layer transceiver (PHY).
They use internal loopback and an external Ethernet loopback plug.
They do not require a separate validation Server.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.
Keep changes in the DUT project.
Do not change shared board layers or installed pack files.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Template` | Portable structure for the DUT project |
| `Examples/Ethernet` | Example of DUT configuration and loopback connections |

Use the documentation and project settings to identify the DUT project and its folder.
Identify the board model, revision, microcontroller (MCU) and processor core.

- Ask the user for essential information that the project and documentation do not provide.
- If several choices meet the requirements, ask the user to select one.

## Procedure

### 1. Identify the DUT and plan the wiring

Find the board manual and schematic.
Find the MCU datasheet, reference manual and errata.
Find the PHY datasheet and errata.
Check the board model, revision, MCU and core against these documents.

Identify the Ethernet MAC, PHY model and Ethernet connector.

#### Interface and clock

Check each available Ethernet interface.

| Item | What to identify |
| --- | --- |
| Media interface | MII or RMII data and control signals |
| Signal routes | MCU pins, jumpers, solder bridges and conflicts |
| PHY management | MDIO and MDC signals, PHY management address and strap settings |
| PHY startup | Reset and power controls |
| Reference clock | Clock source and signal direction |

If several routes remain valid, ask the user to select one.
Check the required clock frequency and startup sequence for the selected interface.
Check that the PHY supports the planned loopback connections and the operating modes of the test suite.

#### Plan the connections

Check the routing of the data, control and clock signals between the MAC and PHY.
Identify the external loopback plug for the selected connector.
For the reference 100 Mbit/s connection, use these contacts on the external loopback plug.

| Signal | Transmit pin | Receive pin |
| --- | --- | --- |
| Positive | TX+ (pin 1) | RX+ (pin 3) |
| Negative | TX- (pin 2) | RX- (pin 6) |

Record the clock source, signal direction and loopback connections.

Resolve pin conflicts before you record the connections.
Record the DUT pin assignments and planned connections in a wiring table.
Cite the documents and sections that describe the connections.
Record any missing pin assignments and pending hardware checks.

### 2. Select the CMSIS-Packs and board support

Select compatible releases of these packs.

- Device Family Pack (DFP)
- Board Support Pack (BSP)
- `CMSIS-Driver`
- `CMSIS-Driver_Validation`

Prefer the latest releases that meet the existing constraints.
Check that the packs support the board model, revision, MCU and core.
Check that the selected drivers support the PHY model.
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

Select the MAC and PHY drivers for the physical devices on the board.
Check the symbols that each driver exports.

| Driver | Exported symbol |
| --- | --- |
| Ethernet MAC | `Driver_ETH_MAC<n>` |
| Ethernet PHY | `Driver_ETH_PHY<n>` |

The validation suite uses `DRV_ETH` to select both drivers.
The two symbols must have the same numeric suffix `<n>`.
The PHY management address on MDIO is a separate setting.
The driver number can differ from the peripheral number.

1. Use the documented driver settings to resolve any mismatch between the driver symbols and the physical devices.
2. Check that the MAC driver supplies the `PHY_Read` and `PHY_Write` callbacks that the PHY driver requires.
3. Check the media interface, PHY address, clocks and board initialization against the driver settings.

### 3. Create or adapt the DUT project

Use the Driver Validation template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Keep only the Ethernet context and the selected board layer. Keep the filenames `CMSIS_DV.csolution.yml` and `CMSIS_DV.cproject.yml`. |
| Existing | Use the template to add the missing validation components. |

Keep one copy of the original `app_main` entry point.

Use the component identifiers from the selected packs.
Check that the project includes the selected MAC and PHY drivers and the required device support.
Check that the project includes these components.

- CMSIS Driver Validation Framework
- CMSIS Driver Validation Ethernet
- CMSIS RTOS2 RTX5
- CMSIS OS Tick SysTick

#### Hardware and memory

Configure the pins, clocks, interrupts and any required direct memory access (DMA) channels.
Use interrupt priorities that the RTOS supports.
For DMA transfers, check that the DMA controller can access the descriptors and buffers.
Check descriptor and buffer alignment, cache handling and memory protection unit (MPU) settings.

Check the buffer, heap and stack requirements of the selected tests.
Adjust the startup and linker settings in the board layer if necessary.

#### Timing and startup

Check the RTOS tick frequency.
Use a 1 ms RTX tick unless the selected implementation supports a different rate.
If the project requires a different tick frequency, recalculate each delay and timeout in ticks.
Keep the resulting times consistent with the validation tests.

Keep the existing `app_main` sequence.
Call `cmsis_dv(NULL)` once from an RTOS thread after board initialization.
Do not let another network stack or application thread control the MAC or PHY during validation.
Resolve any remaining dependencies for the Ethernet validation context.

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

### 5. Configure the Ethernet tests

Update [`DV_ETH_Config.h`](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Config/DV_ETH_Config.h) in the DUT project.
Use the configuration file from the selected CMSIS Driver Validation Ethernet component.
Match the settings to the DUT hardware and driver capabilities.

| Setting | Required value |
| --- | --- |
| `DRV_ETH` | Common MAC and PHY driver number from step 2 |

#### Timeouts and clock accuracy

Set each timing parameter for the selected hardware.

| Parameter | Default | Basis for the setting |
| --- | --- | --- |
| `ETH_LINK_TIMEOUT` | 3000 ms | Expected PHY startup and link timing |
| `ETH_TRANSFER_TIMEOUT` | 100 ms | Expected transfer time |
| `ETH_PTP_TIME_REF` | 1000 ms | Reference interval for the Precision Time Protocol (PTP) test |
| `ETH_PTP_TOLERANCE` | 0 ns | Documented clock accuracy and timing requirements |

#### Test limits and coverage

Compare the tests in the selected suite with the driver capabilities.
Check the speed and duplex settings that the [Ethernet test code](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Source/DV_ETH.c) assumes.
Several reference tests use 100 Mbit/s in full-duplex mode.

Review internal and external loopback separately.

The internal test uses the loopback function of the MAC.
The external test follows this sequence.

1. The suite checks the internal loopback of the PHY.
2. It negotiates the physical link.
3. It transfers data through the external loopback plug.

Record the timing assumptions and loopback requirements for the hardware tests.
Record the planned test coverage.
List each excluded test and the reason for its exclusion.
Record any additional wiring or loopback equipment that each excluded test requires.

#### References

- [Ethernet validation settings](https://arm-software.github.io/CMSIS-Driver_Validation/main/group__eth__config.html)
- [Ethernet validation and connections](https://arm-software.github.io/CMSIS-Driver_Validation/latest/group__dv__eth.html)

### 6. Build and check the DUT project

1. Select the DUT solution and the Ethernet build context.
2. Build the project with CMSIS Developer Assistant.
3. Resolve any build errors.
4. Explain any relevant warnings.

Check the following items in the project settings.

| Area | Items to check |
| --- | --- |
| Target and drivers | Resolved target, common driver number, MAC configuration and PHY configuration |
| Interface | Media interface, PHY management address, clocks and reset settings |
| Timing | RTOS timing and timeouts |
| Memory | Heap and stack requirements, DMA descriptors and buffers, cache handling |
| Reception | Receive (RX) events or polling |
| Semihosting | Firmware and debugger settings |

Record the build context, pack versions, build result, test scope and remaining limitations.
Deliver the DUT project and its supporting files after a successful build.

**Hardware tests remain pending.** A successful build alone cannot show that the DUT runs or communicates over Ethernet.

### 7. Write the DUT documentation

Use the [Ethernet example README.md](https://github.com/ARM-software/CMSIS-Driver_Validation/blob/main/Examples/Ethernet/NUCLEO-H563ZI/README.md) from the pack as the reference.
Create or update the DUT `README.md` for `<board_given_by_user>`.
Use the DUT configuration from steps 1 to 6.

Keep the section headings, order and structure of the reference document.
Do not add sections or information beyond the required updates.
