# EVE-MCU-Dev Temperature Dial IDM2040-21R Example

[Back](../README.md)

## Temperature Dial IDM2040-21R Example

The `temperaturedial-idm2040-21r` example demonstrates a simple temperature control application designed for the [IDM2040-21R](https://brtchip.com/product/idm2040-21r/) module. The user interface combines in-built EVE graphics primitives with a custom RGB565 gradient bitmap and an L8 font to produce an interactive arc gauge and animated temperature readout.

**Note: This example is specifically designed for the IDM2040-21R and does not support any other EVE modules.**

The example utilises the `touch` and `trig_furman` snippets from the [snippets](../snippets) directory to perform drawing and provide application functionality. The `platform_time` snippet is used to provide timestamps for debug messages.

Support is included for the IDM2040-21R's integrated rotary dial and push-button, alongside touchscreen input. The desired temperature can be adjusted using either the touchscreen or the rotary dial and confirmed using the push-button. Once confirmed, the arc gauge and numerical readout animate towards the selected temperature.

Touchscreen input utilises the EVE INT# signal and the touch conversion complete interrupt to process touch input following completed touch sensing cycles. This reduces unnecessary SPI register reads whilst supporting continuous rotary tracking and reliable touch release detection.

Techniques demonstrated in the [colourpicker](../colourpicker) example are utilised to read colour values directly from the RGB565 gradient bitmap used to render the arc gauge. This allows the colour of the numerical temperature readout to dynamically reflect the corresponding colour of the arc gauge.

Static screen content is generated once and stored in `RAM_G` for reuse in subsequent display lists using the `CMD_APPEND` co-processor command. This reduces the number of commands required to render each screen update and improves rendering efficiency.

The example utilises both cores of the RP2040. Core 0 handles EVE communications, display rendering, user input and application logic, whilst Core 1 handles interrupt-driven UART and RS485 communications. Inter-core queues allow serial transmission and local echo verification to be performed independently of the graphical application.

The selected temperature is transmitted to an external device as an ASCII string when confirmed using the push-button. The current temperature is simulated within the example, allowing users to implement their own external temperature monitoring and control functionality as required.

## Screenshot

The following is a screenshot of the `temperaturedial-idm2040-21r` example:

![Temperature Dial IDM2040-21R Example](docs/temperaturedial-idm2040-21r.png)

## EVE API Support

Supported EVE APIs in this example:

| EVE API 1 | EVE API 2 | EVE API 3 | EVE API 4 | EVE API 5 |
| --- | --- | --- | --- | --- |
| Yes | No | No | No | No |

## Platform Support

This example supports the following platforms:

| Port Name | Port Directory | 
| --- | --- |  
| [Raspberry Pi Pico](pico/README.md) | [pico](pico/) | 

Platform specific build instructions and setup requirements are shown in the `README.md` file in the platform build directory.


## Platform Files

### `main.c`

The application starts up in the file `main.c` which provides initial MCU configuration and then calls `eve_example.c` where the remainder of the application will be carried out. 

The `main.c` code is platform specific. It must provide any functions that rely on a platform's operating system.

The example program in the common code is then called.

## Common Files and Folders

The `common` directory contains the example application and is organised into subdirectories for asset handling, IDM2040-21R peripheral support and EVE configuration.

- [`common/`](common/) - Main application source and header files.
- [`common/assets/`](common/assets/) - Converted image and font data stored in separate C source files, asset properties, and RAM_G
  allocation and loading routines.
- [`common/idm2040_21r/`](common/idm2040_21r/) - Module-specific rotary encoder, push-button, UART and RS485 communication support, including an asynchronous serial communication layer.
- [`common/config/`](common/config/) - Example-specific EVE configuration and definition headers.

The `common.cmake` file defines the source files and include directories for this structure, using `EXAMPLE_ASSETS`, `EXAMPLE_CONFIG` and `EXAMPLE_IDM2040_21R` for the additional subdirectories.

The separate `assets` directory at the example root contains the source image and font files and asset conversions.

## Files and Folders

| File/Folder | Description |
| --- | --- |
| [README.md](README.md) | This file |
| [common/eve_example.c](common/eve_example.c) | Example application source code, EVE interrupt-based touchscreen handling and user interface rendering routines |
| [common/eve_example.h](common/eve_example.h) | Example application header and required library includes |
| [common/assets/eve_assets.c](common/assets/eve_assets.c) | Asset properties, RAM_G allocation and asset loading routines |
| [common/assets/eve_assets.h](common/assets/eve_assets.h) | Asset structure definitions, declarations and asset loading function prototype |
| [common/assets/arc_gradient_rgb565.c](common/assets/arc_gradient_rgb565.c) | Converted RGB565 gradient bitmap data and size definition |
| [common/assets/custom_font_l8.c](common/assets/custom_font_l8.c) | Converted L8 font data and size definition |
| [common/idm2040_21r/idm2040_21r_input.c](common/idm2040_21r/idm2040_21r_input.c) | Rotary dial and push-button input handling routines |
| [common/idm2040_21r/idm2040_21r_input.h](common/idm2040_21r/idm2040_21r_input.h) | Input configuration, event definitions and function prototypes |
| [common/idm2040_21r/idm2040_21r_serial.c](common/idm2040_21r/idm2040_21r_serial.c) | Interrupt-driven UART and RS485 communication routines |
| [common/idm2040_21r/idm2040_21r_serial.h](common/idm2040_21r/idm2040_21r_serial.h) | Serial interface definitions, receive error flags and function prototypes |
| [common/idm2040_21r/idm2040_21r_serial_async.c](common/idm2040_21r/idm2040_21r_serial_async.c) | Core 1 serial communication processing and inter-core queue management |
| [common/idm2040_21r/idm2040_21r_serial_async.h](common/idm2040_21r/idm2040_21r_serial_async.h) | Asynchronous serial interface, communication event definitions and function prototypes |
| [common/config/EVE_config.h](common/config/EVE_config.h) | Custom EVE configuration header, including EVE interrupt flag management configuration |
| [common/config/EVE_defs.h](common/config/EVE_defs.h) | Custom EVE configuration definitions for the example |
| [snippets/touch.c](../snippets/touch.c) | Calibration and touch detection routines |
| [snippets/maths/trig_furman.c](../snippets/maths/trig_furman.c) | Trigonometric maths routines |
| [snippets/platform/calib_pico.c](../snippets/platform/calib_pico.c) | Pico-specific routines for storing and retrieving touchscreen calibration data |
| [snippets/platform/platform_time.c](../snippets/platform/platform_time.c) | Platform-independent timing routines |
| [common.cmake](common.cmake) | Common CMake build configuration |
| [pico](pico) | RP2040-specific build configuration and application entry point |
| [pico/CMakeLists.txt](pico/CMakeLists.txt) | RP2040-specific CMake build configuration and SDK dependencies |
| [assets](assets) | Directory containing the image and font asset conversions used in the example |
| [docs](docs) | Documentation support files |

### `common.cmake`

This file defines the common build configuration for the example, including
source files, header include directories, EVE configuration files and
required snippets.

### `pico/CMakeLists.txt`

This file provides the RP2040-specific build configuration for the example.
It initialises the Raspberry Pi Pico SDK, includes the common build
configuration, adds platform-specific source files and links the required
SDK and EVE libraries.

It also configures the application build definitions and generates the
output files required for programming the module.

### `eve_example.c`

In the function `eve_example` the basic format is as follows:

```c
void eve_example(void)
{
    // Initialise the display
    EVE_DEBUG_PRINTF("[%lu ms] Initialising display...\n", GET_TIME());
    if (EVE_Init() != 0)
    {
        EVE_DEBUG_ERROR("ERROR: EVE_Init() failed.\n");
        return;
    }

    // Calibrate the display
    EVE_DEBUG_PRINTF("[%lu ms] Calibrating display...\n", GET_TIME());
    if (eve_calibrate() != 0)
    {
        EVE_DEBUG_ERROR("ERROR: eve_calibrate() failed.\n");
        return;
    }

    // Load the display assets and allocate the static screen location
    EVE_DEBUG_PRINTF("[%lu ms] Loading example assets into RAM_G...\n", GET_TIME());
    static_screen_location = eve_load_assets(0);

    // Initialise the rotary encoder and push-button
    EVE_DEBUG_PRINTF("[%lu ms] Initialising IDM2040-21R inputs...\n", GET_TIME());
    if (!idm2040_21r_input_init())
    {
        EVE_DEBUG_ERROR("ERROR: IDM2040-21R input initialisation failed.\n");
        return;
    }

    // Launch Core 1 and initialise the UART and RS485 serial interfaces
    EVE_DEBUG_PRINTF("[%lu ms] Initialising IDM2040-21R serial interfaces on Core 1...\n", GET_TIME());
    if (!idm2040_21r_serial_async_init(uart_baud, rs485_baud))
    {
        EVE_DEBUG_ERROR("ERROR: IDM2040-21R serial initialisation failed.\n");
        return;
    }

    // Start example code
    EVE_DEBUG_PRINTF("[%lu ms] Starting demo:\n", GET_TIME());
    eve_display();
}
```
The call to `EVE_Init()` sets up the EVE environment on the platform. This initialises SPI communications with the EVE device and configures the device ready to receive commands from the host.

Next, the function `eve_calibrate()` is called to configure the touchscreen calibration, displaying the three-point calibration screen where required (see `touch.c`).

The `eve_load_assets()` function is then called to load the RGB565 gradient bitmap and L8 bitmap font into EVE RAM_G. The function also returns the next available RAM_G address, which is used to store the static screen display list content.

The `idm2040_21r_input_init()` function configures the GPIO pins and interrupts required to support the IDM2040-21R's integrated rotary dial and push-button.

The `idm2040_21r_serial_async_init()` function then initialises the inter-core communication queues and launches Core 1. Core 1 configures the UART and RS485 serial interfaces using the specified baud rates and reports the initialisation result to Core 0. Touchscreen calibration is completed before Core 1 is launched, as the calibration storage routines may perform flash erase and programming operations.

Once the preceding steps are complete, the `eve_display()` function generates the static screen content via `generate_static_screen_contents()`, renders the initial screen and configures the EVE touch interrupts using `touch_interrupt_init()` before entering the main application loop on Core 0.

Each iteration of the main application loop performs the following operations:

- `check_touch_input()` - Processes touch conversion complete interrupts, detects pen-down and pen-up events, and updates the set temperature using the rotary arc tracker.
- `check_encoder_button_input()` - Processes rotary encoder movement and push-button events, updating or confirming the set temperature.
- `send_set_temperature()` - Queues the selected temperature for serial transmission when confirmed by releasing the push-button.
- `process_serial_events()` - Processes serial communication events received from Core 1, including transmission results and receive errors.
- `animate_arc_fill()` - Animates the arc fill towards the current temperature.
- `update_temperature_readout()` - Updates the scrolling temperature readout according to the selected display mode.
- `render_screen_update()` - Generates and renders a new display list when a screen update is required.

All application processing and EVE communications are performed on Core 0. Serial transmission, interrupt-driven reception, RS485 transceiver direction control and local echo verification are handled by Core 1, allowing the main application loop to continue without waiting for serial operations to complete.

Throughout the initialisation process, debug messages are generated using the macros provided by `EVE_debug.h`, with timestamps obtained using the `platform_time` snippet.

#### Touchscreen Input

The example utilises the active-low EVE INT# signal and the `EVE_INT_CONVCOMPLETE` interrupt to process touchscreen input on Core 0. Interrupt flag management is enabled through `EVE_MANAGE_INTERRUPTS` in `EVE_config.h`, independently of the `EVE_COPRO_INT` method.

The `touch_interrupt_init()` function configures and enables touch conversion complete interrupts after the initial screen has been rendered.

The `check_touch_input()` function handles interrupt detection, pen-down and pen-up events, and rotary tracking using:

- `EVE_LIB_Int()` - Checks the INT# signal.
- `EVE_LIB_GetInterrupt()` - Retrieves and clears the conversion complete interrupt flag.
- `REG_TOUCH_SCREEN_XY` - Determines whether physical contact is present.
- `REG_TOUCH_TAG` - Identifies the touched region.
- `REG_TRACKER` - Provides the rotary tracker angle.

Physical contact is checked independently of the touch tag to ensure correct pen-up detection, accounting for the asynchronous operation of touch sensing and tag lookup.

Rotary tracking requires the initial touch to occur within the arc touch region. Temperature adjustment is performed whilst contact remains within this region and the tracker angle is within the permitted arc range.

Touch registers are only read following a conversion complete interrupt, avoiding continuous polling and reducing unnecessary SPI transactions.

### `eve_assets.c`

This file provides routines for defining the properties of the image and font assets used in the example, allocating bitmap handles and loading the asset data into EVE RAM_G.

The converted RGB565 gradient bitmap and L8 font data are stored in separate C source files, alongside their respective size definitions. The asset data and sizes are accessed through external declarations in `eve_assets.c`, removing the requirement for individual asset header files.

The `eve_load_assets()` function manages the RAM_G allocation and loads the image and font assets required by the example.

The function returns the next available RAM_G address for subsequent memory allocations. In this example, this address is used to store the static screen content.

### `idm2040_21r_input.c`

This file provides routines for configuring and reading the IDM2040-21R's integrated rotary dial and push-button. GPIO interrupts on Core 0 are used to detect input state changes, with quadrature decoding for the rotary encoder and software debouncing for the push-button.

The following functions are provided for use within the application:

- `idm2040_21r_input_init()` - Initialises the rotary encoder and push-button GPIO pins and interrupts.
- `encoder_read()` - Retrieves and clears the accumulated rotary encoder movement.
- `button_read()` - Retrieves debounced push-button press and release events.

In this example, the rotary encoder is used to adjust the set temperature, whilst the push-button is used to confirm the selected temperature.

### `idm2040_21r_serial.c`

This file provides routines for configuring and communicating via the UART and RS485 interfaces available on the IDM2040-21R module. Interrupt-driven reception and independent receive buffers are implemented for both interfaces, allowing data to be received whilst the main application is running.

The RS485 implementation also manages the transceiver direction control and verifies the local echo of transmitted data.

In this example, the serial interfaces are initialised and accessed exclusively from Core 1. The UART receive interrupts are also handled on Core 1, whilst the EVE communications and GPIO input interrupts remain on Core 0.

The following functions are provided for use by the asynchronous serial communication layer:

- `idm2040_21r_serial_init()` - Initialises both serial interfaces using the specified baud rates and configures the receive interrupts.
- `serial_read()` - Performs a non-blocking read of available data from the selected interface's receive buffer, returning the number of bytes read.
- `serial_write()` - Performs a blocking transmission of data via the selected interface, returning the success or failure of the operation. For RS485, this also includes verification of the transmitted data against the local echo.
- `serial_get_rx_errors()` - Retrieves and clears accumulated receive error flags, including receive buffer overflows and UART reception errors.
- `serial_get_tx_errors()` - Retrieves the error flags associated with the most recent transmission attempt, including invalid parameters, pending RS485 receive data and local echo verification failures.

The `IDM2040_21R_UART` and `IDM2040_21R_RS485` enumeration values are used to select the required interface when calling the read, write and error reporting functions.

The serial communication routines can be used independently of the asynchronous serial communication layer in single-core applications. The asynchronous layer provided by `idm2040_21r_serial_async.c` and `idm2040_21r_serial_async.h` is optional and is utilised in this example to demonstrate the benefits of separating serial communications from EVE rendering and application processing using both cores of the RP2040.

### `idm2040_21r_serial_async.c`

This file provides the asynchronous serial communication layer used to separate the main application running on Core 0 from the UART and RS485 communication processing running on Core 1. Multicore-safe queues provided by the Pico SDK are used to transfer transmission requests and serial communication events between the two cores.

Core 0 handles the EVE communications, display rendering, rotary encoder and push-button inputs, EVE interrupt-based touchscreen input and application temperature management. Core 1 handles serial transmission, interrupt-driven reception, RS485 transceiver direction control, local echo verification and serial error reporting.

The following functions are provided for use within the main application:

- `idm2040_21r_serial_async_init()` - Initialises the inter-core queues, launches Core 1 and waits for the serial interface initialisation result.
- `serial_async_write()` - Queues a transmission request for the selected serial interface without waiting for the transmission to complete.
- `serial_async_get_event()` - Performs a non-blocking read of available serial communication events, including transmission results, received data and receive errors.

Transmission requests and communication events can contain up to 256 bytes of data, as defined by `SERIAL_ASYNC_DATA_SIZE` in `idm2040_21r_serial_async.h`. This matches the maximum RS485 transmission length supported by the underlying serial driver. The transmission request queue supports eight entries and the communication event queue supports 32 entries.

A successful call to `serial_async_write()` indicates that the transmission request has been queued, rather than that the data has been transmitted. The transmission result is returned to Core 0 through the communication event queue. If the transmission request queue is full, the new request is rejected. If the communication event queue is full, Core 1 defers processing new transmission requests and forwarding received data and errors until space becomes available.

In this example, the `send_set_temperature()` function uses `serial_async_write()` to queue the selected temperature as an ASCII string, terminated with a carriage return and line feed (`\r\n`), when the user confirms their selection by releasing the push-button. This allows the transmitted temperature to be displayed directly using a serial terminal application such as PuTTY.

The serial interface used by the example can be selected by modifying the `serial_port` constant in `eve_example.c`. Both interfaces are configured to operate at 9600 baud by default, using 8 data bits, no parity, one stop bit and no flow control. The baud rates can be adjusted using the `uart_baud` and `rs485_baud` constants.

The `process_serial_events()` function processes transmission results and receive errors on Core 0. Transmission completion events include the transmission result and any associated TX error flags, allowing the main application to identify the cause of a transmission failure. Both transmission and receive errors are reported through timestamped debug messages.

Received data is not used by the current application, but the receive event handling provides a means for users to extend the example with bidirectional communication as required.

The asynchronous serial communication layer utilises the `pico_multicore` and `pico_util` libraries provided by the Pico SDK.

### `touch.c`

This snippet is used to display the touchscreen calibration screen and prompt the user to touch the screen at the required positions to generate an accurate transformation matrix. This matrix is used to translate raw touch inputs into precise screen coordinates.

The platform-specific calibration storage functions provided by `calib_pico.c` are used to store and retrieve the touchscreen calibration settings.

### `calib_pico.c`

This snippet provides Pico-specific functions for storing and retrieving touchscreen calibration data in non-volatile flash memory. It is used in conjunction with the `touch.c` snippet to retain calibration settings between power cycles, removing the need for the user to calibrate the touchscreen each time the example is started.

### `trig_furman.c`

This snippet provides functions to perform trigonometry using angles in furmans rather than degrees or radians. Furman angles are an implementation of angles using only integer values to enable demos to run on hardware which does not support floating point values. Refer to the BridgeTek Programming Guides for the EVE device for a full explanation of this method. Macros are provided to turn degrees into furmans and vice versa, and to turn a radius and degrees/furmans into components for X and Y vector.

### `platform_time.c`

This snippet provides a platform-independent interface for obtaining the elapsed time in milliseconds using the `platform_get_time()` function. Platform-specific implementations allow the same application code to be used across different host platforms without requiring changes to the timing routines.

In this example, the function is used to provide timestamps for debug messages, allowing users to monitor the initialisation sequence and application events.