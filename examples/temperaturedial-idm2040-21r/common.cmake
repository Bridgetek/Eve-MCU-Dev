# Common CMake include file common to all builds of the example

# Set directories for example code, configuration, assets and snippets
set(EXAMPLE_COMMON "${CMAKE_CURRENT_SOURCE_DIR}/../common")
set(EXAMPLE_CONFIG "${EXAMPLE_COMMON}/config")
set(EXAMPLE_ASSETS "${EXAMPLE_COMMON}/assets")
set(EXAMPLE_IDM2040_21R "${EXAMPLE_COMMON}/idm2040-21r")
set(EXAMPLE_SNIPPETS "${CMAKE_CURRENT_SOURCE_DIR}/../../snippets")

# Create the example executable
add_executable(${EXAMPLE_PROJECT_NAME}
)

# Source files for example code library
add_library(eve_example
        ${EXAMPLE_COMMON}/eve_example.c
        ${EXAMPLE_ASSETS}/eve_assets.c
        ${EXAMPLE_ASSETS}/arc_gradient_rgb565.c
        ${EXAMPLE_ASSETS}/custom_font_l8.c
        ${EXAMPLE_IDM2040_21R}/idm2040_21r_input.c
        ${EXAMPLE_IDM2040_21R}/idm2040_21r_serial.c
        ${EXAMPLE_IDM2040_21R}/idm2040_21r_serial_async.c
)

# Snippet files to add to example code library
target_sources(eve_example PRIVATE
        ${EXAMPLE_SNIPPETS}/touch.c
        ${EXAMPLE_SNIPPETS}/maths/trig_furman.c
)

# Use the example-specific EVE configuration and definition headers
target_include_directories(eve_library BEFORE PUBLIC
        ${EXAMPLE_CONFIG}/
        ${EXAMPLE_COMMON}/
)

# Header files used for example code library
target_include_directories(eve_example BEFORE PUBLIC
        ${EXAMPLE_CONFIG}/ # Headers for EVE configuration
        ${EXAMPLE_COMMON}/ # Headers for example code
        ${EXAMPLE_ASSETS}/ # Headers for example assets
        ${EXAMPLE_IDM2040_21R}/ # Headers for IDM2040-21R peripheral support
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${API_DIRECTORY}/include # Headers for EVE library
        ${EXAMPLE_SNIPPETS}/ # Headers for snippets
)

# Ensure platform-specific application sources use the same EVE configuration
target_include_directories(${EXAMPLE_PROJECT_NAME} BEFORE PRIVATE
        ${EXAMPLE_CONFIG}/
        ${EXAMPLE_COMMON}/
)

# Example code library
target_link_libraries(eve_example)