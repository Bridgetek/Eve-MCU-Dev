# EVE-MCU-Dev Temperature Dial IDM2040-21R Example

[Back](../README.md)

## Temperature Dial IDM2040-21R Example

The `temperaturedial-idm2040-21r` example demonstrates a simple temperature control application designed for the [IDM2040-21R](https://brtchip.com/product/idm2040-21r/) module. The user interface combines in-built EVE graphics primitives with a custom RGB565 gradient bitmap and an L8 font to produce an interactive arc gauge and animated temperature readout.

**Note: This example is specifically designed for the IDM2040-21R and does not support any other EVE modules.**

The example utilises the `touch` and `trig_furman` snippets from the [snippets](../snippets) directory to perform drawing and provide application functionality. The `platform_time` snippet is used to provide timestamps for debug messages.

Support is included for the IDM2040-21R's integrated rotary dial and push-button, alongside touchscreen input. The desired temperature can be adjusted using either the touchscreen or the rotary dial and confirmed using the push-button. Once confirmed, the arc gauge and numerical readout animate towards the selected temperature.

Techniques demonstrated in the [colourpicker](../colourpicker) example are utilised to read colour values directly from the RGB565 gradient bitmap used to render the arc gauge. This allows the colour of the numerical temperature readout to dynamically reflect the corresponding colour of the arc gauge.

Static screen content is generated once and stored in `RAM_G` for reuse in subsequent display lists using the `CMD_APPEND` co-processor command. This reduces the number of commands required to render each screen update and improves rendering efficiency.

The example also includes interrupt-driven UART and RS485 communication support, allowing the selected temperature to be transmitted to an external device as an ASCII string when confirmed using the push-button. The current temperature is simulated within the example, allowing users to implement their own external temperature monitoring and control functionality as required.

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

The example contains a common directory several files which comprise all of the demo functionality.

## Files and Folders

| File/Folder | Description |
| --- | --- |
| [README.md](README.md) | This file |
| [common/arc_gradient_rgb565.h](common/arc_gradient_rgb565.h) | Converted RGB565 gradient bitmap data |
| [common/custom_font_l8.h](common/custom_font_l8.h) | Converted L8 font data |
| [common/eve_example.c](common/eve_example.c) | Example application source code and user interface rendering routines |
| [common/eve_example.h](common/eve_example.h) | Example application header and required library includes |
| [common/eve_assets.c](common/eve_assets.c) | Asset properties, RAM_G allocation and asset loading routines |
| [common/eve_assets.h](common/eve_assets.h) | Asset structure definitions, declarations and asset loading function prototype |
| [common/idm2040_21r_input.c](common/idm2040_21r_input.c) | Rotary dial and push-button input handling routines |
| [common/idm2040_21r_input.h](common/idm2040_21r_input.h) | Input configuration, event definitions and function prototypes |
| [common/idm2040_21r_serial.c](common/idm2040_21r_serial.c) | Interrupt-driven UART and RS485 communication routines |
| [common/idm2040_21r_serial.h](common/idm2040_21r_serial.h) | Serial interface definitions, receive error flags and function prototypes |
| [common/config/EVE_config.h](common/config/EVE_config.h) | Custom EVE configuration header for the example |
| [common/config/EVE_defs.h](common/config/EVE_defs.h) | Custom EVE configuration definitions for the example |
| [snippets/touch.c](../snippets/touch.c) | Calibration and touch detection routines |
| [snippets/maths/trig_furman.c](../snippets/maths/trig_furman.c) | Trigonometric maths routines |
| [snippets/platform/calib_pico.c](../snippets/platform/calib_pico.c) | Pico-specific routines for storing and retrieving touchscreen calibration data |
| [snippets/platform/platform_time.c](../snippets/platform/platform_time.c) | Platform-independent timing routines |
| [common.cmake](common.cmake) | Common CMake build configuration |
| [pico](pico) | RP2040-specific build configuration and application entry point |
| [assets](assets) | Directory containing the image and font asset conversions used in the example |
| [docs](docs) | Documentation support files |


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

    // Initialise the UART and RS485 serial interfaces
    EVE_DEBUG_PRINTF("[%lu ms] Initialising IDM2040-21R serial interfaces...\n", GET_TIME());
    if (!idm2040_21r_serial_init(uart_baud, rs485_baud))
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

The `idm2040_21r_serial_init()` function then configures the UART and RS485 serial interfaces using the specified baud rates, including the interrupt-driven receive buffers.

Once the preceding steps are complete, the `eve_display()` function generates the static screen content and enters the main application loop. Each iteration of the loop handles user inputs, serial transmission of the confirmed temperature setting, and updates to the arc gauge and animated temperature readout. A new display list is generated when a screen update is required.

Throughout the initialisation process, timestamped debug messages are provided using the `platform_time` snippet.

### `eve_assets.c`

This file provides routines for defining the properties of the image and font assets used in the example, allocating bitmap handles and loading the asset data into EVE RAM_G.

The `eve_load_assets()` function manages the RAM_G allocation and loads the image and font assets required by the example.

The function returns the next available RAM_G address for subsequent memory allocations. In this example, this address is used to store the static screen content.

### `idm2040_21r_input.c`

This file provides routines for configuring and reading the IDM2040-21R's integrated rotary dial and push-button. GPIO interrupts are used to detect input state changes, with quadrature decoding for the rotary encoder and software debouncing for the push-button.

The following functions are provided for use within the application:

- `idm2040_21r_input_init()` - Initialises the rotary encoder and push-button GPIO pins and interrupts.
- `encoder_read()` - Retrieves and clears the accumulated rotary encoder movement.
- `button_read()` - Retrieves debounced push-button press and release events.

In this example, the rotary encoder is used to adjust the set temperature, whilst the push-button is used to confirm the selected temperature.

### `idm2040_21r_serial.c`

This file provides routines for configuring and communicating via the UART and RS485 interfaces available on the IDM2040-21R module. Interrupt-driven reception and independent receive buffers are implemented for both interfaces, allowing data to be received whilst the main application is running.

The RS485 implementation also manages the transceiver direction control and verifies the local echo of transmitted data.

The following functions are provided for use within the application:

- `idm2040_21r_serial_init()` - Initialises both serial interfaces using the specified baud rates and configures the receive interrupts.
- `serial_read()` - Performs a non-blocking read of available data from the selected interface's receive buffer, returning the number of bytes read.
- `serial_write()` - Performs a blocking transmission of data via the selected interface, returning the success or failure of the operation. For RS485, this also includes verification of the transmitted data against the local echo.
- `serial_get_rx_errors()` - Retrieves and clears accumulated receive error flags, including receive buffer overflows and UART reception errors.

The `IDM2040_21R_UART` and `IDM2040_21R_RS485` enumeration values are used to select the required interface when calling the read, write and error reporting functions.

In this example, the `serial_write()` function is used to transmit the selected temperature as an ASCII string, terminated with a carriage return and line feed (\r\n), when the user confirms their selection using the push-button. 

The serial interface used by the example can be selected by modifying the `serial_port` constant in `eve_example.c`. Both interfaces are configured to operate at 9600 baud by default, using 8 data bits, no parity, one stop bit and no flow control.

Receive and error reporting functionality is provided to allow users to extend the example with bidirectional communication as required.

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