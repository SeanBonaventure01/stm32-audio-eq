set(DSP_DIR     ${BSP_DIR}/Drivers/CMSIS/DSP)
set(CMSIS_CORE  ${BSP_DIR}/Drivers/CMSIS/Core)
set(CMSIS_DEVICE ${BSP_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx)

# Collect every DSP source file across all sub-modules (BasicMath, FFT,
# Filtering, Matrix, Statistics, etc.)
file(GLOB_RECURSE DSP_SOURCES CONFIGURE_DEPENDS
    ${DSP_DIR}/Source/*.c
)

add_library(cmsis_dsp STATIC ${DSP_SOURCES})

# arm_math.h and friends are part of the public API.
target_include_directories(cmsis_dsp PUBLIC
    ${DSP_DIR}/Include
)

# CMSIS core and device headers are needed to compile the library itself but
# are already propagated publicly by stm32hal; list them as PRIVATE here to
# avoid duplicate include paths for consumers.
target_include_directories(cmsis_dsp PRIVATE
    ${DSP_DIR}/PrivateInclude
    ${CMSIS_CORE}/Include
    ${CMSIS_DEVICE}/Include
    ${CONFIG_DIR}
)

# ARM_MATH_CM4 is already set globally but restated here for clarity.
target_compile_definitions(cmsis_dsp PRIVATE
    ARM_MATH_CM4
    __FPU_PRESENT=1
)
