# EVE-MCU-Dev for NXPK64

The port for NXPK64 comprises the MCU connected to the EVE device via the SPI bus. The NXPK64 device manages the EVE device SPI bus. 

## Hardware

The NXPK64 port was developed using a FRDM K64F. The NXPK64 module can be connected via short wires to the corresponding signals of an EVE module. Please reference the FRDM K64F Datasheet for more information.

### Connection to EVE

| FRDM K64F Name | FRDM K64F Pin | EVE Signal | Colour in Figure |
| --- | --- | --- | --- |
| SCK | J6 5 | SCK | Brown 🟫 |
| MOSI | J6 6 | MOSI | Red 🟥 |
| MISO | J6 7 | MISO | Orange 🟧 |
| CS Port D4 | J6 4 | CS# | Yellow 🟨 |
| N/A | N/A | INT# _(1)_ | Green 🟩 |
| Port B20 | J6 3 | PD# | Blue 🟦 |
| 5V | J3 10 | 5V | Purple 🟪 |
| GND | J6 1 | GND | Black ⬛ |

- (1) The INT# line is not required for operation unless `EVE_COPRO_METHOD` macro is set with `EVE_COPRO_INT` in the configuration for EVE-MCU-Dev, or the application requires access to the INT# signal.

Ensure that the power supply from the FRDM K64F module is capable of also powering the EVE board. If using third-party modules which may consume more current, a separate power connection to the EVE module could be used, with the grounds of the FRDM K64F and EVE modules common to both power sources.

### GPIO

The PD# and CS# pins are setup as GPIO output pins with a "Low" output and no pull ups or pull downs, as they are controlled by software. 

The INT# pin is setup as a GPIO input with no pull ups or pull downs.

### SPI

The following table shows the SPI transfer frequencies for the NXPK64 port:

| Initialisation Phase | Runtime |
| --- | --- |
| 1 MHz | 1 MHz |

The SPI bus frequency is not increased for runtime on the NXPK64.
This can be changed if required in an application to suit the application.

The SPI CS# pin is controlled by software using GPIOs. 

## Files

| File | Function |
| --- | --- |
| [EVE_MCU_NXP.c](EVE_MCU_NXP.c) | MCU layer interface for interface setup, higher level read/writes, endian conversions, PD# pin control, INT# detection. |

## Compilation

The "platform" macro `PLATFORM_NXPK64` must be set to enable this port. All other platform macros must be undefined.

## Example Software

Please refer to the [NXPK64 Simple example](../../examples/simple/NXP_K64/README.md) for instructions on using the port in an EVE-MCU-Dev project.
