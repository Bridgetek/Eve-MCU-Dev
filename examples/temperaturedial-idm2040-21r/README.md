# EVE-MCU-Dev Temperature Dial IDM2040-21R Example

[Back](../README.md)

## Temperature Dial IDM2040-21R Example

The `temperaturedial-idm2040-21r` example demonstrates a simple temperature control application designed for the [IDM2040-21R](https://brtchip.com/product/idm2040-21r/) module. The user interface combines in-built EVE graphics primitives with a custom RGB565 gradient bitmap and an L8 font to produce an interactive arc gauge and animated temperature readout.

> **Note: This example is specifically designed for the IDM2040-21R and does not support any other EVE modules.**

The example utilises the `touch` and `trig_furman` snippets from the [snippets](../snippets) directory to perform drawing and provide application functionality. The `platform_time` snippet is used to provide timestamps for debug messages and limit the frequency of display frame counter reads.

Support is included for the IDM2040-21R's integrated rotary dial and push-button, alongside touchscreen input. The desired temperature can be adjusted using either the touchscreen or the rotary dial and confirmed using the push-button. The arc indicator represents the selected set temperature, whilst the arc fill represents the current temperature. A separate set point label displays the last confirmed set temperature. The numerical readout scrolls towards the selected set temperature during adjustment and displays it in green whilst the push-button is pressed. Releasing the push-button confirms the selection, updates the set point value, sets the simulated current temperature to the confirmed value and animates the arc fill towards it. If the selection is not confirmed within three seconds of inactivity, the numerical readout returns to displaying the current temperature. The timeout is suspended whilst a touch initiated on the arc is maintained or the push-button is held. The selected set temperature and its arc indicator are retained when the timeout expires, whilst the confirmed set point remains unchanged.

Touchscreen input utilises the EVE INT# signal and the touch conversion complete interrupt to process touch input following completed touch sensing cycles. This reduces unnecessary SPI register reads whilst supporting continuous rotary tracking and reliable touch release detection.

Techniques demonstrated in the [colourpicker](../colourpicker) example are utilised to read colour values directly from the RGB565 gradient bitmap used to render the arc gauge. This allows the colour of the numerical temperature readout to dynamically reflect the corresponding colour of the arc gauge.

Static screen content is generated once and stored in `RAM_G` for reuse in subsequent display lists using the `CMD_APPEND` co-processor command. The scrolling temperature readout uses the `MACRO` display list instruction and the `REG_MACRO_0` and `REG_MACRO_1` registers to update the positions of adjacent numerical values without regenerating the display list for every scroll step.

The application is organised to update the screen only when required by touchscreen, rotary encoder or push-button input, or whilst an animation is in progress. SPI transactions with EVE are minimised wherever possible by reusing static display list content, updating macro registers instead of regenerating the display list where appropriate, and avoiding unnecessary register reads. Full screen renders use the frame synchronisation provided by `CMD_SWAP`, whilst the display frame counter (`REG_FRAMES`) is used to prevent the standalone readout animation from progressing too quickly.

The example utilises both cores of the RP2040. Core 0 handles EVE communications, display rendering, user input and application logic, whilst Core 1 handles interrupt-driven UART and RS485 communications. Inter-core queues allow serial transmission and local echo verification to be performed independently of the graphical application.

The confirmed set temperature is transmitted to an external device as an ASCII string when the push-button is released. The current temperature is simulated within the example, allowing users to implement their own external temperature monitoring and control functionality as required.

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
- [`common/idm2040-21r/`](common/idm2040-21r/) - Module-specific rotary encoder, push-button, UART and RS485 communication support, including an asynchronous serial communication layer.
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
| [common/idm2040-21r/idm2040_21r_input.c](common/idm2040-21r/idm2040_21r_input.c) | Rotary dial and push-button input handling routines |
| [common/idm2040-21r/idm2040_21r_input.h](common/idm2040-21r/idm2040_21r_input.h) | Input configuration, event definitions and function prototypes |
| [common/idm2040-21r/idm2040_21r_serial.c](common/idm2040-21r/idm2040_21r_serial.c) | Interrupt-driven UART and RS485 communication routines |
| [common/idm2040-21r/idm2040_21r_serial.h](common/idm2040-21r/idm2040_21r_serial.h) | Serial interface definitions, receive error flags and function prototypes |
| [common/idm2040-21r/idm2040_21r_serial_async.c](common/idm2040-21r/idm2040_21r_serial_async.c) | Core 1 serial communication processing and inter-core queue management |
| [common/idm2040-21r/idm2040_21r_serial_async.h](common/idm2040-21r/idm2040_21r_serial_async.h) | Asynchronous serial interface, communication event definitions and function prototypes |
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

#### Debug Output

Debug output is controlled by the `EVE_DEBUG_LEVEL` compile definition in `pico/CMakeLists.txt`, which is set to 0 by default:

```cmake
add_compile_definitions(EVE_DEBUG_LEVEL=0)
```

The debug macros provided by `EVE_debug.h` support the following levels:

| Debug level | Output |
| --- | --- |
| `0` | Error messages only (`EVE_DEBUG_ERROR`). |
| `1` | Error and standard debug messages (`EVE_DEBUG_PRINTF`). |
| `2` or higher | Error, standard debug and verbose informational messages (`EVE_DEBUG_INFO`). |

When `EVE_DEBUG_LEVEL` is set to 0, standard debug and verbose informational messages are mapped to `((void)0)` by `EVE_debug.h`, eliminating their associated processing and output overhead.

When set to 1 or higher, the example waits for a serial terminal to open the USB Virtual COM port before proceeding with application initialisation. Setting the debug level to 0 allows the example to start immediately without requiring a terminal connection.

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

    // Start the application loop
    EVE_DEBUG_PRINTF("[%lu ms] Starting demo:\n", GET_TIME());
    eve_display();
}
```
The call to `EVE_Init()` sets up the EVE environment on the platform. This initialises SPI communications with the EVE device and configures the device ready to receive commands from the host.

Next, the function `eve_calibrate()` is called to configure the touchscreen calibration, displaying the three-point calibration screen where required (see `touch.c`).

The `idm2040_21r_input_init()` function configures the GPIO pins and interrupts required to support the IDM2040-21R's integrated rotary dial and push-button.

The `idm2040_21r_serial_async_init()` function then initialises the inter-core communication queues and launches Core 1. Core 1 configures the UART and RS485 serial interfaces using the specified baud rates and reports the initialisation result to Core 0. Touchscreen calibration is completed before Core 1 is launched, as the calibration storage routines may perform flash erase and programming operations.

Once the hardware initialisation steps are complete, the `eve_display()` function calls `eve_load_assets(0)` to load the RGB565 gradient bitmap and L8 bitmap font into EVE RAM_G. The returned address identifies the next available RAM_G location for the static screen content.

The function then generates the static screen content via `generate_static_screen_contents()` and initialises the arc fill and readout positions from the current temperature. The initial graphical state is reported through a debug message. The first screen is rendered explicitly using `render_screen_update()` before enabling EVE touch interrupts using `touch_interrupt_init()`. The initial display frame counter and polling timestamp are then recorded before entering the main application loop on Core 0. The render flags are initially false.

Each iteration of the main application loop performs the following operations:

- `check_touch_input()` - Processes touch conversion complete interrupts, detects pen-down and pen-up events, updates the set temperature using the rotary arc tracker and restarts the set temperature timeout when an arc touch is released.
- `check_encoder_button_input()` - Processes rotary encoder movement and push-button events, updating the selected temperature or confirming the set point and updating the simulated current temperature.
- `send_set_temperature()` - Queues the confirmed set temperature for serial transmission when the push-button is released.
- `process_serial_events()` - Processes serial communication events received from Core 1, including transmission results and receive errors.
- `check_set_temperature_timeout()` - Checks for inactivity following set temperature adjustment and returns the numerical readout to displaying the current temperature if the timeout expires without push-button confirmation.
- `animate_arc_fill()` - Advances the arc fill towards the current temperature.
- `readout_animation_active()` - Determines whether the numerical readout requires further scrolling to reach the target temperature.
- `update_temperature_readout()` - Advances the scrolling temperature readout towards the target temperature according to the selected display mode.
- `render_screen_update()` - Generates and renders a new display list, including the arc indicator, current temperature fill, confirmed set point value and scrolling temperature readout, when a full screen update is required.
- `update_readout_macros()` - Updates the positions of the two consecutive temperature values used in the scrolling readout, writing a `VERTEX2F` instruction to each macro register when the scroll position changes and a full screen update is not required.

All application processing and EVE communications are performed on Core 0. Serial transmission, interrupt-driven reception, RS485 transceiver direction control and local echo verification are handled by Core 1, allowing the main application loop to continue without waiting for serial operations to complete.

Throughout the initialisation process, debug messages are generated using the macros provided by `EVE_debug.h`, with timestamps obtained using the `platform_time` snippet.

#### Touchscreen Input

The example utilises the active-low EVE INT# signal and the `EVE_INT_CONVCOMPLETE` interrupt to process touchscreen input on Core 0. Interrupt flag management is enabled through `EVE_MANAGE_INTERRUPTS` in `EVE_config.h`, independently of the `EVE_COPRO_INT` method.

The initial screen render establishes the touch tags and rotary tracker before `touch_interrupt_init()` configures and enables touch conversion complete interrupts. This ensures that the application screen is available before touchscreen input is processed.

The `check_touch_input()` function handles interrupt detection, pen-down and pen-up events, and rotary tracking using:

- `EVE_LIB_Int()` - Checks the INT# signal.
- `EVE_LIB_GetInterrupt()` - Retrieves and clears the conversion complete interrupt flag.
- `REG_TOUCH_SCREEN_XY` - Determines whether physical contact is present.
- `REG_TOUCH_TAG` - Identifies the touched region.
- `REG_TRACKER` - Provides the rotary tracker angle.

EVE determines the touch tag by looking up the current touch coordinates in the screen's tag buffer. As this lookup takes a full display frame and touch coordinates are updated continuously, `REG_TOUCH_SCREEN_XY` and `REG_TOUCH_TAG` may not be synchronised. Physical contact is therefore determined independently of the touch tag. The tag is forced to zero when contact is released, and a zero tag whilst contact is maintained is ignored to prevent false pen-up events.

Rotary tracking requires the initial touch to occur within the arc touch region. Temperature adjustment is performed whilst contact remains within this region and the tracker angle is within the permitted arc range. The set temperature inactivity timeout is suspended whilst a touch initiated on the arc is maintained, even if the selected temperature is no longer changing or contact moves outside the arc touch region. Releasing the touch restarts the timeout using the retained pen-down tag, ensuring that the full timeout period is available for push-button confirmation.

Touch registers are only read following a conversion complete interrupt, avoiding continuous polling and reducing unnecessary SPI transactions. A `Touch interrupt detected.` debug message is issued when the application processes a conversion complete interrupt.

#### Arc Gauge and Temperature Readout

The `arc_point_gauge()` function uses stencil masks and destination-alpha blending to draw the active and inactive sections of the arc, rounded endpoints and a set temperature indicator with a shadow. A single scaled RGB565 gradient bitmap is applied to the resulting alpha mask, with reduced opacity in the inactive section.

The arc covers 60 to 300 degrees and represents temperatures from 0 to 30°C by default. The range is configurable using `temperature_min` and `temperature_max`, provided the minimum is less than the maximum and both are within the supported numerical readout range of 0 to 99. Negative temperatures and values containing three or more digits would require modifications to the numerical readout implementation. The arc fill follows the simulated current temperature independently of the selected set temperature indicator. The application maintains three temperature values: `temperature_set` represents the selected temperature and determines the arc indicator position, `temperature_confirmed` represents the last confirmed set point, and `temperature_current` represents the simulated current temperature and determines the arc fill target.

The numerical readout uses the custom L8 bitmap font. Its colour is sampled from the gradient bitmap at the selected set temperature indicator during adjustment, or at the current temperature fill endpoint when displaying the current temperature. The readout is displayed in green whilst the push-button is pressed. A separate set point label positioned below the push-button instruction displays the last confirmed set temperature using EVE ROM font 27. The value is updated only when the selection is confirmed by releasing the push-button and remains visible independently of the main numerical readout.

#### Set Temperature Timeout

The `check_set_temperature_timeout()` function returns the numerical readout to displaying the current temperature if the selected set temperature has not been confirmed using the push-button following a period of inactivity.

The timeout period is defined by `set_temperature_timeout_ms` (3000 ms by default). The timestamp of the most recent interaction is maintained in `last_set_temperature_activity`. It is updated by `update_set_temperature()` when the rotary encoder is moved or the selected set temperature changes through touchscreen input, and by `check_touch_input()` when an arc touch is released.

The timeout is suspended whilst the push-button is pressed or a touch initiated on the arc is maintained. Releasing an arc touch restarts the timeout, irrespective of whether the touch remains within the arc region at the point of release.

The `show_set_temperature` flag determines whether the timeout is applicable. When the timeout expires, this flag is cleared and a full screen render is requested to restore the current temperature readout and its corresponding gradient colour. The selected set temperature and its arc indicator are retained, whilst the confirmed set point remains unchanged. This allows the previous selection to be confirmed after the timeout has expired. No serial transmission is initiated.

The timeout is checked independently of the display frame rate using millisecond timestamps obtained through the `GET_TIME()` macro. The timeout check itself requires no additional EVE register reads, SPI transactions or hardware timers.

#### Display List and Scrolling Optimisation

The example uses two techniques to minimise SPI traffic during graphical updates:

- **Static display list reuse:** `generate_static_screen_contents()` generates the background gradient, readout shadow, labels, font configuration and touch tracking region once. The generated display list is copied from `RAM_DL` into `RAM_G` using `CMD_MEMCPY`, and subsequently reused with `CMD_APPEND`.
- **Macro-based scrolling:** `add_temperature_readout()` draws two adjacent numerical values within a scissor region. Each digit within a value uses a `MACRO` instruction referencing a `VERTEX2F` instruction held in `REG_MACRO_0` or `REG_MACRO_1`. Even temperature values use `REG_MACRO_0`, whilst odd temperature values use `REG_MACRO_1`. This ensures that a temperature shared by consecutive numerical pairs retains its macro register assignment when the display list is regenerated, helping to maintain visual continuity during scrolling.

The `get_readout_lower_temperature()` function selects the lower of the two consecutive temperatures included in the display list. When a number is centred and scrolling towards a lower temperature, the preceding pair is selected so the incoming number is available. At the maximum temperature, the final valid pair is retained.

The `add_readout_number()` function supports legacy EVE font conversions, obtaining individual character widths from the ASCII-indexed width table contained within the first 128 bytes of the font metrics block. The font asset properties provide direct access to the original converted font data stored in the RP2040's flash memory, allowing character widths to be retrieved without additional SPI transactions with EVE. The combined character width is used to calculate the horizontal offset applied through bitmap transforms, ensuring each numerical value is centred independently, including transitions between single-digit and double-digit values (e.g. 9 to 10). The tens digit is omitted for values below 10. The two consecutive values scroll together within the clipped readout area. 

The `PIX_PRECISION` (16) and `BITMAP_TRANSFORM_PRECISION` (256) constants represent the fixed-point precision used for vertex coordinates and bitmap transforms respectively. These are also used when scaling the arc gradient and calculating the corresponding colour sample location.

The `update_readout_macros()` function encodes the new positions using `EVE_ENC_VERTEX2F` and writes them directly to the two macro registers. A new display list is required when the scroll moves outside the currently rendered numerical pair, or when other graphical elements (such as the arc fill, set temperature indicator or readout colour) change. Reaching either endpoint of the active pair does not in itself require another full render. During a full render, the macro registers are updated before the new display list is generated and swapped. The consistent even and odd macro assignments help maintain continuity whilst the active display list changes.

#### Animation Timing

The arc fill animation is advanced in the main loop, requesting a full screen render when its value changes. When a full render is required, the numerical readout is also advanced, utilising the frame synchronisation provided by `CMD_SWAP`. This avoids reading `REG_FRAMES`, which is otherwise used to regulate the rate of macro register updates and prevent the scrolling animation from progressing too quickly.

Unlike full display list renders, direct macro register writes do not wait for a display frame boundary. To prevent standalone readout scrolling from running at the unrestricted speed of the main loop, `readout_animation_active()` checks whether the readout has reached its target scroll position using application state on Core 0, without accessing EVE. If no full render is pending and further scrolling is required, the frame counter is polled at intervals of at least 8 ms (`frame_poll_interval_ms`), and the readout advances only when a different frame is detected. The interval limits polling frequency rather than directly controlling scrolling speed.

Rendering requests are processed independently of the frame counter check, with a full render taking priority over a macro-only update. This avoids unnecessary SPI register reads during idle periods, arc fill animation and input-driven full screen updates.

The arc fill advances in steps defined by `arc_fill_step` (256 by default). The vertical spacing between consecutive numbers is the font height plus `readout_gap` (24 pixels by default). During set temperature adjustment, the scrolling step is calculated from the remaining distance divided by `readout_speed_divisor` (24 by default), bounded by a minimum step derived from the arc fill step and a maximum of half the numerical spacing. Increasing the divisor slows scrolling where these limits permit. The current temperature readout follows the arc fill animation, whilst pressing the push-button displays the set temperature immediately without scrolling. When the set temperature inactivity timeout expires, the numerical readout returns directly to the temperature represented by the current arc fill. If the arc fill is still animating towards the current temperature, the numerical readout continues to follow this animation.

During rapid rotary encoder or touch adjustments, set temperature changes request full display list updates to refresh the arc indicator and readout colour. These updates are processed without waiting for a separate frame counter check, improving responsiveness but potentially increasing the number of full renders. Further full renders may occur after the input stops whilst the readout scrolls through successive numerical pairs. Macro-only updates do not generate a `Screen rendered.` debug message. Instead, a `Scrolling readout vertices updated.` message is issued, allowing full display list renders and standalone macro register updates to be distinguished in the debug output.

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

> **Note:** Rotary encoder and push-button debug messages are issued on Core 0, alongside the main application and rendering debug messages.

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

In this example, the `send_set_temperature()` function uses `serial_async_write()` to queue the confirmed set temperature as an ASCII string, terminated with a carriage return and line feed (`\r\n`), when the user confirms their selection by releasing the push-button. This allows the transmitted temperature to be displayed directly using a serial terminal application such as PuTTY.

The serial interface used by the example can be selected by modifying the `serial_port` constant in `eve_example.c`, which selects RS485 by default. Both interfaces are configured to operate at 9600 baud by default, using 8 data bits, no parity, one stop bit and no flow control. The baud rates can be adjusted using the `uart_baud` and `rs485_baud` constants.

The `process_serial_events()` function processes up to eight serial events per main loop iteration on Core 0, including transmission results and receive errors. This limits the time spent processing queued events before returning to input handling and graphical updates. Transmission completion events include the transmission result and any associated TX error flags, allowing the main application to identify the cause of a transmission failure. Both transmission and receive errors are reported through timestamped debug messages.

Received data is not used by the current application, but the receive event handling provides a means for users to extend the example with bidirectional communication as required.

The asynchronous serial communication layer utilises the `pico_multicore` and `pico_util` libraries provided by the Pico SDK.

> **Note:** Serial communication processing is performed on Core 1, whilst serial communication events are processed and their associated debug messages are issued on Core 0.

### `touch.c`

This snippet is used to display the touchscreen calibration screen and prompt the user to touch the screen at the required positions to generate an accurate transformation matrix. This matrix is used to translate raw touch inputs into precise screen coordinates.

The platform-specific calibration storage functions provided by `calib_pico.c` are used to store and retrieve the touchscreen calibration settings.

### `calib_pico.c`

This snippet provides Pico-specific functions for storing and retrieving touchscreen calibration data in non-volatile flash memory. It is used in conjunction with the `touch.c` snippet to retain calibration settings between power cycles, removing the need for the user to calibrate the touchscreen each time the example is started.

### `trig_furman.c`

This snippet provides functions to perform trigonometry using angles in furmans rather than degrees or radians. Furman angles are an implementation of angles using only integer values to enable demos to run on hardware which does not support floating point values. Refer to the BridgeTek Programming Guides for the EVE device for a full explanation of this method. Macros are provided to turn degrees into furmans and vice versa, and to turn a radius and degrees/furmans into components for X and Y vector.

### `platform_time.c`

This snippet provides a platform-independent interface for obtaining the elapsed time in milliseconds using the `platform_get_time()` function. Platform-specific implementations allow the same application code to be used across different host platforms without requiring changes to the timing routines.

In this example, the function is used to provide timestamps for debug messages, monitor the inactivity period following set temperature adjustment and limit the frequency of `REG_FRAMES` reads during standalone numerical readout scrolling. This allows application timing and animation synchronisation to be managed without introducing additional hardware timers or unnecessary SPI transactions.
