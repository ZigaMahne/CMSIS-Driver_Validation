# components.cmake

# component ARM::CMSIS:CORE@6.4.0
add_library(ARM_CMSIS_CORE_6_4_0 INTERFACE)
target_include_directories(ARM_CMSIS_CORE_6_4_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${CMSIS_PACK_ROOT}/ARM/CMSIS/6.4.0/CMSIS/Core/Include"
)
target_compile_definitions(ARM_CMSIS_CORE_6_4_0 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_link_libraries(ARM_CMSIS_CORE_6_4_0 INTERFACE
  ${CONTEXT}_ABSTRACTIONS
)

# component ARM::CMSIS:OS Tick:SysTick@1.0.5
add_library(ARM_CMSIS_OS_Tick_SysTick_1_0_5 OBJECT
  "${CMSIS_PACK_ROOT}/ARM/CMSIS/6.4.0/CMSIS/RTOS2/Source/os_systick.c"
)
target_include_directories(ARM_CMSIS_OS_Tick_SysTick_1_0_5 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${CMSIS_PACK_ROOT}/ARM/CMSIS/6.4.0/CMSIS/RTOS2/Include"
)
target_compile_definitions(ARM_CMSIS_OS_Tick_SysTick_1_0_5 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(ARM_CMSIS_OS_Tick_SysTick_1_0_5 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(ARM_CMSIS_OS_Tick_SysTick_1_0_5 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component ARM::CMSIS:RTOS2:Keil RTX5&Source@5.9.1
add_library(ARM_CMSIS_RTOS2_Keil_RTX5_Source_5_9_1 OBJECT
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/GCC/irq_armv7m.S"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_delay.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_evflags.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_evr.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_kernel.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_lib.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_memory.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_mempool.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_msgqueue.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_mutex.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_semaphore.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_system.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_thread.c"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/rtx_timer.c"
  "${SOLUTION_ROOT}/RTE/CMSIS/RTX_Config.c"
)
target_include_directories(ARM_CMSIS_RTOS2_Keil_RTX5_Source_5_9_1 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/RTE/CMSIS"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Include"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS/6.4.0/CMSIS/RTOS2/Include"
)
target_compile_definitions(ARM_CMSIS_RTOS2_Keil_RTX5_Source_5_9_1 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(ARM_CMSIS_RTOS2_Keil_RTX5_Source_5_9_1 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(ARM_CMSIS_RTOS2_Keil_RTX5_Source_5_9_1 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)
set_source_files_properties("${CMSIS_PACK_ROOT}/ARM/CMSIS-RTX/5.9.1/Source/GCC/irq_armv7m.S" PROPERTIES
  COMPILE_DEFINITIONS "STM32F429xx;_RTE_"
)

# component Keil::CMSIS Driver:I2C@3.1.0
add_library(Keil_CMSIS_Driver_I2C_3_1_0 OBJECT
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-Driver_STM32/1.5.0/Drivers/I2C_STM32.c"
)
target_include_directories(Keil_CMSIS_Driver_I2C_3_1_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${CMSIS_PACK_ROOT}/ARM/CMSIS-Driver_STM32/1.5.0/Drivers"
  "${CMSIS_PACK_ROOT}/ARM/CMSIS/6.4.0/CMSIS/Driver/Include"
)
target_compile_definitions(Keil_CMSIS_Driver_I2C_3_1_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_CMSIS_Driver_I2C_3_1_0 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_CMSIS_Driver_I2C_3_1_0 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:STM32Cube Framework:Classic@1.7.13
add_library(Keil_Device_STM32Cube_Framework_Classic_1_7_13 INTERFACE)
target_include_directories(Keil_Device_STM32Cube_Framework_Classic_1_7_13 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/Board/STM32F429I-DISC1/RTE/Device/STM32F429ZITx"
)
target_compile_definitions(Keil_Device_STM32Cube_Framework_Classic_1_7_13 INTERFACE
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_link_libraries(Keil_Device_STM32Cube_Framework_Classic_1_7_13 INTERFACE
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:STM32Cube HAL:Common@1.7.13
add_library(Keil_Device_STM32Cube_HAL_Common_1_7_13 OBJECT
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c"
)
target_include_directories(Keil_Device_STM32Cube_HAL_Common_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Inc"
)
target_compile_definitions(Keil_Device_STM32Cube_HAL_Common_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_Device_STM32Cube_HAL_Common_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_Device_STM32Cube_HAL_Common_1_7_13 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:STM32Cube HAL:Cortex@1.7.13
add_library(Keil_Device_STM32Cube_HAL_Cortex_1_7_13 OBJECT
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c"
)
target_include_directories(Keil_Device_STM32Cube_HAL_Cortex_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(Keil_Device_STM32Cube_HAL_Cortex_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_Device_STM32Cube_HAL_Cortex_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_Device_STM32Cube_HAL_Cortex_1_7_13 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:STM32Cube HAL:DMA@1.7.13
add_library(Keil_Device_STM32Cube_HAL_DMA_1_7_13 OBJECT
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c"
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c"
)
target_include_directories(Keil_Device_STM32Cube_HAL_DMA_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(Keil_Device_STM32Cube_HAL_DMA_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_Device_STM32Cube_HAL_DMA_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_Device_STM32Cube_HAL_DMA_1_7_13 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:STM32Cube HAL:GPIO@1.7.13
add_library(Keil_Device_STM32Cube_HAL_GPIO_1_7_13 OBJECT
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c"
)
target_include_directories(Keil_Device_STM32Cube_HAL_GPIO_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(Keil_Device_STM32Cube_HAL_GPIO_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_Device_STM32Cube_HAL_GPIO_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_Device_STM32Cube_HAL_GPIO_1_7_13 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:STM32Cube HAL:I2C@1.7.13
add_library(Keil_Device_STM32Cube_HAL_I2C_1_7_13 OBJECT
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c"
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c_ex.c"
)
target_include_directories(Keil_Device_STM32Cube_HAL_I2C_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(Keil_Device_STM32Cube_HAL_I2C_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_Device_STM32Cube_HAL_I2C_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_Device_STM32Cube_HAL_I2C_1_7_13 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:STM32Cube HAL:PWR@1.7.13
add_library(Keil_Device_STM32Cube_HAL_PWR_1_7_13 OBJECT
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c"
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c"
)
target_include_directories(Keil_Device_STM32Cube_HAL_PWR_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(Keil_Device_STM32Cube_HAL_PWR_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_Device_STM32Cube_HAL_PWR_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_Device_STM32Cube_HAL_PWR_1_7_13 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:STM32Cube HAL:RCC@1.7.13
add_library(Keil_Device_STM32Cube_HAL_RCC_1_7_13 OBJECT
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c"
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c"
)
target_include_directories(Keil_Device_STM32Cube_HAL_RCC_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
)
target_compile_definitions(Keil_Device_STM32Cube_HAL_RCC_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_Device_STM32Cube_HAL_RCC_1_7_13 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_Device_STM32Cube_HAL_RCC_1_7_13 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)

# component Keil::Device:Startup@2.6.3
add_library(Keil_Device_Startup_2_6_3 OBJECT
  "${SOLUTION_ROOT}/Board/STM32F429I-DISC1/RTE/Device/STM32F429ZITx/startup_stm32f429xx.s"
  "${SOLUTION_ROOT}/Board/STM32F429I-DISC1/RTE/Device/STM32F429ZITx/system_stm32f4xx.c"
)
target_include_directories(Keil_Device_Startup_2_6_3 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/Drivers/CMSIS/Device/ST/STM32F4xx/Include"
)
target_compile_definitions(Keil_Device_Startup_2_6_3 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
target_compile_options(Keil_Device_Startup_2_6_3 PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Keil_Device_Startup_2_6_3 PUBLIC
  ${CONTEXT}_ABSTRACTIONS
)
set(COMPILE_DEFINITIONS
  STM32F429xx
  _RTE_
)
cbuild_set_defines(AS_ARM COMPILE_DEFINITIONS)
set_source_files_properties("${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/MDK/Device/Source/ARM/STM32F42xxx_43xxx_OPT.s" PROPERTIES
  COMPILE_FLAGS "${COMPILE_DEFINITIONS}"
)
set(COMPILE_DEFINITIONS
  STM32F429xx
  _RTE_
)
cbuild_set_defines(AS_ARM COMPILE_DEFINITIONS)
set_source_files_properties("${CMSIS_PACK_ROOT}/Keil/STM32F4xx_DFP/2.16.0/MDK/Device/Source/ARM/STM32F4xx_OTP.s" PROPERTIES
  COMPILE_FLAGS "${COMPILE_DEFINITIONS}"
)
set(COMPILE_DEFINITIONS
  STM32F429xx
  _RTE_
)
cbuild_set_defines(AS_ARM COMPILE_DEFINITIONS)
set_source_files_properties("${SOLUTION_ROOT}/Board/STM32F429I-DISC1/RTE/Device/STM32F429ZITx/startup_stm32f429xx.s" PROPERTIES
  COMPILE_FLAGS "${COMPILE_DEFINITIONS}"
)
