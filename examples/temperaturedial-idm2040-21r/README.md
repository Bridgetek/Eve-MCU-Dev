# EVE-MCU-Dev Temperature Dial IDM2040-21R Example

[Back](../README.md)

## Temperature Dial IDM2040-21R Example

The `temperaturedial-idm2040-21r` example demonstrates a temperature control application for the [IDM2040-21R](https://brtchip.com/product/idm2040-21r/). It combines EVE graphics primitives, a custom RGB565 gradient bitmap and an L8 font to create an interactive arc gauge and animated readout.

> **Note: This example is specifically designed for the IDM2040-21R and does not support any other EVE modules.**

The `touch` and `trig_furman` [snippets](../snippets) support touchscreen input and drawing. The `platform_time` snippet provides debug timestamps and limits display frame counter polling.

The touchscreen and integrated rotary dial adjust the selected set temperature, which is indicated by the arc marker. The arc fill represents the current temperature, and a separate set point label displays the last confirmed value. The numerical readout scrolls towards the selected temperature during adjustment and displays it immediately in green whilst the push-button is pressed. Releasing the button confirms the selection and queues it for serial transmission. The current temperature is either simulated or supplied through serial measurements.

After three seconds of inactivity by default (set via `set_temperature_timeout_ms`) without confirmation, the numerical readout returns to displaying the current temperature. The timeout is suspended whilst a touch initiated on the arc or the push-button is held. The selected temperature, arc indicator and confirmed set point remain unchanged.

Touchscreen input uses EVE INT# and the touch conversion complete interrupt, reducing SPI register reads whilst supporting continuous rotary tracking and reliable touch release detection. The `INTERRUPT_FLAGS` macro selects the enabled EVE interrupt sources, with interrupt processing separated from touchscreen handling to support additional interrupt sources.

As demonstrated in the [colourpicker](../colourpicker) example, RGB565 gradient colours are read directly from the bitmap so the numerical readout reflects the corresponding arc colour.

Static screen content is generated once, stored in `RAM_G` and reused via `CMD_APPEND`. The scrolling readout uses `MACRO` instructions and `REG_MACRO_0` and `REG_MACRO_1` to reposition adjacent numbers without regenerating the display list for every step.

The screen is updated only when required by user input, received measurements or animations. SPI traffic is reduced through static display list reuse, macro register updates and limited register reads. Full renders use the frame synchronisation provided by `CMD_SWAP`; standalone scrolling uses the display frame counter (`REG_FRAMES`).

Core 0 handles EVE communications, rendering, user input and application logic. Core 1 handles interrupt-driven UART and RS485 communications, with inter-core queues separating serial transmission and local echo verification from the graphical application.

The `simulate_current_temperature` constant selects simulated or externally supplied current temperatures, whilst `serial_port` in `eve_example.c` selects the serial interface (`IDM2040_21R_UART` by default or `IDM2040_21R_RS485`). A serial connection is optional in both simulation modes and can be used to monitor transmitted set point values. When simulation is enabled, no incoming measurements are required. When disabled, the current temperature remains at its initial or last received value until a valid ASCII integer terminated by CR, LF or CRLF is received.

Debug output is controlled by the `EVE_DEBUG_LEVEL` compile definition in `pico/CMakeLists.txt`. Setting this to `0` (default) disables standard and verbose debug messages whilst retaining error messages, allowing the example to start without a terminal connected to the RP2040's USB Virtual COM port. Set it to `1` to enable standard debug output, requiring a terminal connection before the example starts.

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

See the platform README for build instructions and setup requirements.

## Platform Files

### `main.c`

The platform-specific `main.c` performs initial MCU configuration, provides any operating system-dependent functions and calls the common application entry point, `eve_example()`.

## Common Files and Folders

The `common` directory contains the application, assets, module-specific peripherals and EVE configuration.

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
| [common/eve_example.c](common/eve_example.c) | Main application logic, EVE interrupt handling, user input processing, temperature management, serial communication and user interface rendering |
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

This file initialises the Pico SDK, includes the common build configuration, adds platform-specific sources, links the SDK and EVE libraries, and sets build definitions.

It generates the files required to program the module.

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

At level 0, `EVE_debug.h` maps standard and verbose debug messages to `((void)0)`, eliminating their processing and output overhead.

At level 1 or higher, the example waits for a terminal to open the USB Virtual COM port before initialisation. Level 0 allows immediate startup without a debug terminal.

### `eve_example.c`

The application entry point is `eve_example()`:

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
The `EVE_Init()` function initialises SPI communication and configures EVE to receive commands from the host.

The `eve_calibrate()` function configures touchscreen calibration, displaying the three-point calibration screen if required (see `touch.c`).

`idm2040_21r_input_init()` configures the GPIO pins and interrupts for the integrated rotary dial and push-button.

The `idm2040_21r_serial_async_init()` function initialises the inter-core queues and launches Core 1, which configures both serial interfaces and returns the initialisation result. Calibration is completed before Core 1 starts because calibration storage may erase or program flash.

After hardware initialisation, `eve_display()` calls `eve_load_assets(0)` to load the RGB565 gradient and L8 font into EVE RAM_G. The returned address is used for the static screen content.

`generate_static_screen_contents()` generates the static display list, and the arc fill and readout are initialised from the current temperature. `render_screen_update()` renders the first screen before `eve_interrupt_init()` configures and enables the selected EVE interrupts. The initial frame counter and polling timestamp are recorded before entering the Core 0 main loop; both render flags are initially false.

The main application loop uses the following functions:

- `process_eve_interrupts()` - Checks INT# and retrieves the configured EVE interrupt flags when asserted, calling the corresponding processing functions.
- `process_touch_input()` - Processes completed touch conversions, detects pen-down/up events, adjusts the set temperature using the rotary tracker and restarts the timeout on arc touch release.
- `check_encoder_button_input()` - Handles encoder movement and push-button events, confirming the set point on release and updating the current temperature if simulation is enabled.
- `send_confirmed_temperature()` - Queues the confirmed set temperature for serial transmission when the push-button is released.
- `process_serial_events()` - Processes serial communication events received from Core 1, including transmission results, received temperature measurements and receive errors.
- `check_set_temperature_timeout()` - Restores the current temperature readout if the selected temperature is not confirmed before the inactivity timeout.
- `animate_arc_fill()` - Advances the arc fill towards the current temperature.
- `readout_animation_active()` - Determines whether the numerical readout requires further scrolling to reach the target temperature.
- `update_temperature_readout()` - Advances the scrolling temperature readout towards the target temperature according to the selected display mode.
- `render_screen_update()` - Generates and renders a new display list, including the arc indicator, current temperature fill, confirmed set point value and scrolling temperature readout, when a full screen update is required.
- `update_readout_macros()` - Writes a `VERTEX2F` instruction to each macro register to reposition the two consecutive readout values when a full render is not required.

Application processing and EVE communications run on Core 0. Core 1 handles serial transmission, interrupt-driven reception, RS485 direction control and local echo verification without blocking the application loop.

Application debug messages use timestamps obtained through `GET_TIME()`. The debug examples in this README are illustrative excerpts; actual timestamps and values vary.

```text
[12 ms] Initialising display...
[420 ms] Calibrating display...
[500 ms] Initialising IDM2040-21R inputs...
[501 ms] Initialising IDM2040-21R serial interfaces on Core 1...
[502 ms] IDM2040-21R: Serial initialisation complete (UART: 9600 baud, RS485: 9600 baud).
[503 ms] Starting demo:
[504 ms] Loading example assets into RAM_G...
[520 ms] Generating static screen components...
[522 ms] Graphical state initialised: Temperature: 0, arc fill: 0, readout position: 0.
[523 ms] Initial application screen render...
[524 ms] Screen rendered.
[525 ms] Initialising EVE interrupts...
```

#### EVE Interrupts and Touchscreen Input

The example utilises the active-low EVE INT# signal and the `EVE_INT_CONVCOMPLETE` interrupt to process touchscreen input on Core 0. Interrupt flag management is enabled through `EVE_MANAGE_INTERRUPTS` in `EVE_config.h`, independently of the `EVE_COPRO_INT` method.

The `INTERRUPT_FLAGS` macro in `eve_example.c` defines the enabled EVE interrupt sources:

```c
#define INTERRUPT_FLAGS (EVE_INT_CONVCOMPLETE)
```

The first render establishes the touch tags and rotary tracker before `eve_interrupt_init()` configures the interrupt mask, consumes any pending configured interrupt flags and enables the EVE INT# output.

The `process_eve_interrupts()` function is called during each main loop iteration and utilises:

- `EVE_LIB_Int()` - Checks whether the active-low INT# signal is asserted.
- `EVE_LIB_GetInterrupt()` - Retrieves and consumes pending interrupt flags matching the configured mask, retaining unrequested pending flags in the software interrupt cache.

During main loop processing, the interrupt flag register is read only when INT# is asserted, minimising unnecessary SPI transactions. Each returned interrupt flag is checked independently, allowing additional interrupt sources to be enabled and handled through their respective processing functions.

When the `EVE_INT_CONVCOMPLETE` flag is set, `process_touch_input()` handles pen-down and pen-up events and rotary tracking using:

- `REG_TOUCH_SCREEN_XY` - Determines whether physical contact is present.
- `REG_TOUCH_TAG` - Identifies the touched region.
- `REG_TRACKER` - Provides the rotary tracker angle.

EVE looks up touch coordinates in the screen tag buffer, which takes a full display frame. As coordinates are updated continuously, `REG_TOUCH_SCREEN_XY` and `REG_TOUCH_TAG` may not be synchronised. Physical contact is checked independently: the tag is forced to zero on release, and a zero tag during contact is ignored to prevent false pen-up events.

Rotary tracking starts only when the initial touch is within the arc region. Adjustment requires contact within that region and a permitted tracker angle. The inactivity timeout remains suspended throughout a touch initiated on the arc, even if the temperature stops changing or contact moves outside the region. On release, the retained pen-down tag restarts the timeout, allowing the full period for confirmation.

Touch registers are read only after a conversion complete interrupt. Example debug output from `process_touch_input()` (intermediate events omitted):

```text
[1200 ms] Touch interrupt detected.
[1200 ms] Valid touch detected, tag: 10.
[1201 ms] Arc tracker updated set temperature, tag: 10, value: 20.
[1450 ms] Touch released, tag: 10.
```

#### Arc Gauge and Temperature Readout

The `arc_point_gauge()` function uses stencil masks and destination-alpha blending to draw the active and inactive sections of the arc, rounded endpoints and a set temperature indicator with a shadow. A single scaled RGB565 gradient bitmap is applied to the resulting alpha mask, with reduced opacity in the inactive section.

The arc spans 60 to 300 degrees and represents 0 to 30°C by default. The range can be configured using `temperature_min` and `temperature_max`, provided the minimum is less than the maximum and both are within the supported readout range of 0 to 99. Negative or three-digit temperatures require changes to the readout implementation.

The application maintains three independent temperature values:

| Variable | Purpose |
| --- | --- |
| `temperature_set` | Selected set temperature; determines the arc indicator position. |
| `temperature_confirmed` | Last confirmed set point; displayed separately and transmitted on button release. |
| `temperature_current` | Simulated or received current temperature; determines the arc fill target. |

The custom L8 readout samples its colour from the gradient at the selected temperature indicator during adjustment, or at the current temperature fill endpoint otherwise. It is green whilst the push-button is pressed. Below the push-button instruction, EVE ROM font 27 displays the confirmed set point, updated only on button release and independent of the main readout.

#### Current Temperature Simulation and Serial Input

The `simulate_current_temperature` constant in `eve_example.c` selects how the current temperature is updated:

| Value | Behaviour |
| --- | --- |
| `true` (default) | Releasing the push-button sets the simulated current temperature to the confirmed set point. Incoming serial temperature measurements are ignored. |
| `false` | The current temperature is updated by valid incoming serial measurements. Confirming a set point does not change the current temperature. |

> **Note:** No external UART or RS485 connection is required for rotary encoder, touchscreen, push-button or display operation, including when `simulate_current_temperature` is set to `false`. The confirmed set point is queued for transmission in either mode and can be monitored using a serial terminal connected to the selected interface. When simulation is disabled, the current temperature remains at its initial or last received value until a valid measurement is received.

The `update_current_temperature()` function limits the supplied temperature to the permitted range, updates the arc fill target and requests a full render only when the temperature changes. If the new current temperature equals the confirmed set point, it generates a debug message:

```text
[28238 ms] Current temperature reached set point: 20
```

If the current temperature already equals the newly confirmed set point on button release, `check_encoder_button_input()` instead reports:

```text
[89853 ms] Current temperature matches confirmed set point: 20
```

These messages report equality of the application temperatures, not completion of the arc fill or readout animation. They are issued before subsequent rendering updates and require `EVE_DEBUG_LEVEL` of 1 or higher.

#### Set Temperature Timeout

`check_set_temperature_timeout()` restores the current temperature readout if the selection is not confirmed before the inactivity timeout.

The timeout is defined by `set_temperature_timeout_ms` (3000 ms by default). The timestamp `last_set_temperature_activity` is updated by `update_set_temperature()` on rotary encoder movement or a changed touchscreen selection, and by `process_touch_input()` on arc touch release.

The timeout is suspended whilst the push-button is pressed or a touch initiated on the arc is maintained. Releasing an arc touch restarts the timeout, irrespective of whether the touch remains within the arc region at the point of release.

On expiry, `show_set_temperature` is cleared and a full render restores the current temperature readout and gradient colour. The selected temperature, arc indicator and confirmed set point remain unchanged. The selection can therefore still be confirmed later; expiry does not initiate serial transmission.

The timeout uses `GET_TIME()` millisecond timestamps, independently of the display frame rate and without additional register reads, SPI transactions or hardware timers.

#### Display List and Scrolling Optimisation

The example uses two techniques to minimise SPI traffic during graphical updates:

- **Static display list reuse:** `generate_static_screen_contents()` generates the background gradient, readout shadow, labels, font configuration and touch tracking region once. The generated display list is copied from `RAM_DL` into `RAM_G` using `CMD_MEMCPY`, and subsequently reused with `CMD_APPEND`.
- **Macro-based scrolling:** `add_temperature_readout()` draws two adjacent numerical values within a scissor region. Each digit within a value uses a `MACRO` instruction referencing a `VERTEX2F` instruction held in `REG_MACRO_0` or `REG_MACRO_1`. Even temperature values use `REG_MACRO_0`, whilst odd temperature values use `REG_MACRO_1`. This ensures that a temperature shared by consecutive numerical pairs retains its macro register assignment when the display list is regenerated, helping to maintain visual continuity during scrolling.

The `get_readout_lower_temperature()` function selects the lower of the two consecutive temperatures included in the display list. When a number is centred and scrolling towards a lower temperature, the preceding pair is selected so the incoming number is available. At the maximum temperature, the final valid pair is retained.

The `add_readout_number()` function uses the ASCII-indexed character width table in the first 128 bytes of the legacy font metrics block. Widths are read directly from the converted font data in RP2040 flash via the asset properties, avoiding SPI reads. Bitmap transforms centre each number independently, including transitions such as 9 to 10. Values below 10 omit the tens digit, and both adjacent numbers scroll together within the clipped readout area.

The `PIX_PRECISION` (16) and `BITMAP_TRANSFORM_PRECISION` (256) constants represent the fixed-point precision used for vertex coordinates and bitmap transforms respectively. These are also used when scaling the arc gradient and calculating the corresponding colour sample location.

`update_readout_macros()` encodes positions using `EVE_ENC_VERTEX2F` and writes both macro registers directly. A full render is required only when scrolling leaves the active numerical pair or other graphical elements change (arc fill, indicator or readout colour). Reaching either endpoint of the pair alone does not require a new display list. During a full render, the macro registers are updated before generating and swapping the new display list; consistent even/odd assignments maintain scrolling continuity.

#### Animation Timing

The main loop advances the arc fill, requesting a full render when it changes. During a full render, the readout also advances, using `CMD_SWAP` frame synchronisation without reading `REG_FRAMES`.

Macro register writes do not wait for a frame boundary. Without a pending full render, `readout_animation_active()` checks Core 0 application state for further scrolling. If required, `REG_FRAMES` is polled at intervals of at least 8 ms (`frame_poll_interval_ms`); the readout advances only when a new frame is detected. The interval limits polling frequency, not scrolling speed directly.

Full renders take priority over macro-only updates, independently of the frame counter check. This avoids unnecessary SPI reads during idle periods, arc fill animation and input-driven renders.

The arc fill advances by `arc_fill_step` (256 by default). Numerical spacing is the font height plus `readout_gap` (24 pixels). During adjustment, the scrolling step is the remaining distance divided by `readout_speed_divisor` (24 by default), bounded by a minimum derived from the arc fill step and a maximum of half the numerical spacing. Increasing the divisor slows scrolling within these limits. The current temperature readout follows the arc fill; pressing the push-button displays the set temperature immediately. On timeout expiry, the readout returns directly to the temperature represented by the arc fill and follows any remaining fill animation.

Rapid encoder or touch adjustments request full renders to refresh the arc indicator and readout colour without a separate frame counter check. This improves responsiveness but may increase render frequency. Further renders may be needed as scrolling crosses numerical pairs after input stops.

The debug output distinguishes full renders (`render_screen_update()`) from standalone macro updates:

```text
[33444 ms] Screen rendered.
[33465 ms] Scrolling readout vertices updated.
[33485 ms] Screen rendered.
```

### `eve_assets.c`

This file defines asset properties, allocates bitmap handles and loads the image and font data into EVE RAM_G.

Converted RGB565 gradient and L8 font data and sizes are stored in separate C files. External declarations in `eve_assets.c` replace individual asset headers.

The `eve_load_assets()` function allocates RAM_G, loads the assets and returns the next available address, used here for the static screen content.

### `idm2040_21r_input.c`

This file configures and reads the integrated rotary dial and push-button. GPIO interrupts on Core 0 detect state changes, with quadrature decoding for the encoder and software debouncing for the button.

The following functions are provided for use within the application:

- `idm2040_21r_input_init()` - Initialises the rotary encoder and push-button GPIO pins and interrupts.
- `encoder_read()` - Retrieves and clears the accumulated rotary encoder movement.
- `button_read()` - Retrieves debounced push-button press and release events.

The rotary encoder adjusts the selected temperature, whilst the push-button confirms it on release. Example debug output from `encoder_read()` and `button_read()`:

```text
[89000 ms] IDM2040-21R: Encoder right (+1).
[89100 ms] IDM2040-21R: Encoder left (-1).
[89724 ms] IDM2040-21R: Button pressed.
[89853 ms] IDM2040-21R: Button released.
```

> **Note:** Rotary encoder and push-button debug messages are issued on Core 0, alongside the main application and rendering debug messages.

### `idm2040_21r_serial.c`

This driver configures the IDM2040-21R UART and RS485 interfaces. Both use interrupt-driven reception and independent receive buffers (511 usable bytes each), allowing data to arrive whilst the application runs.

RS485 transmission controls the transceiver direction and verifies the local echo. The half-duplex bus requires coordinated access; transmission is rejected if unread data is present. Failures are reported without automatic retry.

Core 1 exclusively initialises and accesses both serial interfaces and handles their receive IRQs; EVE communications and GPIO input IRQs remain on Core 0.

The serial communication driver provides the following functions:

- `idm2040_21r_serial_init()` - Initialises both serial interfaces using the specified baud rates and configures the receive interrupts.
- `serial_read()` - Non-blocking read of the selected receive buffer; does not retrieve or clear error flags.
- `serial_read_with_errors()` - Non-blocking read with optional retrieval and clearing of receive error flags under the same interrupt protection. With error retrieval enabled, recorded errors cause buffered data to be discarded.
- `serial_write()` - Blocking transmission on the selected interface, reporting success or failure and verifying the local echo for RS485.
- `serial_get_rx_errors()` - Retrieves and clears accumulated receive error flags (buffer overflow, UART errors and RS485 local echo verification failures) without discarding buffered data.
- `serial_get_tx_errors()` - Retrieves the error flags associated with the most recent transmission attempt, including invalid parameters, pending RS485 receive data and local echo verification failures.

Use `IDM2040_21R_UART` or `IDM2040_21R_RS485` to select the interface for read, write and error reporting functions.

The serial driver also supports single-core applications without the optional asynchronous layer (`idm2040_21r_serial_async.c/.h`). `serial_read()` and `serial_get_rx_errors()` remain available for independent data and error retrieval.

### `idm2040_21r_serial_async.c`

The asynchronous layer separates the Core 0 application from Core 1 UART and RS485 communications. Pico SDK multicore-safe queues carry transmission requests and serial events between cores.

Core 0 handles EVE communications, rendering, rotary encoder, push-button and interrupt-based touchscreen input, and temperature management. Core 1 handles serial transmission, interrupt-driven reception, RS485 direction control, local echo verification and error reporting.

The following functions are provided for use within the main application:

- `idm2040_21r_serial_async_init()` - Initialises the inter-core queues, launches Core 1 and waits for the serial interface initialisation result.
- `serial_async_write()` - Queues a transmission request for the selected serial interface without waiting for the transmission to complete.
- `serial_async_get_event()` - Performs a non-blocking read of available serial communication events, including transmission results, received data and receive errors.

Transmission requests and communication events carry up to 256 bytes (`SERIAL_ASYNC_DATA_SIZE` in `idm2040_21r_serial_async.h`), matching the RS485 transmission limit. The TX request queue holds eight entries and the event queue holds 32.

On Core 1, `serial_process_rx()` uses `serial_read_with_errors()` to retrieve data and recorded receive errors under the same interrupt protection. On error, buffered data is discarded and a `SERIAL_EVENT_RX_ERROR` event is queued instead of `SERIAL_EVENT_RX_DATA`. This prevents potentially corrupted buffered data from reaching Core 0 and removes separate error processing from the service loop.

RS485 local echo verification failures (timeout or mismatch) additionally set the `IDM2040_21R_RX_ECHO_ERROR` receive-error flag, causing potentially corrupted buffered data to be discarded and the temperature parser to resynchronise.

A successful `serial_async_write()` call indicates queuing, not transmission. Core 0 receives the result through the event queue. Requests are rejected when the TX queue is full; a full event queue defers new transmissions and forwarding of received data and errors until space is available.

On every push-button release, `send_confirmed_temperature()` formats `temperature_confirmed` as ASCII terminated with CRLF (`\r\n`) and calls `serial_async_write()`. Transmission is attempted in both simulation modes, even if the set point is unchanged or matches the current temperature. A terminal such as PuTTY can display the transmitted number directly.

Example debug output from `send_confirmed_temperature()` and `process_serial_events()`:

```text
[89853 ms] Set temperature transmission queued on UART, value: 26
[89857 ms] UART transmission complete.
```

Transmission completion confirms data transmission and, for RS485, successful local echo verification—not remote acknowledgement.

The `serial_port` constant in `eve_example.c` selects the interface (UART by default). Both interfaces default to 9600 baud, 8 data bits, no parity, one stop bit and no flow control (8N1). Set the baud rates via `uart_baud` and `rs485_baud`.

The `process_serial_events()` function handles up to eight events per main loop iteration on Core 0, limiting the impact on input handling and rendering. Transmission failures and receive errors are reported through timestamped debug messages. For example:

```text
[89853 ms] ERROR: Unable to queue set temperature transmission on UART.
[90010 ms] ERROR: RS485 transmission failed: 0x08.
[90100 ms] ERROR: UART receive error: 0x01.
```

RS485 TX error `0x08` indicates pending receive data (`IDM2040_21R_TX_RX_PENDING`); UART RX error `0x01` indicates buffer overflow (`IDM2040_21R_RX_OVERFLOW`). Error flags are defined in `idm2040_21r_serial.h`.

With `simulate_current_temperature` set to `false`, `process_serial_rx_data()` parses measurements from the selected interface on Core 0. A single integer accumulator retains digits across receive events until CR (`\r`) or LF (`\n`). Values must be within the configured range (0 to 30°C by default). Invalid or out-of-range messages are discarded until the next terminator; receive error events also invalidate the accumulator until the next terminator. Recovery may discard otherwise valid measurements. Each valid value is logged and passed to `update_current_temperature()`, even if unchanged. Selected and confirmed temperatures and the inactivity timeout are unaffected.

For example, receiving 20°C when the confirmed set point is 20°C and the previous current temperature differs produces:

```text
[28237 ms] Current temperature received on UART, value: 20
[28238 ms] Current temperature reached set point: 20
[28239 ms] Screen rendered.
```

Further screen renders may follow as the arc fill animates. Repeated valid measurements still produce the receive message but do not restart the animation or repeat the set point equality message.

In PuTTY, connect using the selected interface, configured baud rate and 8N1 settings; type `20` and press Enter. CR (`\r`), LF (`\n`) and CRLF (`\r\n`) are accepted for compatibility with different devices and terminals. Send only digits followed by a supported terminator, without spaces or fractional values. Use a USB-to-RS485 or USB-to-UART adapter as appropriate; UART logic levels must be compatible.

Temperature communication via UART or RS485 is separate from USB Virtual COM debug output. At `EVE_DEBUG_LEVEL=0`, no debug terminal is required for startup.

The asynchronous serial communication layer utilises the `pico_multicore` and `pico_util` libraries provided by the Pico SDK.

> **Note:** Serial operations run on Core 1; the application processes serial events and issues their debug messages on Core 0. The serial driver reports its initialisation on Core 1.

### `touch.c`

This snippet displays the touchscreen calibration screen and prompts the user for touch positions to generate a transformation matrix mapping raw inputs to screen coordinates.

The platform-specific calibration storage functions provided by `calib_pico.c` are used to store and retrieve the touchscreen calibration settings.

### `calib_pico.c`

This snippet works with `touch.c` to store and retrieve calibration data in non-volatile Pico flash, retaining calibration across power cycles.

### `trig_furman.c`

This snippet performs integer trigonometry using furman angles, avoiding floating-point calculations. It provides macros for converting between degrees and furmans and converting a radius and angle into X and Y components. See the Bridgetek EVE Programming Guides for further details.

### `platform_time.c`

This snippet provides `platform_get_time()`, a platform-independent elapsed-time interface in milliseconds, allowing the same application timing routines on different hosts.

In this example, `GET_TIME()` provides debug timestamps and inactivity timing, whilst `platform_get_time()` limits `REG_FRAMES` polling during standalone scrolling. No additional hardware timers are required.