cmake_minimum_required(VERSION 3.25)

###################### VARIABLES ######################################
set (PROJECT_NAME             "launchbed4")
set (PROJECT_TYPE             "exe")
set (RUNTIME_LIBRARY          "--specs=nano.specs")
set (RUNTIME_LIBRARY_SYSCALLS "--specs=nosys.specs")

# Placa alvo: F411 (Blackpill STM32F411CEU6) ou F722 (STM32F722RET6)
# Escolha pelo preset (CMakePresets.json) ou com -DMCU=F722
set (MCU "F411" CACHE STRING "Target MCU: F411 or F722")
set_property (CACHE MCU PROPERTY STRINGS F411 F722)

set (STM32CUBE_DIR            "/home/jrm/Code/stm32/STM32CubeF4")

set (COMMON_SOURCES
        # LIST SOURCE FILES HERE
        "./src/main.c"
        "./src/control.c"
        "./src/movavg.c"
        "./src/cotask.c"
        "./src/leds.c"
        "./src/syscalls.c"
        "./src/sysconfig.c"
        "./src/can.c"
        )

set (COMMON_DEFINES
        # LIST COMPILER DEFINITIONS HERE
    )

set (COMMON_INCLUDES
        # LIST INCLUDE DIRECTORIES HERE
        "./src/inc/"
        "../cmsis_core/CMSIS/Core/Include/"
    )

if (MCU STREQUAL "F411")
    set (LINKER_SCRIPT  "${CMAKE_SOURCE_DIR}/STM32F411RETx_FLASH.ld")
    set (MCPU           "-mcpu=cortex-m4")
    set (MFPU           "-mfpu=fpv4-sp-d16")
    set (MFLOAT_ABI     "-mfloat-abi=hard")
    set (MCU_SOURCES
            "./src/stm32f4xx_it.c"
            "./src/system_stm32f4xx.c"
            "./startup/startup_stm32f411xe.s"
        )
    set (MCU_DEFINES
            STM32F411xE
            HSE_VALUE=25000000U
            # USE_INTERNAL_CLOCK
        )
    set (MCU_INCLUDES
            # "${STM32CUBE_DIR}/Drivers/CMSIS/Device/ST/STM32F4xx/Include/"
            "../cmsis-device-f4/Include/"
        )
elseif (MCU STREQUAL "F722")
    set (LINKER_SCRIPT  "${CMAKE_SOURCE_DIR}/STM32F722RETx_FLASH.ld")
    set (MCPU           "-mcpu=cortex-m7")
    set (MFPU           "-mfpu=fpv5-sp-d16")
    set (MFLOAT_ABI     "-mfloat-abi=hard")
    set (MCU_SOURCES
            "./src/stm32f7xx_it.c"
            "./src/system_stm32f7xx.c"
            "./startup/startup_stm32f722xx.s"
        )
    set (MCU_DEFINES
            STM32F722xx
            HSE_VALUE=25000000U   # só usado sem USE_INTERNAL_CLOCK; ajuste ao cristal da placa
            USE_INTERNAL_CLOCK    # placa F722 sem cristal: HSI + PLL
        )
    set (MCU_INCLUDES
            "../cmsis-device-f7/Include/"
        )
else ()
    message (FATAL_ERROR "MCU deve ser F411 ou F722 (atual: ${MCU})")
endif ()

message (STATUS "Target MCU: ${MCU}")

set (PROJECT_SOURCES  ${COMMON_SOURCES}  ${MCU_SOURCES})
set (PROJECT_DEFINES  ${COMMON_DEFINES}  ${MCU_DEFINES})
set (PROJECT_INCLUDES ${COMMON_INCLUDES} ${MCU_INCLUDES})

################## PROJECT SETUP ######################################
project(${PROJECT_NAME} C CXX ASM)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

#if (${PROJECT_TYPE} MATCHES ${PROJECT_TYPE_EXECUTABLE})
#elseif (${PROJECT_TYPE} MATCHES ${PROJECT_TYPE_STATIC_LIBRARY})
#  add_library(${PROJECT_NAME} ${PROJECT_SOURCES})
#endif()

add_compile_definitions (${PROJECT_DEFINES})
include_directories (${PROJECT_INCLUDES})
set (CMAKE_EXECUTABLE_SUFFIX ".elf")
set (CMAKE_STATIC_LIBRARY_SUFFIX ".a")
set (CMAKE_C_FLAGS "${MCPU} -std=c18 -O3 -ffast-math -fno-math-errno ${MFPU} ${MFLOAT_ABI} ${RUNTIME_LIBRARY} -mthumb -Wall -Wfatal-errors")
set (CMAKE_CXX_FLAGS "${MCPU} -O3 -ffast-math -fno-math-errno ${MFPU} ${MFLOAT_ABI} ${RUNTIME_LIBRARY} -mthumb -Wall -Wfatal-errors")
set (CMAKE_EXE_LINKER_FLAGS "-T${LINKER_SCRIPT} ${RUNTIME_LIBRARY_SYSCALLS} -Wl,-Map=${PROJECT_NAME}.map -Wl,--gc-sections -static -Wl,--start-group -lc -lm -Wl,--end-group")
set (CMAKE_ASM_FLAGS "${CMAKE_C_FLAGS} -x assembler-with-cpp")

# Define the output files' names
set(HEX_FILE ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.hex)
set(BIN_FILE ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.bin)

# Command to generate .hex file after building the target
add_custom_command(
  TARGET ${CMAKE_PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${HEX_FILE}
  COMMENT "Generating ${CMAKE_PROJECT_NAME}.hex file"
)

# Command to generate .bin file after building the target
add_custom_command(
  TARGET ${CMAKE_PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${BIN_FILE}
  COMMENT "Generating ${CMAKE_PROJECT_NAME}.bin file"
)

# Optional: Display the size of the project after building
add_custom_command(
  TARGET ${CMAKE_PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${CMAKE_PROJECT_NAME}>
  COMMENT "Displaying target size"
)