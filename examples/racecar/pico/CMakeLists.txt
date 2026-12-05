# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

# Allow the SDK path to be supplied as an environment variable
if(NOT PICO_SDK_PATH AND DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()

# Validate the SDK path
if(NOT EXISTS "${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
    message(FATAL_ERROR "Invalid PICO_SDK_PATH: ${PICO_SDK_PATH}")
endif()

# Set the board type for the Raspberry Pi Pico SDK:
# - use "pico" or "pico2" depending on the board
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include("${PICO_SDK_PATH}/external/pico_sdk_import.cmake")

include(../../examples.cmake)

project(${EXAMPLE_PROJECT_NAME} C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Include the common CMake recipie for this example:
include(../common.cmake)

# Platform specific snippets add to example
target_sources(eve_example PRIVATE
        ${EXAMPLE_SNIPPETS}/platform/platform_time.c
)

# Add extra link libraries for Raspberry Pi Pico SDK
target_link_libraries(eve_example 
        pico_time # For supplying millisecond counter
        hardware_flash # For non-volatile storage
        hardware_sync # For non-volatile storage
        )

# Include any port CMake additions for this example:
include(../../../ports/eve_arch_rpi/pico.cmake)

# Add platform specific build files:
target_sources(${EXAMPLE_PROJECT_NAME} PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/main/main.c
        )

# Enable debug logging output to stdio:
# On pico SDK enabling EVE_DEBUG_LEVEL and setting it to 1 or higher
# will require that a terminal is connected to the Virtual COM port 
# on the device before the program starts running.
add_compile_definitions(EVE_DEBUG_LEVEL=0)

# Trig tables are used instead of maths functions
add_compile_definitions(USE_TRIG_TABLE)

# Turn on profiling of co-processor lists
add_compile_definitions(EVE_COPROC_PROFILE)

# The pico port can only use the EVE Flash for storage of assets
# Comment out this line to set the method in common/eve_example.h
add_compile_definitions(ASSETS=USE_FLASH)

# Default name is the project name, version 0.1
pico_set_program_name(${EXAMPLE_PROJECT_NAME} "racecar")
pico_set_program_version(${EXAMPLE_PROJECT_NAME} "0.1")

# Build Final Executable:
target_link_libraries(${EXAMPLE_PROJECT_NAME}
        eve_example # Depends on example code library
        eve_library # Depends on EVE library
        pico_stdlib # For standard library
        )

# Add the standard include files to the build
target_include_directories(${EXAMPLE_PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

pico_add_extra_outputs(${EXAMPLE_PROJECT_NAME})

add_custom_command(TARGET ${EXAMPLE_PROJECT_NAME}
    POST_BUILD
    COMMAND arm-none-eabi-size --format=berkeley ${EXAMPLE_PROJECT_NAME}.elf
    VERBATIM
)
