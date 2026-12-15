---
id: proc-cmsis-dv-i2c-dut
type: procedure
title: "Create or update an I2C DUT project for CMSIS-Driver validation"
summary: "Configure standalone tests, Master and Slave transfers with an I2C Server, and semihosting for the DUT report."
status: draft
domain: project
license: Apache-2.0
triggers:
  - "Create an I2C DUT project for CMSIS-Driver validation"
  - "Configure I2C driver tests in DV_I2C_Config.h"
  - "Set the I2C addresses, bus speeds and synchronization pins on the DUT"
  - "Configure semihosting for the I2C validation report"
references:
  - proc-cmsis-dv-i2c-server
---

# Create or update the DUT project for CMSIS-Driver I2C validation

Use `<board_given_by_user>` as the device under test (DUT).
The DUT runs the CMSIS-Driver I2C validation tests and produces the report.
The standalone tests need only the DUT.
For communication tests, the DUT sends commands as Master to the I2C Server on a second board.
The DUT can then operate as Master or Slave for the data transfer.

## Before you start

Use CMSIS Developer Assistant for all steps.
Follow the workspace instructions and the relevant documentation.
Keep changes in the DUT project.
Do not change shared board layers or installed pack files.

Use these resources in the [CMSIS-Driver_Validation pack](https://github.com/ARM-software/CMSIS-Driver_Validation).

| Path in the pack | Purpose |
| --- | --- |
| `Template` | Portable structure for the DUT project |
| `Examples/I2C` | Example of DUT configuration and connections |
| `Tools/I2C_Server` | I2C Server template and example |

Use the documentation and project settings to identify the DUT project and its folder.
Identify the board model, revision, microcontroller (MCU) and processor core.

- Ask the user for essential information that the project and documentation do not provide.
- If several choices meet the requirements, ask the user to select one.

## Procedure

### 1. Identify the DUT and plan the wiring

Find the board manual and schematic.
Find the MCU datasheet, reference manual and errata.
Check the board model, revision, MCU and core against these documents.

1. Identify the available I2C peripherals.
2. Trace each route from the MCU pins to the connector pins.
3. Identify the jumpers and solder bridges on each route.
4. Check for conflicts with the debug probe's Virtual COM Port, diagnostics and other board functions.
5. If several routes remain valid, ask the user to select one.

#### Locate the Server project

Skip this step for standalone tests.
If the workspace does not contain the Server project, ask the user for its path.
If the path is unavailable, use the pack documentation to identify the signals and voltage levels.
Mark creation of the Server project as pending if it does not exist.
Record the Server pin assignments and compatibility checks that remain open.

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
For Server tests, check compatibility with the validation release and command protocol that the Server uses.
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

Select the I2C driver implementation.
Check that `Driver_I2C<n>` maps to the selected physical peripheral and pins.
The driver number can differ from the peripheral number.
The DUT and Server use independent driver instance numbers.

Identify the I2C clock source and the bus speeds that the DUT can support in each role.

Check the driver and hardware documentation for these capabilities.

- Master and Slave operation with 7-bit addresses
- Standard mode at 100 kHz and Fast mode at 400 kHz for the selected tests
- Repeated START without an intermediate STOP
- Callbacks, transfers, transfer counts, aborts and events
- Bus clear and recovery

For Server tests, select a GPIO driver that can read SCL and SDA without changing their I2C function.

Compare the documented capabilities with the planned tests and wiring.
Record the supported features, wiring requirements and limitations.
If Server details are missing, record the compatibility checks for later.

### 3. Create or adapt the DUT project

Use the Driver Validation template for both new and existing projects.

| Project | Action |
| --- | --- |
| New | Keep only the I2C context and the selected board layer. Keep the filenames `CMSIS_DV.csolution.yml` and `CMSIS_DV.cproject.yml`. |
| Existing | Use the template to add the missing validation components. |

Keep one copy of the original `app_main` entry point.

Use the component identifiers from the selected packs.
Check that the project includes the selected I2C driver and the required device support.
Check that the project includes these components.

- `CMSIS Driver Validation:Framework`
- `CMSIS Driver Validation:I2C`
- `CMSIS:RTOS2:Keil RTX5&Source`
- `CMSIS:OS Tick:SysTick`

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

Call `app_main()` once after board initialization.
Call `cmsis_dv(NULL)` once from an RTOS thread.
Resolve any remaining dependencies for the I2C validation context.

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

### 5. Configure the I2C tests

Update `DV_I2C_Config.h` in the DUT project.
Use the configuration file from the selected CMSIS Driver Validation I2C component.
Match the settings to the DUT hardware and driver capabilities.

| Setting | Required value |
| --- | --- |
| `DRV_I2C` | Driver instance number from step 2 |
| `I2C_SERVER_EN` | `0` for standalone tests only or `1` to include Server tests |
| `I2C_GPIO_DRV` | GPIO driver number for Server tests |
| `I2C_DUT_READY_PIN`, `I2C_SERVER_SYNC_PIN` | Local synchronization pins from step 1 |
| `I2C_SCL_PIN`, `I2C_SDA_PIN` | Local GPIO identifiers for the two bus lines |

The suite has 10 standalone tests and 13 additional Server tests.
Check the individual test switches to determine which tests will run.
For standalone tests only, skip the Server settings and go to **Optional preliminary test**.

#### Command exchange

Check the command settings for the DUT and Server.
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

#### Defaults for data exchange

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

Set `I2C_SERVER_FAST` to `0` for 100 kHz, `1` for 400 kHz or `2` for both speeds.
Check that both boards support each selected speed.

| DUT role | Action |
| --- | --- |
| Master | Raise `DUT_READY`. Wait for `SERVER_SYNC` to go high before the transfer. |
| Slave | Set the DUT Slave address. Register the buffer before you raise `DUT_READY`. Wait for `SERVER_SYNC` to indicate completion. |

After the phase, the DUT lowers `DUT_READY`.
Wait for `SERVER_SYNC` to go low before the next request.

#### Test limits and coverage

Set `I2C_BUFFER_SIZE` to a value from 32 to 1024 bytes.
The basic transfer lengths are 1, 2, 3, 4, 32, 255, 256, 257 and 1024 bytes.
The tests skip lengths above the limit.
Reserve space for two buffers of `I2C_BUFFER_SIZE` bytes each.

If `I2C_ADDRESS_NACK_EN` is `1`, set `I2C_UNUSED_ADDRESS` to a third address, for example `0x43`.
Verify that no device acknowledges it.

If `I2C_ACTIVE_ABORT_EN` is `1`, check that `GetDataCount()` advances during a Master read.
After the abort, compare the final count with the number of bytes that the driver wrote.
Check that the remaining buffer bytes did not change.

Check Master and Slave transfers, role changes, repeated START and bus recovery.
Record the planned test coverage.
List each excluded test and the reason for its exclusion.
Record any additional wiring or Server support that each excluded test requires.

#### Optional preliminary test

Set `I2C_SERVER_EN` to `0` to check the driver without a Server.
Keep the pull-ups on SCL and SDA for the bus clear test.
For communication tests, connect the Server and set `I2C_SERVER_EN` to `1`.
Check `I2C_ServerIdentity` before the data transfers.

#### References

- I2C validation settings in `Config/DV_I2C_Config.h`
- I2C validation and connections in `Examples/I2C/B-U585I-IOT02A/README.md`
- I2C Server documentation in `Tools/I2C_Server/STM32F429I-DISC1/README.md`
- Command and response formats in `Tools/I2C_Server/Template/Include/I2C_Server_Protocol.h`

### 6. Build and check the DUT project

1. Select the DUT solution and the I2C build context.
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

Use `Examples/I2C/B-U585I-IOT02A/README.md` from the pack as the reference.
Create or update the DUT `README.md` for `<board_given_by_user>`.
Use the DUT configuration from steps 1 to 6.

Keep the section headings, order and structure of the reference document.
Do not add sections or information beyond the required updates.
