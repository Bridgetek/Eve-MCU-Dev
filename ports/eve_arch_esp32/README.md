# EVE-MCU-Dev Ports for ESP32

[Back](../README.md)

The port for ESP32 comprises the MCU connected to the EVE device via the SPI bus. The ESP32 device manages the EVE device SPI bus. 

## Requirements 

| Requirement | Details | 
| --- | --- | 
| Host operating system | Windows/Linux |
| Application architecture | xtensa-esp32-elf, xtensa-esp32s2-elf, riscv32-esp-elf |
| Build environment | VSCode with ESP-IDF, CMake-compatible toolchain | 
| Platform definition | `PLATFORM_ESP32` |
| Other | ESP-SDK |

## Hardware

The ESP32 port was developed using a [ESP32 Thing](https://www.sparkfun.com/products/13907) from SparkFun and a [ESP32-DevKitC](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/index.html) from Espressif.

Other ESP32 variations may required different pin numbers and SPI busses to be used. 
These settings and the example workspaces for ESP-IDF use the ESP-SDK to interface with Xtensa and RISK-V versions of the ESP32.

If other variants of the ESP32 are to be used then the differences can be added in the top of the `EVE_MCU_ESP32.c` file or additional files for different types created.

### ESP32 Thing

The ESP32 Thing module can be connected via short wires to the corresponding signals of an EVE module. 
Please reference the [ESP32 Hookup Guide](https://learn.sparkfun.com/tutorials/esp32-thing-hookup-guide).

#### Connection to EVE

The following picture is of a ESP32 Thing module connected using the wire colours in [Module Connections](../../README.md#module-connections).

![Sparkfun ESP32 Thing Wiring Picture](../../docs/esp32thing.png)

The pin connections for ESP32 Thing modules is as follows for the 2x8 and 1x10 connectors:


| ESP32 Thing J2 Pin | ESP32 Thing Pin Name | 2x8 Pin | 1x10 Pin | EVE Signal | Colour in Figure |
| --- | --- | --- | --- | --- | --- |
| 16 | GPIO18 | 1 | 1 | SCK | Brown 🟫 |
| 15 | GPIO19 | 4 | 2 | MOSI | Red 🟥 |
| 14 | GPIO23 | 3 | 3 | MISO | Orange 🟧 |
| 13 | GPIO22 | 2 | 4 | CS# | Yellow 🟨 |
| 5 | GPIO17 | 14 | 5 | INT# _(1)_ | Green 🟩 |
| 6 | GPIO16 | 13 | 6 | PD# | Blue 🟦 |
| 2 | VUSB | 10 | 7 | 5V | Purple 🟪 |
| 1 | GND | 11/12 | 9/10 | GND | Black ⬛ |

- (1) The INT# line is not required for operation unless `EVE_COPRO_METHOD` macro is set with `EVE_COPRO_INT` in the configuration for EVE-MCU-Dev, or the application requires access to the INT# signal

On newer ESP32 versions (ESP32-S2, ESP32-S3, ESP32-C3 etc.) the default SPI pins in this port will be remapped through the GPIO matrix to the set pins above.
Consider using the dedicated pins for SPI on these versions.

Ensure that the power supply from the ESP32 Thing module is capable of also powering the EVE board. If using third-party modules which may consume more current, a separate power connection to the EVE module could be used, with the grounds of the ESP32 Thing and EVE modules common to both power sources.

#### GPIO

The GPIO pins can be changed by setting the following preprocessor macros:

- CS#: `EVE_PIN_CS`
- PD#: `EVE_PIN_PD`
- INT# `EVE_PIN_INT`

The PD# and CS# pins are setup as GPIO output pins with a "Low" output and no pull ups or pull downs, as they are controlled by software. 

The INT# pin is setup as a GPIO input with no pull ups or pull downs.

#### SPI

The following table shows the SPI transfer frequencies for the ESP32:

| Initialisation Phase | Runtime |
| --- | --- |
| 1 MHz | 20 MHz |

The ESP32 Thing has a (deprecated) 26 MHz crystal. 
If this device is used then the default monitor baud rate is 74880 baud rather than 115200 baud with an ESP32 with the currently supported 40 MHz crystal.

It is possible to change the pins used for the SPI using the following macros:
- SPI SCLK:  `EVE_PIN_SCLK`
- SPI MOSI:  `EVE_PIN_MOSI`
- SPI MISO:  `EVE_PIN_MISO`

Routing the SPI signals away from the default pins through the GPIO matrix may reduce the operating speed of the interface.
The SPI CS# pin is controlled by software using GPIOs. 

### ESP32-DevKitC

The ESP32-DevKitC module can be connected via short wires to the corresponding signals of an EVE module. 
Please reference the [ESP32-DevKitC User Guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html).

#### Connection to EVE

The following picture is of a ESP32-DevKitC module connected using the wire colours in [Module Connections](../../README.md#module-connections).

![ESP32-DevKitC Wiring Picture](../../docs/esp32-devkitc.png)

The pin connections for ESP32-DevKitC modules is as follows for the 2x8 and 1x10 connectors:


| ESP32-DevKitC Pin | ESP32-DevKitC Pin Name | 2x8 Pin | 1x10 Pin | EVE Signal | Colour in Figure |
| --- | --- | --- | --- | --- | --- |
| J3 9 | GPIO18 | 1 | 1 | SCK | Brown 🟫 |
| J3 8 | GPIO19 | 4 | 2 | MOSI | Red 🟥 |
| J3 2 | GPIO23 | 3 | 3 | MISO | Orange 🟧 |
| J3 3 | GPIO22 | 2 | 4 | CS# | Yellow 🟨 |
| J3 11 | GPIO17 | 14 | 5 | INT# _(1)_ | Green 🟩 |
| J3 12 | GPIO16 | 13 | 6 | PD# | Blue 🟦 |
| J2 19 | VUSB | 10 | 7 | 5V | Purple 🟪 |
| J3 1 | GND | 11/12 | 9/10 | GND | Black ⬛ |

- (1) The INT# line is not required for operation unless `EVE_COPRO_METHOD` macro is set with `EVE_COPRO_INT` in the configuration for EVE-MCU-Dev.

Ensure that the power supply from the ESP32-DevKitC module is capable of also powering the EVE board. If using third-party modules which may consume more current, a separate power connection to the EVE module could be used, with the grounds of the ESP32-DevKitC and EVE modules common to both power sources.

#### GPIO

The GPIO pins can be changed by setting the following preprocessor macros:

- CS#: `EVE_PIN_CS`
- PD#: `EVE_PIN_PD`
- INT# `EVE_PIN_INT`

The PD# and CS# pins are setup as GPIO output pins with a "Low" output and no pull ups or pull downs, as they are controlled by software. 

The INT# pin is setup as a GPIO input with no pull ups or pull downs.

#### SPI

The following table shows the SPI transfer frequencies for the ESP32:

| Initialisation Phase | Runtime |
| --- | --- |
| 1 MHz | 20 MHz |

It is possible to change the pins used for the SPI using the following macros:
- SPI SCLK:  `EVE_PIN_SCLK`
- SPI MOSI:  `EVE_PIN_MOSI`
- SPI MISO:  `EVE_PIN_MISO`

Routing the SPI signals away from the default pins through the GPIO matrix may reduce the operating speed of the interface.
The SPI CS# pin is controlled by software using GPIOs. 

## Files

| File | Function |
| --- | --- |
| [EVE_MCU_ESP32.c](EVE_MCU_ESP32.c) | MCU layer interface for interface setup, higher level read/writes, endian conversions, PD# pin control, INT# detection. |
| [component.mk](component.mk) | Component file to include EVE-MCU-Dev in an ESP-IDF project. |
| [CMakeLists.txt](CMakeLists.txt) | CMake file included as a component in an ESP-IDF project. |
| [byteswap.h](byteswap.h) | Local version of byteswap routines to correct endianness in the port. |
| [endian.h](endian.h) | Local version of endian detection routines to correct endianness in the port. |

## Compilation

The "platform" macro `PLATFORM_ESP32` must be set to enable this port. All other platform macros must be undefined.

For example in the compiler command line the following would be a parameter to the compiler to select the Beaglebone port.

```console
-DPLATFORM_ESP32
```

In a CMake recipe the compile definition would be:

```cmake
add_compile_definitions(PLATFORM_ESP32)
```

A sample CMake recipe and ESP-IDF component file is included which can be used in a project to add ESP32 to an ESP-IDF project. 

## Software (ESP-IDF)

The example code is not written to support the multi-tasking environment in the FreeRTOS environment on which the ESP32 code is run.
If the Task Watchdog Timer is enabled in the configuration then the watchdog may cause the application to reset. Ensure that this is turned off.

- In the `sdkconfig` file by setting the line containing `CONFIG_ESP_TASK_WDT_EN` to `# CONFIG_ESP_TASK_WDT_EN is not set`.
- Using the "SDK Configuration editor" page in Visual Studio Code locate "Component config" and "ESP System Settings". Uncheck the box for Enable Task Watchdog Timer.

  ![ESP32 SDK Configuration editor Task Watchdog Timer](../../docs/esp32_configuration_twt.png)


## Example Software

Please refer to the [ESP32 Simple example](../../examples/simple/esp32/README.md) for instructions on using the port in an EVE-MCU-Dev project.
