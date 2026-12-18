# groups.cmake

# group Source Files
add_library(Group_Source_Files OBJECT
  "${SOLUTION_ROOT}/app_main.c"
)
target_include_directories(Group_Source_Files PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/."
)
target_compile_definitions(Group_Source_Files PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
add_library(Group_Source_Files_ABSTRACTIONS INTERFACE)
target_link_libraries(Group_Source_Files_ABSTRACTIONS INTERFACE
  ${CONTEXT}_ABSTRACTIONS
)
target_compile_options(Group_Source_Files PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Group_Source_Files PUBLIC
  Group_Source_Files_ABSTRACTIONS
)

# group I2C Server Files
add_library(Group_I2C_Server_Files OBJECT
  "${SOLUTION_ROOT}/Config/I2C_Server_HW.c"
  "${SOLUTION_ROOT}/Source/I2C_Server.c"
)
target_include_directories(Group_I2C_Server_Files PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/Config"
  "${SOLUTION_ROOT}/Include"
)
target_compile_definitions(Group_I2C_Server_Files PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
add_library(Group_I2C_Server_Files_ABSTRACTIONS INTERFACE)
target_link_libraries(Group_I2C_Server_Files_ABSTRACTIONS INTERFACE
  ${CONTEXT}_ABSTRACTIONS
)
target_compile_options(Group_I2C_Server_Files PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Group_I2C_Server_Files PUBLIC
  Group_I2C_Server_Files_ABSTRACTIONS
)

# group Board
add_library(Group_Board OBJECT
  "${SOLUTION_ROOT}/Board/STM32F429I-DISC1/main.c"
  "${SOLUTION_ROOT}/Board/STM32F429I-DISC1/Board_I2C.c"
)
target_include_directories(Group_Board PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_INCLUDE_DIRECTORIES>
  "${SOLUTION_ROOT}/Board/STM32F429I-DISC1"
)
target_compile_definitions(Group_Board PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_DEFINITIONS>
)
add_library(Group_Board_ABSTRACTIONS INTERFACE)
target_link_libraries(Group_Board_ABSTRACTIONS INTERFACE
  ${CONTEXT}_ABSTRACTIONS
)
target_compile_options(Group_Board PUBLIC
  $<TARGET_PROPERTY:${CONTEXT},INTERFACE_COMPILE_OPTIONS>
)
target_link_libraries(Group_Board PUBLIC
  Group_Board_ABSTRACTIONS
)
