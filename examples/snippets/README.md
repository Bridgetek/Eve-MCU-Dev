# EVE-MCU-Dev Example Code Snippets

[Back](../README.md)

The `snippets` directory contains code that is used in the examples for the EVE-MCU-Dev code. The code can be included in example projects to extend functionality.

## Contents

- [Utilities](#Utilities)
  - [Calibration Utility](#calibration-utility)
  - [Touch Detection Utility](#touch-detection-utility)
  - [Tag Reading Utility](#tag-reading-utility)
- [Controls](#Controls)
  - [Arcs](#arcs)
  - [Fonts](#fonts)
  - [Sound](#sound)
- [Widgets](#widgets)
  - [Seven Segment LED Widget](#seven-segment-led-widget)
  - [Dialogs Widget](#dialogs-widget)
- [Dials](#dials)
  - [Flight Control Widgets](#flight-control-widgets)
  - [Compass Widgets](#compass-widgets)
  - [Submarine Control Widgets](#submarine-control-widgets)
- [Maths](#maths)
  - [Trigonometry using Furmans](#trigonometry-using-furmans)
- [Platform Specific Snippets](#platform-specific-snippets)
  - [Calibration Persistent Storage](#calibration-persistent-storage)
  - [Platform Timing](#platform-timing)

## Utilities

### Calibration Utility

This utility can be used to calibrate the touch screen automatically.

If a supported panel is setup in [EVE_config.h](../../include/EVE_config.h) then a standard pre-configured touchscreen matrix is used. Currently `DP_IDM21R` and `DP-1561-01A` panels are supported. 

The [Calibration Persistent Storage](#calibration-persistent-storage) snippet provides the platform-specific functions required to store and retrieve calibration data. This allows previously obtained calibration settings to be reused when the application is restarted.

The structure `struct touchscreen_calibration` contains six 32-bit transformation values and a 32-bit validation key.

> **Note:** Capacitive touch screens can not detect a touch that is present at startup. Therefore for capacitive panels no touch will be detected when a program starts until a new touch even occurs. Resistive panels can detect touches that are present at startup.

_Header File:_

   `#include "snippets/touch.h"`

_Source File:_

   `snippets/touch.c`

_Calling format:_

   `int eve_calibrate(void)`

_Parameters:_

-   N/A

_Returns:_

-   **int** - zero if the calibration has been successful or non-zero if it fails. 

_Example:_

```c
eve_calibrate();
```

### Touch Detection Utility

This utility can be used to detect any touch on the screen. It does not return the touch TAG.

_Header File:_

   `#include "snippets/touch.h"`

_Source File:_

   `snippets/touch.c`

_Calling format:_

   `int eve_key_detect(void)`

_Parameters:_

-   N/A

_Returns:_

-   **int** - zero if the screen is not pressed, non-zero if there is any touch detected. 

_Example:_

```c
eve_key_detect();
```

### Tag Reading Utility

This utility can be used to detect any touch on the screen and return the tag associated with the touch point.

_Header File:_

   `#include "snippets/touch.h"`

_Source File:_

   `snippets/touch.c`

_Calling format:_

   `int eve_read_tag(uint8_t *tag)`

_Parameters:_

-   **tag**: Tag value of currently pressed point on screen.

_Returns:_

-   **int** - zero if the screen is not pressed, non-zero if there is any touch detected. 

_Example:_

```c
uint8_t tag_val = 0;
if (eve_read_tag(&tag_val))
{
   // Screen is pressed, action the tag stored in tag_val
}
```
## Controls

In this snippets folder you will find code that can be used to help with low level functions on the EVE devices. 

| Snippet | Description |
| --- | --- |
| [arcs](#Arcs) | Arcs control code |
| [fonts](#Fonts) | Fonts helper code |
| [sounds](#Sounds) | Sound Synthesiser helper code |

### Arcs

The arcs snippet will draw a smooth arc using blending and stencilling. An optional gauge method allows the positioning of a marker to indicate where a marker is placed on the arc. This can be used for user interface purposes.

_Header File:_

   `#include "snippets/controls/arcs.h"`

_Source File:_

   `snippets/controls/arcs.c`

#### arc_simple

Draw a simple arc, specifying the width of the arc and the start and end positions.

_Calling format:_

   `void arc_simple(int16_t x, int16_t y, uint16_t r0, uint16_t r1, uint16_t a0, uint16_t a1);`

_Parameters:_

-    **x**, **y**: Location of centre of the arc (in pixels).
-    **r0**: Inner radius of the arc (in pixels).
-    **r1**: Outer radius of the arc (in pixels).
-    **a0**: Angle clockwise from the bottom of the circle for the start of the arc (in furmans).
-    **a1**: Angle clockwise from the bottom of the circle for the end of the arc (in furmans).

#### arc_simple_gauge

Draw a simple arc with a gauge marker, specifying the width of the arc and the start and end positions.

_Calling format:_

   `void arc_simple_gauge(int16_t x, int16_t y, uint16_t r0, uint16_t r1, uint16_t a0, uint16_t a1, uint16_t val);`

_Parameters:_

-    **x**, **y**: Location of centre of the arc (in pixels).
-    **r0**: Inner radius of the arc (in pixels).
-    **r1**: Outer radius of the arc (in pixels).
-    **a0**: Angle clockwise from the bottom of the circle for the start of the arc (in furmans).
-    **a1**: Angle clockwise from the bottom of the circle for the end of the arc (in furmans).
-    **val**: Angle of gauge marker clockwise from the bottom of the circle (in furmans).

### Fonts

The fonts snippet can provide more information on built-in and custom fonts allowing for font sizes and spacing to be used in calculations. 

Information about a font is cached in a structure passed by the calling program. This can then be used to find the required information about a font.

_Header File:_

   `#include "snippets/controls/fonts.h"`

_Source File:_

   `snippets/controls/fonts.c`

#### font_getmax

Get the highest font handle available on the EVE device. This will differ over each generation of EVE device.

_Calling format:_

   `uint8_t font_getmax(void);`

_Parameters:_

-  N/A

_Returns:_

-   **uint8_t** - The maximum number of fonts supported by the EVE device.

_Examples:_

```c
#include "snippets/controls/fonts.h"

uint8_t maxfont = font_getmax();
```

#### font_getromptr

Get a pointer, as an EVE memory address, to a font which resides in ROM. This must be one of the built-in fonts in the EVE device. 

_Calling format:_

   `uint32_t font_getromptr(uint8_t fontnumber);`

_Parameters:_

-  **fontnumber**: The handle of the built-in font to find the memory address of.

_Returns:_

-   **uint32_t** - The EVE memory address of the built-in font.

_Examples:_

```c
#include "snippets/controls/fonts.h"

uint32_t fontptr = font_getromptr(16);
```

#### font_getfontinforom

Initialise a cache structure with information about a built-in ROM font. The structure is used in subsequent calls to the font functions.

_Calling format:_

   `void font_getfontinforom(struct eve_font_cache *cache, uint8_t fontnumber);`

_Parameters:_

-  **cache**: Structure fill with cached information about the font. This is used when calling further functions in this file to find the font information.
-  **fontnumber**: The handle of the built-in font from which to initialise the cache structure.

_Examples:_

```c
#include "snippets/controls/fonts.h"
#define CLOCK_FONT 21

struct eve_font_cache clockfont;
font_getfontinforom(&clockfont, CLOCK_FONT);
```

#### font_getfontinforom

Initialise a cache structure with information about a built-in ROM font. The structure is used in subsequent calls to the font functions.

_Calling format:_

   `void font_getfontinfocustom(struct eve_font_cache *cache, uint8_t fontnumber, uint32_t fontptr, uint8_t first_character);`

_Parameters:_

-  **cache**: Structure fill with cached information about the font. This is used when calling further functions in this file to find the font information.
-  **fontnumber**: The handle of the custom font from which to initialise the cache structure.
-  **fontptr**: Pointer to the custom font in RAM_G.
-  **first\_character**: First character defined in the font. See CMD_SETFONT.

_Examples:_

```c
#include "snippets/controls/fonts.h"
#define DIGITAL_FONT 12

struct eve_font_cache clockfont;
font_getfontinfocustom(&clockfont, DIGITAL_FONT, 0x1000, 32);
```

#### font_getheight/font_getwidth

Get the width or height of the maximum extent of a character in the cached font.

_Calling format:_

   `uint16_t font_getheight(struct eve_font_cache *cache);`
   `uint16_t font_getwidth(struct eve_font_cache *cache);`

_Parameters:_

-  **cache**: The cache structure which has been initialised with the font information.

_Returns:_

-   **uint16_t** - The width of height of the largest character in the font.

_Examples:_

```c
#include "snippets/controls/fonts.h"
#define DIGITAL_FONT 12

struct eve_font_cache clockfont;
font_getfontinfocustom(&clockfont, DIGITAL_FONT, 0x1000, 32);

uint16_t fontw = font_getwidth(&clockfont);
```

#### font_getcharwidth

Get the visible width of a single character in the cached font. This can be used for proportional spacing of letters on the display.

_Calling format:_

   `uint16_t font_getcharwidth(struct eve_font_cache *cache, uint8_t ch);`

_Parameters:_

-  **cache**: The cache structure which has been initialised with the font information.
-  **ch**: The character to find the proportional spaced width of.

_Returns:_

-   **uint16_t** - The width of the character.

_Examples:_

```c
#include "snippets/controls/fonts.h"
#define DIGITAL_FONT 12

struct eve_font_cache clockfont;
font_getfontinfocustom(&clockfont, DIGITAL_FONT, 0x1000, 32);

uint16_t fontw_w = font_getcharwidth(&clockfont, 'w');
```

### Sound

The sounds snippet can play the built-in sounds from the audio subsystem.

_Header File:_

   `#include "snippets/controls/sound.h"`

_Source File:_

   `snippets/controls/sound.c`

#### sound_enable

Enable sound generation from the audio synthesizer on the EVE device.

_Calling format:_

   `void sound_enable(void);`

_Parameters:_

-  N/A

_Examples:_

```c
#include "snippets/controls/sound.h"

sound_enable();
sound_click();
```

#### sound_set_volume

Enable sound generation from the audio synthesizer on the EVE device.

_Calling format:_

   `void sound_set_volume(uint8_t volume)`

_Parameters:_

-  **volume**: 0-255 value representing the synthesizer playback volume.

_Examples:_

```c
#include "snippets/controls/sound.h"

sound_enable();
sound_set_volume(127); // set 50% volume
```

#### sound_is_playing

Dtermine whether the EVE audio synthesizer is playing a sound.

_Calling format:_

   `int sound_is_playing();`

_Parameters:_

-  N/A

_Returns:_

-   **int** - Non-zero if a sound is currently being played.

_Examples:_

```c
#include "snippets/controls/sound.h"

sound_enable();
sound_click();
while (sound_is_playing()) {};
sound_clack();
```

#### sound_mute

Mute sound generation of the audio synthesizer on the EVE device.

_Calling format:_

   `void sound_mute(void);`

_Parameters:_

-  N/A

_Examples:_

```c
#include "snippets/controls/sound.h"

sound_enable();
sound_click();
while (sound_is_playing()) {};
sound_mute();
```

#### sound_silence

Play silence with the audio synthesizer on the EVE device.

_Calling format:_

   `void sound_silence(void);`

_Parameters:_

-  N/A

_Examples:_

```c
#include "snippets/controls/sound.h"

sound_enable();
sound_silence();
```

#### sound_play

Play a note with the audio synthesizer on the EVE device.

_Calling format:_

   `void sound_play(uint8_t sound, uint8_t note);`

_Parameters:_

-  **sound**: The synthesizer voice to use for the note.
-  **note**: A note to play when the synthesizer voice allows. 

_Examples:_

```c
#include "snippets/controls/sound.h"

sound_enable();
sound_play(SOUND_ORGAN, NOTE_C3);
Sleep(1);
sound_play(SOUND_SILENCE, NOTE_C3);
sound_mute();
```

#### sound_click/sound_clack

Play a click or a clack with the audio synthesizer on the EVE device.

_Calling format:_

   `void sound_click(void);`
   `void sound_clack(void);`

_Parameters:_

-  N/A

#### sound_chimes/sound_bell/sound_pip

Play a note with the audio synthesizer on the EVE device.

_Calling format:_

   `void sound_chimes(uint8_t note);`
   `void sound_bell(uint8_t note);`
   `void sound_pip(uint8_t note);`

_Parameters:_

-  **note**: A note to play when the synthesizer voice allows. 

## Widgets

The widget snippets draw complex items on the display. They are usually comprised of several primitives to make the final result. There is source code for widgets in the directory:

| Snippet | Description |
| --- | --- |
| [dialogs](#Dialogs-Widget) | Dialogs (Message Box & Tooltip) code |
| [sevenseg](#Seven-Segment-LED-Widget) | Seven Segement LED code |

### Dialogs Widget

This file provides two dialogs widgets which can be used draw message boxes or tooltips on the screen. The messagebox will render in one of 5 locations on the screen based upon the selected options. The tooltip can positioned on the screen as required using input variables. Both widgets will be displayed with a 3D effect by default, take an input font handle, and message string. Options are available to render the widgets flat, and their colour can be set by preceding CMD_FGCOLOUR call, while the text colour can be set similarly with a COLOR_RGB call.

_Header File:_

   `#include "snippets/widgets/dialogs.h"`

_Source File:_

   `snippets/widgets/dialogs.c`

#### messagebox

_Calling format:_

   `void messagebox(int16_t font, uint16_t options, const char *message);`

_Parameters:_

-   **font**: Font to be used for the text in the messagebox.
-   **options**: Options for rendering position and style. 
-   **message**: Text string to display in the messagebox.

_Examples:_

```c
#include "snippets/widgets/dialogs.h"

messagebox(27, 0, "message");
```

#### tooltip

_Calling format:_

   `void tooltip(int16_t x, int16_t y, int16_t font, uint16_t options, const char *message);`

_Parameters:_

-    **x**, **y**: Location of top left of the tooltip widget (in pixels).
-    **font**: Font to be used for the text in the tooltip.
-    **options**: Options for rendering position and style. 
-    **message**: Text string to display in the tooltip.

_Examples:_

```c
#include "snippets/widgets/dialogs.h"

tooltip(100, 100, 27, 0, "message");
```

#### textsize

_Calling format:_

   `void textsize(uint16_t font, uint16_t options, const char *message, uint16_t *w, uint16_t *h);`

_Parameters:_

-    **font**: Font to be used for the text in the tooltip.
-    **options**: Options for rendering position and style. 
-    **message**: Text string to display in the tooltip.
-    **w**, **h**: Returned values containing width and height in pixels.

_Examples:_

```c
#include "snippets/widgets/dialogs.h"
uint16_t w, h;
textsize(27, 0, "message", &w, &h);
```

### Seven Segment LED Widget (sevensegment)

This widget will simulate a 7 segment LED display. Active LEDs will be drawn in the foreground colour and inactive ones as the background. The digit to be displayed is sent in the range 0-16. For values 0 to 9 the decimal number is shown, for 10 to 15 the letters 'a' to 'f' are shown for hexadecimal displays, and for 16 a dash '-' is displayed.

![Seven Segment LEDs](docs/segment123.png)

_Header File:_

   `#include "snippets/widgets/sevenseg.h"`

_Source File:_

   `snippets/widgets/sevenseg.c`

_Calling format:_

   `void sevensegment(int16_t x, int16_t y, uint16_t size, uint16_t digit, uint32_t fgcolour, uint32_t bgcolour);`

_Parameters:_

-   **x**, **y**: Location of top left of the seven segment LED widget (in pixels).
-   **size**: Size of a segment of the seven segment LED widget (in pixels).
-   **digit**: Number to display on seven segment LED. 
-   **fgcolour**: RGB colour for active segment.
-   **bgcolour**: RGB colour for inactive segment.

_Example:_

```c
#include "snippets/widgets/sevenseg.h"

void drawLED(void){
    // Draw a seven segment LED with bright red ON segments and dark red OFF segments
    sevensegment(200, 100, 90, int(number%10), 0xff0000, 0x200000);
}
```

## Dials

This directory contains skeuomorphic dials.

| Snippet | Description |
| --- | --- |
| [flight_controls](#flight-control-widgets) | Flight control widgets code |
| [compass_controls](#compass-widgets) | Compass widgets code |
| [sub_controls](#submarine-control-widgets) | Submarine control widgets code |

### Flight Control Widgets

These widgets will simulate an aeroplane altitude indicator and attitude indicator. The file has both indicators included.

Both widgets require the [Trigonometry using Furmans](#Trigonometry-using-Furmans) utility to be compiled with the application.

#### Flight Control Altitude Indicator (altwidget)

This is a simulation of an altitude indicator. It reads from zero to 10000 feet. It has 2 hands measuring thousands and hundreds of feet.

The altitude is specified in the call. It is clamped to 0 to 10000 feet as a real-life altitude indicator would.

![Altitude Indicator](docs/altitude.png)

_Header File:_

   `#include "snippets/dials/flight_controls.h"`

_Source File:_

   `snippets/dials/flightalt.c`

_Calling format:_

   `void altwidget(int16_t x, int16_t y, uint16_t radius, int alt);`

_Parameters:_

-   **x**, **y**: Location of centre of the indicator (in pixels).
-   **radius**: Radius of the widget dial (in pixels).
-   **alt**: Altitude to render.

_Example:_

```c
#include "snippets/dials/flight_controls.h"

altwidget(300, 300, 200, 4382);
```

#### Flight Control Attitude Indicator (attwidget)

This is a simulation of an attitude indicator. It displays pitch, roll and climb.

The pitch, roll and climb are specified in the call and are in furmans. The range of pitch and climb must be between 0xc000 furmans (-90 degrees) and 0x4000 (+90 degrees). Roll may be between 0x8000 (-180 degrees) and 0x7fff (+180 degrees). 

![Attitude Indicator](docs/attitude.png)

_Header File:_

   `#include "snippets/dials/flight_controls.h"`

_Source File:_

   `snippets/dials/flightatt.c`

_Calling format:_

   `void attwidget(int16_t x, int16_t y, uint16_t radius, int pitch, int climb, int roll);`

_Parameters:_

-   **x**, **y**: Location of centre of the indicator (in pixels).
-   **radius**: Radius of the widget dial (in pixels).
-   **pitch**: Pitch angle in furmans.
-   **climb**: Climb angle in furmans.
-   **roll**: Roll angle in furmans.

_Example:_

```c
#include "snippets/dials/flight_controls.h"

attwidget(300, 300, 200, 0x1000, 0xe000, 0xd000);
```

### Compass Widgets

These widgets will simulate an compass.

These widgets require the [Trigonometry using Furmans](#Trigonometry-using-Furmans) utility to be compiled with the application.

#### compass_binnacle

This is a simulation of a binnacle mounted compass. It portrays a top-down view of a rotating compass.

![Binnacle Compass](docs/compass_binnacle.png)

_Header File:_

   `#include "snippets/dials/compass_controls.h"`

_Source File:_

   `snippets/dials/compass_binnacle.c`

_Calling format:_

   `void compass_binnacle(int32_t x, int32_t y, uint16_t radius, uint16_t options, int16_t heading);`

_Parameters:_

-   **x**, **y**: Location of the centre of the indicator (in pixels).
-   **radius**: Radius of the indicator (in pixels).
-   **options**: Rendering options for the indicator.
-   **heading**: Compass bearing to point to North.

_Options:_

- `OPT_COMPASS_BEZEL` Draw the bezel on the compass widgets.
- `OPT_COMPASS_TRANSPARENT` Draw the compass widgets transparently.

_Example:_

```c
#include "snippets/dials/compass_controls.h"

compass_binnacle(300, 300, 250, OPT_COMPASS_BEZEL, 127);
```

#### compass_bulkhead

This is a simulation of a binnacle mounted compass. It portrays a side-on view of a rotating compass.

![Bulkhead Compass](docs/compass_bulkhead.png)

_Header File:_

   `#include "snippets/dials/compass_controls.h"`

_Source File:_

   `snippets/dials/compass_bulkhead.c`

_Calling format:_

   `void compass_bulkhead(int32_t x, int32_t y, uint16_t radius, uint16_t options, int16_t heading);`

_Parameters:_

-   **x**, **y**: Location of the centre of the indicator (in pixels).
-   **radius**: Radius of the indicator (in pixels).
-   **options**: Rendering options for the indicator.
-   **heading**: Compass bearing to point to North.

_Options:_

- `OPT_COMPASS_BEZEL` Draw the bezel on the compass widgets.
- `OPT_COMPASS_TRANSPARENT` Draw the compass widgets transparently.
- `OPT_COMPASS_BULKHEAD_RECT` Draw a rectangular bulkhead compass widget.
- `OPT_COMPASS_BULKHEAD_USE_FONT` Use a built-in font for directions on the bulkhead compass widget rather than using lines.

_Example:_

```c
#include "snippets/dials/compass_controls.h"

compass_bulkhead(300, 300, 250, OPT_COMPASS_BULKHEAD_RECT | OPT_COMPASS_TRANSPARENT, 127);
```

### Submarine Control Widgets

These widgets will simulate an submarine depth indicator.

These widgets require the [Trigonometry using Furmans](#Trigonometry-using-Furmans) utility to be compiled with the application.

#### Submarine Depth Indicator (sub_depth)

This is a simulation of a depth indicator. It reads from zero showing an indicator pointing at a scaled depth.

The depth and the viewing window is specified in the call. A scaling factor is used for both the depth and the viewing window.

![Depth Indicator](docs/sub_depth.png)

_Header File:_

   `#include "snippets/dials/sub_controls.h"`

_Source File:_

   `snippets/dials/sub_depth.c`

_Calling format:_

   `void sub_depth(int32_t x, int32_t y, uint16_t width, uint16_t height, uint16_t options, int16_t depth, int16_t visible);`

_Parameters:_

-   **x**, **y**: Location of the top left of the indicator (in pixels).
-   **width**, uint16_t **height**: Width and height of the indicator (in pixels).
-   **options**: Rendering options for the indicator.
-   **depth**: Depth to render. Scaled by SUB_UNITS_SCALE.
-   **visible**: Depth range visible in the indicator. Scaled by SUB_UNITS_SCALE.

_Options:_

- `OPT_SUB_BEZEL` Draw the bezel on the submarine widgets.
- `OPT_SUB_TRANSPARENT` Draw the submarine widgets transparently.

_Example:_

```c
#include "snippets/dials/sub_controls.h"

sub_depth(300, 300, 150, 400, OPT_SUB_BEZEL, 382 * SUB_UNITS_SCALE, 50 * SUB_UNITS_SCALE);
```

## Maths

| Snippet | Description |
| --- | --- |
| [trig_furman](#Trigonometry-using-Furmans) | Furman Trigonometry |

### Trigonometry using Furmans

A utility is provided to perform trigonometry using angles in furmans rather than degrees or radians. 

The return value is an `int16_t` format ranging from -0x8000 to +0x7fff or when cast as a `uint16_t` from 0x0000 to 0xffff.

_Header File:_

   `#include "snippets/maths/trig_furman.h"`

_Source File:_

   `snippets/maths/trig_furman.c`

_Calling format:_

   `int16_t sin_furman(uint16_t furman16);`
   `int16_t cos_furman(uint16_t furman16);`

_Parameters:_

-   **angle**: Angle in furmans

_Example:_

```c
uint16_t scale = sin_furman(0xd000);
```

#### Trigonometry Furman Macros

Macros are provided to turn degrees into furmans and vice versa. Care needs to be taken as the accuracy in degrees is integer which is much less than the accuracy of furmans.

_Calling format:_

   `FURMAN2DEG(furman);`
   `DEG2FURMAN(degrees);`

_Parameters:_

-   **furman**: Angle in furmans
-   **degrees**: Angle in degrees

_Example:_

```c
int16_t angle = DEG2FURMAN(0x4000); // angle = 90
```

#### Trigonometry Circle Macros

Macros are provided to turn a radius and degrees/furmans into components for X and Y vector. 
> **Note:** that the return value is signed.

_Calling format:_

   `CIRC_X(radius, furman);`
   `CIRC_X_DEG(radius, degrees);`
   `CIRC_Y(radius, furman);`
   `CIRC_Y_DEG(radius, degrees);`

_Parameters:_

-   **radius**: Radius of vector
-   **furman**: Angle in furmans
-   **degrees**: Angle in degrees

_Example:_

```c
// angle = 45
int16_t vx = CIRC_X(0x2000); 
int16_t vy = CIRC_Y(0x2000); 
```

## Platform Specific Snippets

The `platform` directory contains snippets which provide common interfaces to platform-specific functionality. These allow example applications to utilise platform services without requiring changes to the common application code.

| Snippet | Description |
| --- | --- |
| [calib](platform/calib.h) | Touchscreen calibration persistent storage |
| [platform_time](platform/platform_time.h) | Platform timing utility |

The appropriate source files should be included in the project according to the target platform and build environment. Only one active implementation of each platform function should be included in a build.

### Calibration Persistent Storage

The calibration snippet provides a common interface for storing and retrieving touchscreen calibration data using the non-volatile storage available on the target platform.

The storage method is selected by the `CALIBRATION_STORAGE` definition in `calib.h`, based on the target platform and build environment. This definition can be overridden to select an alternative supported storage method or disable persistent storage using `CALIBRATION_STORAGE_NONE`.

The functions are called by the `eve_calibrate()` utility in `touch.c`. If valid calibration data cannot be retrieved, touchscreen calibration is performed and the resulting data is stored if persistent storage is available.

Where a predefined touchscreen transformation matrix is available for the configured display panel, the calibration storage functions are not called.

_Header File:_

`#include "snippets/platform/calib.h"`

_Source Files:_

`snippets/platform/calib_*.c` or `snippets/platform/calib_*.cpp`

#### platform_calib_init

Initialise the platform's calibration storage mechanism.

_Calling format:_

`int8_t platform_calib_init(void);`

_Parameters:_

-  N/A

_Returns:_

- **int8_t** - Zero if calibration storage is available, non-zero otherwise.

#### platform_calib_read

Retrieve previously stored touchscreen calibration data.

_Calling format:_

`int8_t platform_calib_read(void *calib, uint32_t len);`

_Parameters:_

- **calib**: Pointer to the buffer in which the calibration data is to be read.
- **len**: Size of the calibration data in bytes.

_Returns:_

- **int8_t** - Zero if the data was successfully read, non-zero otherwise.

#### platform_calib_write

Write touchscreen calibration data to persistent storage.

_Calling format:_

`int8_t platform_calib_write(void *calib, uint32_t len);`

_Parameters:_

- **calib**: Pointer to the calibration data to be stored.
- **len**: Size of the calibration data in bytes.

_Returns:_

- **int8_t** - Zero on success, non-zero on failure.

> **Note:** Where persistent storage is disabled, `calib_none.c` provides placeholder implementations of the calibration storage functions. Initialisation and read operations indicate that storage is unavailable, whilst write operations return zero without storing any data.

> **Note:** Applications using non-volatile memory for calibration storage should ensure that the storage area is reserved and does not overlap program memory or other application data. Where appropriate, this may require modifications to the linker script or memory configuration.

### Platform Timing

The platform timing snippet provides a common interface for obtaining a millisecond time value from the target platform.

This can be used for measuring elapsed time, implementing timeouts, controlling animation rates and scheduling periodic updates without requiring platform-specific timing functions in the common application code.

Header File:

`#include "snippets/platform/platform_time.h"`

Source Files:

`snippets/platform/platform_time.c` or `snippets/platform/platform_time.cpp`

The appropriate source file should be selected according to the build environment. Both files must not provide an implementation of `platform_get_time()` within the same build.

#### platform_get_time

Obtain the current platform time in milliseconds.

_Calling format:_

`uint32_t platform_get_time(void);`

_Parameters:_

-  N/A

_Returns:_

- **uint32_t** - Platform time in milliseconds, or zero on platforms where timing is not supported.

Example:

```c
uint32_t last_update = platform_get_time();

while (1)
{
    if ((platform_get_time() - last_update) >= 1000u)
    {
        last_update = platform_get_time();

        // Perform periodic update.
    }
}
```

> **Note:** The returned value is a 32-bit unsigned integer and will wrap approximately every 49.7 days on a continuously running millisecond counter. Elapsed time should be calculated using unsigned subtraction to accommodate this behaviour.

> **Note:** The returned value is intended for relative timing measurements and does not represent an absolute date or time.
