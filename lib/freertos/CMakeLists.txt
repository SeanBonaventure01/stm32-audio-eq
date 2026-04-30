set(FREERTOS_DIR ${BSP_DIR}/Middlewares/Third_Party/FreeRTOS/Source)
set(CMSIS_CORE   ${BSP_DIR}/Drivers/CMSIS/Core)
set(CMSIS_DEVICE ${BSP_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx)

set(FREERTOS_SOURCES
    ${FREERTOS_DIR}/croutine.c
    ${FREERTOS_DIR}/event_groups.c
    ${FREERTOS_DIR}/list.c
    ${FREERTOS_DIR}/queue.c
    ${FREERTOS_DIR}/stream_buffer.c
    ${FREERTOS_DIR}/tasks.c
    ${FREERTOS_DIR}/timers.c
    # Cortex-M4F port (hard-float ABI, matches -mfloat-abi=hard)
    ${FREERTOS_DIR}/portable/GCC/ARM_CM4F/port.c
    # heap_4: general-purpose allocator with free() support
    ${FREERTOS_DIR}/portable/MemMang/heap_4.c
)

add_library(freertos STATIC ${FREERTOS_SOURCES})

# FreeRTOS.h, task.h, semphr.h etc. are public; FreeRTOSConfig.h must also
# be findable by both the library and its consumers.
target_include_directories(freertos PUBLIC
    ${FREERTOS_DIR}/include
    ${FREERTOS_DIR}/portable/GCC/ARM_CM4F
    ${CONFIG_DIR}               # FreeRTOSConfig.h lives here
)

target_include_directories(freertos PRIVATE
    ${CMSIS_CORE}/Include
    ${CMSIS_DEVICE}/Include
)
