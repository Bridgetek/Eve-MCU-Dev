# EVE-MCU-Dev Ports

[Back](../README.md)

## EVE-MCU-Dev Platforms

The EVE-MCU-Dev library is intended for simple porting to MCU and embedded environments. There are several common target types which are provided with this library:

| Port Name | Platform Macro | Port Directory | Variant | Test Status _(1)_ |
| --- | --- | --- | --- | --- |
| Arduino | `ARDUINO` _(2)_ | [eve_arch_arduino](eve_arch_arduino/README.md) | Arduino Leonardo and Arduino Zero | Pass |
| BeagleBone | `PLATFORM_BEAGLEBONE` | [eve_arch_beaglebone](eve_arch_beaglebone/README.md) | BeagleBone Black | Under Test |
| Bridgetek FT9xx | `PLATFORM_FT9XX` | [eve_arch_ft9xx](eve_arch_ft9xx/README.md) | FT90X and FT93X | Pass |
| Expressif ESP32 | `PLATFORM_ESP32` | [eve_arch_esp32](eve_arch_esp32/README.md) | SparkFun ESP32 Thing, ESP32-DevKitC | Pass |
| Infineon PSoc 6  | `PLATFORM_INFINEON_PSOC6` | [eve_arch_infineon](eve_arch_infineon/README.md) | CY8CPROTO-062S2-43439 | Pass |
| Microchip PIC18F | `PLATFORM_PIC` | [eve_arch_pic](eve_arch_pic/README.md) | PIC18F46K22 | Pass |
| NXP K64 | `PLATFORM_NXPK64` _(4)_  | [eve_arch_nxpk64](eve_arch_nxpk64/README.md) | FRDM K64F | Under Test |
| Raspberry Pi | `PLATFORM_RASPBERRYPI` | [eve_arch_rpi](eve_arch_rpi/README.md#hardware-raspberry-pi) | Raspberry Pi Model 0 to 5 | Pass |
| Raspberry Pi Pico (SDK and VS Code) | `PLATFORM_PICO_SDK` | [eve_arch_rpi](eve_arch_rpi/README.md#hardware-pico-sdk) | RP2040, RP2350 | Pass |
| ST STM32 (Keil) | `PLATFORM_STM32` | [eve_arch_stm32](eve_arch_stm32/README.md) | STM32F0308-DISCO | Pass |
| ST STM32Cube | `PLATFORM_STM32CUBE` | [eve_arch_stm32](eve_arch_stm32/README.md) | STM32F0308-DISCO, STM32F0DISCOVERY and MiniSTM32H7xx | Pass |
| TI MSP430 | `PLATFORM_MSP430` | [eve_arch_msp](eve_arch_msp/README.md) | MSP430G2553 | Pass |
| TI MSPM0 | `PLATFORM_MSPM0` _(4)_ | [eve_arch_msp](eve_arch_msp/README.md) | MSPM0G3519 | Under Test |
| Generic using libMPSSE | `USE_MPSSE` _(3)_ | [eve_libmpsse](eve_libmpsse/README.md) | FT4232H and FT232H | Pass |
| Generic using libFT4222 | `USE_FT4222` _(3)_ | [eve_libft4222](eve_libft4222/README.md) | FT4222H | Pass |
| Generic using EVE Emulator | `PLATFORM_EMULATOR` | [eve_emulator](eve_emulator/README.md) | Windows 11 | Pass |

- (1) Key for Test Status
  - Pass: Has been compiled with the latest toolchains and run on hardware across EVE generations.
  - Under Test: Compiles with the latest toolchain but hardware testing is ongoing.
- (2) The Arduino port uses the build-in `ARDUINO` macro from the Arduino IDE and toolchain.
- (3) The macro must be set to a value rather than just be defined. This is the index of the FT4222H or MPSSE device to use when the USB is scanned.
- (4) Using the EVE `INT#` line for coprocessor completion is not supported. 

For most parts a generic variant of the device has been chosen. The specific device variant is shown in the table above.

> **Note:** The Raspberrry Pi and BeagleBone Black ports are based on Linux builds and are suitable for most embedded Linux platforms by modifying the GPIO pins and device names to match the CPU and board package.

### External Libraries

The `external` directory contains third-party libraries and dependencies required by specific ports.

Where practical, these dependencies are included as Git submodules so that the required external source or library files can be obtained alongside EVE-MCU-Dev without being maintained directly within this repository.

Currently, the `external/ftdi_libraries` submodule provides dependencies used by the `eve_libft4222` and `eve_libmpsse` ports.

### Pin Mapping Support

There are 2 levels of support for updating pins for EVE communication:
- SPI pins:  SCLK, MISO, MOSI
- GPIO pins: CS#, PD# and INT#

The support is available through preprocessor macros that can be set either in the `EVE_config.h` file or in the build script or environment. 

Macros have the following names:
- SPI SCLK:  `EVE_PIN_SCLK`
- SPI MOSI:  `EVE_PIN_MOSI`
- SPI MISO:  `EVE_PIN_MISO`
- CS#: `EVE_PIN_CS`
- PD#: `EVE_PIN_PD`
- INT#: `EVE_PIN_INT`

The following platforms may modify the pin groups as per the following table:

| Port Name | Platform Macro | SPI Pin Group | GPIO Pin Group|
| --- | --- | --- | --- | 
| Arduino | `ARDUINO` | No | Yes |
| BeagleBone | `PLATFORM_BEAGLEBONE` | No | Yes |
| Bridgetek FT9xx | `PLATFORM_FT9XX` | No | Yes |
| Expressif ESP32 | `PLATFORM_ESP32` | Yes _1_ | Yes |
| Infineon PSoc 6  | `PLATFORM_INFINEON_PSOC6` | Yes | Yes |
| Microchip PIC18F | `PLATFORM_PIC` | No | No _2_ |
| NXP K64 | `PLATFORM_NXPK64` | No | No _2_ |
| Raspberry Pi | `PLATFORM_RASPBERRYPI` | No | Yes |
| Raspberry Pi Pico (SDK and VS Code) | Yes _3_ | Yes |
| ST STM32 (Keil) | `PLATFORM_STM32` | Yes _3_ _4_ | Yes _4_ |
| ST STM32Cube | `PLATFORM_STM32CUBE` | Yes _3_ _4_ | Yes _4_ |
| TI MSP430 | `PLATFORM_MSP430` | No | Yes _5_ |
| TI MSPM0 | `PLATFORM_MSPM0` | No | Yes _6_ |
| Generic using libMPSSE | `USE_MPSSE` _(3)_ |  No | No |
| Generic using libFT4222 | `USE_FT4222` _(3)_ | No | No |
| Generic using EVE Emulator | `PLATFORM_EMULATOR` | N/A | N/A |

- _1_: The pins may be remapped through the GPIO matrix which may limit throughput. Default pins for the SPIM for the original ESP32 are used. Consider changing to the dedicated pins on newer versions of ESP32.
- _2_: The GPIO pins are set using bitmasks in registers and is not suitable for this method of changing the pins.
- _3_: There are a limited number of pins which support each SPI signal.
- _4_: Configuration must be done through the STM32CubeMX program.
- _5_: The notation `BIT_x` is used and all pins must be on port 1.
- _6_: The CCS 20 configuration program must be used to change the pins.