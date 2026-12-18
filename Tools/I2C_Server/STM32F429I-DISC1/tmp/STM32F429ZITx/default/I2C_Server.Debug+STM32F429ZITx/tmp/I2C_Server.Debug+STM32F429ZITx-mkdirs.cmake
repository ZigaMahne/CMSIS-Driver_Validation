# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx")
  file(MAKE_DIRECTORY "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx")
endif()
file(MAKE_DIRECTORY
  "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/1"
  "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx"
  "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx/tmp"
  "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx/src/I2C_Server.Debug+STM32F429ZITx-stamp"
  "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx/src"
  "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx/src/I2C_Server.Debug+STM32F429ZITx-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx/src/I2C_Server.Debug+STM32F429ZITx-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/work/validation/I2C/dev/test/Tools/I2C_Server/STM32F429I-DISC1/tmp/STM32F429ZITx/default/I2C_Server.Debug+STM32F429ZITx/src/I2C_Server.Debug+STM32F429ZITx-stamp${cfgdir}") # cfgdir has leading slash
endif()
