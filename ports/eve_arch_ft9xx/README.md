# EVE-MCU-Dev Ports for Bridgetek FT9XX

[Back](../README.md)

The port for FT9XX comprises the MCU connected to the EVE device via the SPI bus. The FT9XX device manages the EVE device SPI bus. Both the FT90X and FT93X range of devices are supported.

## Requirements 

| Requirement | Details | 
| --- | --- | 
| Host operating system | Windows/Linux |
| Application architecture | ft32-elf |
| Build environment | VSCode with Bridgetek FT9xx, CMake-compatible toolchain | 
| Platform definition | `PLATFORM_FT9XX` |
| Other | None |

## Hardware

The FT9XX port was developed using a board from the MM900EV1B series along with the UMFTPD2A debug and programming module. 

### Connection to EVE

The MM900EVxB modules can be attached directly to the rear of some modules (such as ME812A-WH50R, ME813A-WH50C, ME817EV modules and MM930Lite) or be connected via short wires to the corresponding signals if using a different EVE module.

| FT90X Pin | FT93X Pin | MM900EVxB Name | MM900EVxB Pin | EVE Signal |
| --- | --- | --- | --- | --- |
| 27 | 34 | SPIM_SCK | J2 Pin 1 / CN12 Pin 3 | SCK |
| 29 | 36 | SPIM_MOSI | J2 Pin 4 / CN12 Pin 7 | MOSI |
| 30 | 35 | SPIM_MISO | J2 Pin 3 / CN12 Pin 6 | MISO |
| 28 | 30 | SPIM_SS0 | J2 Pin 2 / CN12 Pin 8 | CS# |
| 43 | 15 | PWD# | J2 Pin 13 / CN12 Pin 10 | PD# |
| 42 | 14 | INT# _(1)_| J2 Pin 14 / CN12 Pin 9 | INT# |
| - | - | VDD_5V | J2 Pin 10 | 5V |
| - | - | GND | J2 Pin 12 / CN12 Pin 11 | GND |

- (1) The INT# line is not required for operation unless `EVE_COPRO_METHOD` macro is set with `EVE_CORPO_INT` in the configuration for EVE-MCU-Dev, or the application requires access to the INT# signal.

Ensure that the power supply from the FT9XX module is capable of also powering the EVE board. If using third-party modules which may consume more current, a separate power connection to the EVE module could be used, with the grounds of the FT9XX and EVE modules common to both power sources.

An MM930Lite board can be connected to an EVE board using the through board connector as in the following picture.

![MM930Lite Wiring Picture](../../docs/mm930lite.png)

### GPIO

The GPIO pins can be changed by setting the following preprocessor macros:

- CS#: `EVE_PIN_CS`
- PD#: `EVE_PIN_PD`
- INT# `EVE_PIN_INT`

The PD# and CS# pins are setup as GPIO output pins with a "Low" output and no pull ups or pull downs, as they are controlled by software. 

The INT# pin is setup as a GPIO input with no pull ups or pull downs.

### SPI

The following table shows the SPI transfer frequencies for the FT9xx port:

| Initialisation Phase | Runtime |
| --- | --- |
| 12.5 MHz | 12.5 MHz |

The SPI CS# pin is controlled by software using GPIOs. 

## Files

| File | Function |
| --- | --- |
| [EVE_MCU_FT9XX.c](EVE_MCU_FT9XX.c) | MCU layer interface for interface setup, higher level read/writes, endian conversions, PD# pin control, INT# detection. |

## Compilation

The "platform" macro `PLATFORM_FT9XX` must be set to enable this port. All other platform macros must be undefined.

For example in the compiler command line the following would be a parameter to the compiler to select the Beaglebone port.

```console
-DPLATFORM_FT9XX
```

In a CMake recipe the compile definition would be:

```cmake
add_compile_definitions(PLATFORM_FT9XX)
```

The CMake recipes for FT9XX are a unique format so there is no recipe to include for this port.

## Software

Please refer to the [FT9xx Simple example](../../examples/simple/FT900/README.md) for instructions on using the hardware library in an EVE-MCU-Dev project.
