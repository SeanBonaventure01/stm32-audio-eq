# Toolchain file for arm-none-eabi GCC cross-compiler.
# Pass to CMake via: cmake -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake ..

set(CMAKE_SYSTEM_NAME      Generic)
set(CMAKE_SYSTEM_PROCESSOR ARM)

# Locate the cross-compiler. Falls back to bare names so the user just needs
# arm-none-eabi-gcc on their PATH.
find_program(ARM_CC  arm-none-eabi-gcc REQUIRED)
find_program(ARM_CXX arm-none-eabi-g++ REQUIRED)

set(CMAKE_C_COMPILER   ${ARM_CC})
set(CMAKE_CXX_COMPILER ${ARM_CXX})
set(CMAKE_ASM_COMPILER ${ARM_CC})

# Post-build utilities – stored in cache so they are accessible from any
# CMakeLists.txt via ${CMAKE_OBJCOPY} / ${CMAKE_SIZE} etc.
find_program(CMAKE_AR      arm-none-eabi-ar      REQUIRED)
find_program(CMAKE_RANLIB  arm-none-eabi-ranlib  REQUIRED)
find_program(CMAKE_OBJCOPY arm-none-eabi-objcopy REQUIRED)
find_program(CMAKE_OBJDUMP arm-none-eabi-objdump REQUIRED)
find_program(CMAKE_SIZE    arm-none-eabi-size    REQUIRED)

# Prevent CMake from running a full link test when probing the compiler;
# that test would fail because we have no host OS to run the binary.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Don't search for programs/libraries in the host sysroot.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
