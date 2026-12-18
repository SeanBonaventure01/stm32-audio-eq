set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/linker/STM32F407VGTX_FLASH.ld)

add_executable(${PROJECT_NAME}
    main.c
    dac.c 
    timer.c
    stm32f4xx_it.c
    usb.c
    usb_descriptors.c
    draw_task.c
    ${CMAKE_SOURCE_DIR}/startup/startup_stm32f407vgtx.s
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    bsp_discovery
    stm32hal
    cmsis_dsp
    freertos
    tinyusb
    -lc
    -lm
)

target_link_options(${PROJECT_NAME} PRIVATE
    # MCU flags must also be present at link time so the linker selects the
    # correct multilib (hard-float ABI, Thumb-2, Cortex-M4).
    ${MCU_FLAGS}
    -T${LINKER_SCRIPT}
    -Wl,-Map=${PROJECT_NAME}.map,--cref
    -Wl,--gc-sections
    -Wl,--print-memory-usage
    -specs=nano.specs
    -specs=nosys.specs
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    SUFFIX ".elf"
)

# Depend on the linker script so a re-link is triggered if it changes.
set_target_properties(${PROJECT_NAME} PROPERTIES
    LINK_DEPENDS ${LINKER_SCRIPT}
)

# ── Flash target: cmake --build build --target flash ─────────────────────
add_custom_target(flash
    COMMAND st-flash --format ihex write $<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.hex
    DEPENDS ${PROJECT_NAME}
    COMMENT "Flashing ${PROJECT_NAME}.hex via ST-Link"
)

# ── Post-build: generate Intel HEX and flat binary ───────────────────────
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex
            $<TARGET_FILE:${PROJECT_NAME}>
            ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary
            $<TARGET_FILE:${PROJECT_NAME}>
            ${PROJECT_NAME}.bin
    COMMAND ${CMAKE_SIZE} --format=berkeley $<TARGET_FILE:${PROJECT_NAME}>
    COMMAND ${CMAKE_SIZE} --format=sysv    $<TARGET_FILE:${PROJECT_NAME}>
    COMMENT "Generating ${PROJECT_NAME}.hex / .bin and printing size"
)
