/**
 * @file eve_example.c
 * @brief IDM2040-21R temperature dial demonstration with an interactive
 *        arc gauge and animated temperature readout.
 */
/*
 * ============================================================================
 * (C) Copyright,  Bridgetek Pte. Ltd.
 * ============================================================================
 *
 * This source code ("the Software") is provided by Bridgetek Pte Ltd
 * ("Bridgetek") subject to the licence terms set out
 * http://brtchip.com/BRTSourceCodeLicenseAgreement/ ("the Licence Terms").
 * You must read the Licence Terms before downloading or using the Software.
 * By installing or using the Software you agree to the Licence Terms. If you
 * do not agree to the Licence Terms then do not download or use the Software.
 *
 * Without prejudice to the Licence Terms, here is a summary of some of the key
 * terms of the Licence Terms (and in the event of any conflict between this
 * summary and the Licence Terms then the text of the Licence Terms will
 * prevail).
 *
 * The Software is provided "as is".
 * There are no warranties (or similar) in relation to the quality of the
 * Software. You use it at your own risk.
 * The Software should not be used in, or for, any medical device, system or
 * appliance. There are exclusions of Bridgetek liability for certain types of loss
 * such as: special loss or damage; incidental loss or damage; indirect or
 * consequential loss or damage; loss of income; loss of business; loss of
 * profits; loss of revenue; loss of contracts; business interruption; loss of
 * the use of money or anticipated savings; loss of information; loss of
 * opportunity; loss of goodwill or reputation; and/or loss of, damage to or
 * corruption of data.
 * There is a monetary cap on Bridgetek's liability.
 * The Software may have subsequently been amended by another user and then
 * distributed by that other user ("Adapted Software").  If so that user may
 * have additional licence terms that apply to those amendments. However, Bridgetek
 * has no liability in relation to those amendments.
 * ============================================================================
 */

/* INCLUDES ************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* Include EVE-MCU-Dev library API layer and other required headers */
#include "eve_example.h"

#if !defined(EVE_MODULE) || (EVE_MODULE != EVE_IDM204021R)
#error "This example is IDM2040-21R specific, and does not support any other EVE modules."
#endif // EVE_MODULE

/* MACROS **************************************************************************/

#ifndef MAX
#define MAX(x, y) (((x) > (y)) ? (x) : (y))
#endif

#ifndef MIN
#define MIN(x, y) (((x) < (y)) ? (x) : (y))
#endif

// Obtain the platform time in milliseconds for timestamped debug output
#define GET_TIME() ((unsigned long)platform_get_time())

/* CONSTANTS ***********************************************************************/

// Limit the simulator to a single iteration of the main loop
#if defined(SOFTWARE_SIMULATOR)
#define LOOP 0
#else
#define LOOP 1
#endif

/* Temperature configuration */

// Permitted temperature range (degrees Celsius)
static const int temperature_min = 0;
static const int temperature_max = 30;

/* Screen geometry */

// Set pixel precision to 1/16th of a pixel on EVE1
#define PIX_PRECISION 16

// Centre of the display
static const uint16_t centre_x = EVE_DISP_WIDTH / 2;
static const uint16_t centre_y = EVE_DISP_HEIGHT / 2;

// Calculate the outer arc radius for a diameter of 90% of the display width
#define ARC_RADIUS_OUTER ((EVE_DISP_WIDTH * 90u) / 200u)

// Inner and outer arc radii
static const uint16_t arc_radius_outer = ARC_RADIUS_OUTER;
static const uint16_t arc_radius_inner = (ARC_RADIUS_OUTER * 70u) / 100u;

// Arc start and end angles in furmans
static const uint16_t arc_start = DEG2FURMAN(60);
static const uint16_t arc_end = DEG2FURMAN(300);

/* Animation configuration */

// Arc fill animation step per screen update
// Adjust this value to alter the speed of the arc fill and number scrolling
static const int32_t arc_fill_step = 256;

// Vertical gap between scrolling numbers
static const int32_t readout_gap = 24;

/* Touch */

// Arc tag for touch tracking
static const uint8_t arc_touch_tag = 10;

// Background and inactive area tags
static const uint8_t background_tag = 100;
static const uint8_t inactive_tag = 255;

// Screen coordinate value when no touch is present
#define TOUCH_SCREEN_NO_TOUCH 0x80008000u

/* Serial communication */

// Select the serial interface used for temperature communication
static const IDM2040_21R_SERIAL_PORT serial_port = IDM2040_21R_RS485;

// Configure the serial interface baud rates
static const uint32_t uart_baud = 9600;
static const uint32_t rs485_baud = 9600;

/* LOCAL VARIABLES ****************************************************************/

/* Temperature state */

// Application temperature values (degrees Celsius)
static int temperature_set = 0;
static int temperature_current = 0;

// Select whether to display the set or current temperature
static bool show_set_temperature = false;

/* Input state */

// IDM2040-21R push-button state
static bool button_pressed = false;

// Touch tag and pen-down/pen-up detection
static uint8_t tag_val = 0;
static uint8_t last_tag_val = 0;
static uint8_t pen_down_tag = 0;
static uint8_t pen_up_tag = 0;

/* Screen state */

// Screen update flag
static bool screen_render = false;

// Normalised current temperature fill and animation target (0 to 65535)
static uint16_t arc_fill = 0;
static uint16_t arc_fill_target = 0;

// Scrolling temperature number readout position
static int32_t readout_position = 0;

/* Static screen content */

// RAM_G location and size of the generated static display list
static uint32_t static_screen_location = 0;
static uint32_t static_screen_size = 0;

/* FUNCTIONS ***********************************************************************/

/* Application logic */

/**
 * @brief Convert a temperature within the permitted range to an arc value.
 *
 * @param temperature Temperature in degrees Celsius.
 * @return Normalised arc value (0 to 65535).
 */
static uint16_t temperature_to_arc_value(int temperature)
{
    return (uint16_t)(((uint32_t)(temperature - temperature_min) * 65535u) /
                      (temperature_max - temperature_min));
}

/**
 * @brief Update the selected set temperature and display its value.
 *
 * @param temperature Requested set temperature in degrees Celsius.
 */
static void update_set_temperature(int temperature)
{
    // Limit the temperature to the permitted range
    temperature = MAX(temperature_min, MIN(temperature_max, temperature));

    // Update the set temperature if required
    if (temperature != temperature_set)
    {
        temperature_set = temperature;

        // Keep the set temperature visible after adjustment unless the button is pressed
        if (!button_pressed)
            show_set_temperature = true;

        // Request a screen update
        screen_render = true;
    }
}

/**
 * @brief Update the current temperature and its arc fill target.
 *
 * @param temperature Current measured or simulated temperature in degrees Celsius.
 */
static void update_current_temperature(int temperature)
{
    // Limit the temperature to the permitted range
    temperature = MAX(temperature_min, MIN(temperature_max, temperature));

    // Update the current temperature if required
    if (temperature != temperature_current)
    {
        temperature_current = temperature;
        arc_fill_target = temperature_to_arc_value(temperature_current);
        screen_render = true;
    }
}

/**
 * @brief Update the scrolling temperature readout and synchronise its
 *        position with the arc fill when displaying the current temperature.
 *
 * @details Scroll towards the set temperature during user adjustment,
 *          display it immediately whilst the button is pressed, and
 *          follow the arc fill animation when displaying the current
 *          temperature.
 *
 * @param font Pointer to the font asset properties structure.
 */
static void update_temperature_readout(const EVE_ASSET_PROPS *font)
{
    const int32_t spacing = font->Height + readout_gap;
    const int32_t temperature_range = temperature_max - temperature_min;

    int32_t position;

    if (button_pressed)
    {
        // Immediately display the set temperature without scrolling
        position = (temperature_set - temperature_min) * spacing;
    }
    else if (!show_set_temperature)
    {
        // Synchronise the readout with the current temperature arc fill
        if (arc_fill != arc_fill_target)
        {
            position = (int32_t)(((uint32_t)arc_fill * temperature_range *
                                spacing + 32767u) / 65535u);
        }
        else
        {
            // Ensure exact numerical alignment when the animation is complete
            position = (temperature_current - temperature_min) * spacing;
        }
    }
    else
    {
        // Select the temperature to display
        const int temperature = show_set_temperature ?
                                temperature_set : temperature_current;

        // Calculate the minimum scrolling step relative to the arc fill step
        const int32_t min_step = MAX(1, (int32_t)(
            ((uint32_t)arc_fill_step * temperature_range *
             spacing + 32767u) / 65535u));

        // Limit the maximum scrolling step to maintain visible movement
        const int32_t max_step = MAX(1, spacing / 2);

        // Calculate the target scrolling position
        const int32_t target = (temperature - temperature_min) * spacing;

        // Calculate the signed remaining distance
        const int32_t remaining = target - readout_position;
        const int32_t distance = (remaining < 0) ? -remaining : remaining;

        // Calculate the scrolling speed based on the remaining distance
        const int32_t readout_step = MIN(max_step, MAX(min_step, distance / 12));

        // Limit the step to prevent overshooting the target
        const int32_t step = MIN(readout_step, distance);

        // Update the position in the direction of the temperature change
        position = readout_position + ((remaining < 0) ? -step : step);
    }

    // Update the readout position if required
    if (position != readout_position)
    {
        readout_position = position;
        screen_render = true;
    }
}

/**
 * @brief Animate the arc fill towards the current temperature and request
 *        a screen update when required.
 */
static void animate_arc_fill(void)
{
    // No update required if the target has been reached
    if (arc_fill == arc_fill_target)
        return;

    // Calculate the remaining change in fill value
    int32_t fill_delta = (int32_t)arc_fill_target - arc_fill;

    // Limit the change in fill value per update
    fill_delta = MAX(-arc_fill_step, MIN(arc_fill_step, fill_delta));

    // Update the arc fill
    arc_fill = (uint16_t)((int32_t)arc_fill + fill_delta);

    // Request a screen update
    screen_render = true;
}

/* Input handling */

/**
 * @brief Process rotary encoder and button inputs, updating the set
 *        temperature and simulating the current temperature on button release.
 * @return true if the set temperature has been confirmed by releasing
 *         the push-button, otherwise false.
 */
static bool check_encoder_button_input(void)
{
    int encoder_delta = 0;
    int button_value = IDM2040_21R_BUTTON_NONE;

    // Read the rotary encoder
    encoder_read(&encoder_delta);

    // Update the set temperature
    if (encoder_delta)
        update_set_temperature(temperature_set + encoder_delta);

    // Read the button
    button_read(&button_value);

    // Update the button state
    if (button_value == IDM2040_21R_BUTTON_PRESS ||
        button_value == IDM2040_21R_BUTTON_RELEASE)
    {
        button_pressed = (button_value == IDM2040_21R_BUTTON_PRESS);

        // Select the temperature displayed by the readout
        show_set_temperature = button_pressed;

        // Simulate the current temperature reaching the selected set temperature
        // when the button is released
        if (!button_pressed)
            update_current_temperature(temperature_set);

        // Request a screen update
        screen_render = true;
    }

    // Indicate whether the set temperature has been confirmed
    return (button_value == IDM2040_21R_BUTTON_RELEASE);
}

/**
 * @brief Configure and enable EVE touch conversion complete interrupts.
 * @details Configures the active-low EVE INT# signal to indicate the
 *          completion of a touch sensing cycle.
 * @note Call after the initial screen has been rendered.
 *       Requires EVE_MANAGE_INTERRUPTS to be defined.
 */
static void touch_interrupt_init(void)
{
    EVE_DEBUG_PRINTF("[%lu ms] Initialising EVE touch interrupts...\n",
                     GET_TIME());

    // Disable the EVE interrupt output during configuration
    EVE_LIB_MemWrite8(EVE_REG_INT_EN, 0);

    // Enable touch conversion complete interrupts only
    EVE_LIB_MemWrite8(EVE_REG_INT_MASK, EVE_INT_CONVCOMPLETE);

    // Clear pending touch conversion complete interrupt flags
    EVE_LIB_GetInterrupt(EVE_INT_CONVCOMPLETE);

    // Enable the EVE INT# output
    EVE_LIB_MemWrite8(EVE_REG_INT_EN, 1);

    EVE_DEBUG_PRINTF("[%lu ms] EVE touch interrupts enabled.\n",
                     GET_TIME());
}

/**
 * @brief Process touchscreen input and update the set temperature
 *        using the rotary arc tracker.
 * @details Processes touch input following an EVE touch conversion
 *          complete interrupt. Screen coordinates are used to determine
 *          physical contact independently of the touch tag lookup.
 *          Pen-down and pen-up tag transitions are detected before
 *          filtering background and inactive touch regions.
 * @note The pen-down tag is retained until release. The pen-up tag is
 *       retained until processed by the application or a new tagged
 *       touch begins.
 * @note Rotary tracking requires the initial touch to occur on the arc
 *       and the current touch tag to remain within the arc region.
 */
static void check_touch_input(void)
{
    // Check for a touch conversion complete interrupt
    const bool touch_interrupt = (EVE_LIB_Int() == 0) &&
                                 EVE_LIB_GetInterrupt(EVE_INT_CONVCOMPLETE);

    // Only process touch input following a completed touch conversion
    if (!touch_interrupt)
        return;

    EVE_DEBUG_PRINTF("[%lu ms] Touch interrupt detected.\n", GET_TIME());

    // Determine whether physical contact is present independently of the touch tag
    const bool touching =
        (EVE_LIB_MemRead32(EVE_REG_TOUCH_SCREEN_XY) != TOUCH_SCREEN_NO_TOUCH);

    // Read the touch tag whilst contact is maintained, otherwise force it to zero
    // to ensure pen-up detection even if the hardware touch tag has not updated
    tag_val = touching ? EVE_LIB_MemRead8(EVE_REG_TOUCH_TAG) : 0;

    // Preserve the previous tag whilst contact is maintained but the tag lookup
    // has not completed, preventing a false pen-up event
    if (touching && tag_val == 0)
        return;

    /* Check for pen up and pen down tags */

    // Check for pen down
    if ((last_tag_val == 0) && (tag_val != 0))
    {
        pen_down_tag = tag_val;
        pen_up_tag = 0;

        EVE_DEBUG_PRINTF("[%lu ms] Valid touch detected, tag: %u.\n",
                         GET_TIME(), (unsigned int)pen_down_tag);
    }

    // Check for pen up
    if ((last_tag_val != 0) && (tag_val == 0))
    {
        pen_up_tag = last_tag_val;
        pen_down_tag = 0;

        EVE_DEBUG_PRINTF("[%lu ms] Touch released, tag: %u.\n",
                         GET_TIME(), (unsigned int)pen_up_tag);
    }

    // Set last tag value
    last_tag_val = tag_val;

    // Ignore background and inactive touch regions
    if (tag_val == background_tag || tag_val == inactive_tag)
        return;

    /* Perform logic for the arc touch tracker */

    // Only process touch interactions initiated on and currently within the arc
    if ((pen_down_tag == arc_touch_tag) && (tag_val == arc_touch_tag))
    {
        // Read the rotary tracker register
        const uint32_t track_value = EVE_LIB_MemRead32(EVE_REG_TRACKER);

        // Ensure the tracker value belongs to the arc gauge
        if ((track_value & 0xFFFFu) != arc_touch_tag)
            return;

        // Extract the current touch angle in furmans
        const uint16_t touch_angle = (uint16_t)(track_value >> 16);

        // Calculate the total arc range and relative touch angle
        const uint16_t arc_range = (uint16_t)(arc_end - arc_start);
        const uint16_t arc_offset = (uint16_t)(touch_angle - arc_start);

        // Ignore touches outside the permitted arc range
        if (arc_range == 0 || arc_offset > arc_range)
            return;

        // Scale the touch angle to the nearest temperature value
        const int value = temperature_min +
            (int)(((uint32_t)arc_offset * (temperature_max - temperature_min) +
                   (arc_range / 2u)) / arc_range);

        // Update the set temperature when the calculated value changes
        if (value != temperature_set)
        {
            update_set_temperature(value);

            EVE_DEBUG_PRINTF("[%lu ms] Arc tracker updated set temperature, tag: %u, value: %d.\n",
                             GET_TIME(), (unsigned int)arc_touch_tag, value);
        }
    }
}

/* Serial communication */

/**
 * @brief Queue the selected set temperature for transmission on Core 1.
 * @note The temperature is transmitted as an ASCII string terminated
 *       with a carriage return and line feed.
 */
static void send_set_temperature(void)
{
    char data[16];

    // Convert the set temperature to an ASCII string
    const int length = snprintf(data, sizeof(data), "%d\r\n", temperature_set);

    // Validate the formatted string length
    if (length <= 0 || (size_t)length >= sizeof(data))
        return;

    // Queue the set temperature for transmission on Core 1
    if (serial_async_write(serial_port, (const uint8_t *)data, (size_t)length))
    {
        EVE_DEBUG_PRINTF("[%lu ms] Set temperature transmission queued on %s, value: %d\n",
                         GET_TIME(),
                         (serial_port == IDM2040_21R_UART) ? "UART" : "RS485",
                         temperature_set);
    }
    else
    {
        EVE_DEBUG_ERROR("[%lu ms] ERROR: Unable to queue set temperature transmission on %s.\n",
                        (serial_port == IDM2040_21R_UART) ? "UART" : "RS485",
                        GET_TIME());
    }
}

/**
 * @brief Process serial communication events received from Core 1.
 */
static void process_serial_events(void)
{
    SERIAL_EVENT event;

    // Process up to eight events per application iteration
    for (uint32_t i = 0; i < 8u && serial_async_get_event(&event); i++)
    {
        if (event.type == SERIAL_EVENT_TX_COMPLETE)
        {
            // Report the transmission result and any associated error flags
            if (event.success)
                EVE_DEBUG_PRINTF("[%lu ms] %s transmission complete.\n",
                                GET_TIME(),
                                event.port == IDM2040_21R_UART ? "UART" : "RS485");
            else
                EVE_DEBUG_ERROR("[%lu ms] ERROR: %s transmission failed: 0x%02lX.\n",
                                GET_TIME(),
                                event.port == IDM2040_21R_UART ? "UART" : "RS485",
                                (unsigned long)event.errors);
        }
        else if (event.type == SERIAL_EVENT_RX_DATA)
        {
            // Received data is not used currently the example.
            // A function could be implemented here to process external temperature
            // measurements, device responses or incoming control commands, e.g.:
            // process_serial_rx_data(event.port, event.data, event.length);
        }
        else if (event.type == SERIAL_EVENT_RX_ERROR)
        {
            // Report accumulated receive errors
            EVE_DEBUG_ERROR("[%lu ms] ERROR: %s receive error: 0x%02lX.\n",
                            GET_TIME(),
                            event.port == IDM2040_21R_UART ? "UART" : "RS485",
                            (unsigned long)event.errors);
        }
    }
}

/* Display List generation */

/**
 * @brief Render a gradient-filled arc gauge with a point indicator
 *        and optionally provide a gradient colour sampling address.
 *
 * @details The active and inactive sections of the arc are constructed
 *          using stencil masks and destination-alpha compositing. The
 *          active section is fully opaque, whilst the inactive section
 *          uses the supplied alpha value.
 *
 *          Angular stencil masks restrict rendering to the permitted arc
 *          range. Rounded endpoints and an indicator point with a shadow
 *          are incorporated into the alpha mask.
 *
 *          A preconfigured gradient bitmap is scaled horizontally to the
 *          full circle diameter and vertically to the rendered arc height.
 *          The bitmap is applied in a single draw operation using
 *          destination-alpha blending.
 *
 *          The RAM_G address of the gradient pixel at the selected
 *          sampling position can optionally be provided, allowing the
 *          corresponding colour to be applied to other graphical elements.
 *          The sampling position is selected by the caller and corresponds
 *          to either the active fill endpoint or the centre of the indicator
 *          point.
 *
 *          The sampling coordinates are transformed using the same bitmap
 *          scaling coefficients and offsets as rendering.
 *
 * @note The gradient bitmap must be loaded into RAM_G before calling
 *       this function, with valid asset properties and an allocated
 *       bitmap handle.
 * @note The gradient bitmap is scaled using the supplied bitmap
 *       dimensions and does not require a fixed size or aspect ratio.
 * @note Gradient colour sampling is currently supported for RGB565
 *       bitmaps only.
 *
 * @param x Centre X coordinate in pixels.
 * @param y Centre Y coordinate in pixels.
 * @param r0 Inner radius in pixels.
 * @param r1 Outer radius in pixels (maximum 255).
 * @param a0 Starting angle in furmans.
 * @param a1 Ending angle in furmans.
 * @param alpha Inactive section opacity (0 to 255).
 * @param bitmap Pointer to the RGB565 gradient bitmap asset properties.
 * @param[out] colour_sample_addr Pointer to receive the RAM_G address
 *                                of the selected RGB565 pixel for colour
 *                                sampling, or -1 if the gauge parameters
 *                                are invalid. Pass NULL to disable
 *                                colour sampling.
 * @param indicator_val Indicator position within the arc (0 to 65535).
 * @param fill_val Active fill position within the arc (0 to 65535).
 * @param sample_fill Select the fill endpoint rather than the indicator for colour sampling.
 */
static void arc_point_gauge(int16_t x, int16_t y,
                            uint16_t r0, uint16_t r1,
                            uint16_t a0, uint16_t a1,
                            uint8_t alpha, const EVE_ASSET_PROPS *bitmap,
                            int32_t *colour_sample_addr,
                            uint16_t indicator_val, uint16_t fill_val,
                            bool sample_fill)
{
    // Ensure valid radii
    if (r1 <= r0 || r1 > 255u)
        return;

    // Initialise the colour sampling address to an invalid address
    if (colour_sample_addr)
        *colour_sample_addr = -1;

    // Ensure valid bitmap properties
    if (!bitmap || !bitmap->Width || !bitmap->Height || !bitmap->Stride)
        return;

    // Calculate the arc range and reversal state
    int8_t reverse = 0;
    uint16_t range = (uint16_t)(a1 - a0);

    if (range & 0x8000u)
    {
        reverse = 1;
    }
    else if (range < 0x10u)
    {
        // Special case for equal or nearly equal angles
        range = 0xffffu;
        reverse = 1;
        a0 = a1;
    }

    const uint8_t full_circle = (range == 0xffffu);

    // Calculate the active fill range and angle
    const uint16_t active_range = ((uint32_t)fill_val * range) / 65536u;
    const uint16_t fill_angle = (uint16_t)(a0 + active_range);
    const uint8_t active_reverse = (active_range & 0x8000u) != 0;

    // Widget dimensions
    const uint16_t thickness = r1 - r0;
    const uint16_t indicator_size = thickness / 8;
    const uint16_t diameter = (r1 * 2) + 1;

    // Centre coordinates in vertex units
    const int32_t cx = (int32_t)x * PIX_PRECISION;
    const int32_t cy = (int32_t)y * PIX_PRECISION;

    // Radii
    const int32_t radius = (int32_t)r1 * PIX_PRECISION;
    const int32_t edge_radius = (int32_t)r1 * 2;
    const int32_t centreline_radius = (((int32_t)r0 + r1) * PIX_PRECISION) / 2;

    // Calculate the fixed arc endpoints
    const int16_t arc_start_x = (int16_t)(cx - CIRC_X(centreline_radius, a0));
    const int16_t arc_start_y = (int16_t)(cy + CIRC_Y(centreline_radius, a0));

    const int16_t arc_end_x = (int16_t)(cx - CIRC_X(centreline_radius, a1));
    const int16_t arc_end_y = (int16_t)(cy + CIRC_Y(centreline_radius, a1));

    // Calculate the active fill endpoint
    const int16_t fill_x = (int16_t)(cx - CIRC_X(centreline_radius, fill_angle));
    const int16_t fill_y = (int16_t)(cy + CIRC_Y(centreline_radius, fill_angle));

    // Calculate the fixed edge-strip coordinates
    const int16_t edge_start_x = (int16_t)(cx - (int32_t)CIRC_X(edge_radius, a0) * PIX_PRECISION);
    const int16_t edge_start_y = (int16_t)(cy + (int32_t)CIRC_Y(edge_radius, a0) * PIX_PRECISION);

    const int16_t edge_end_x = (int16_t)(cx - (int32_t)CIRC_X(edge_radius, a1) * PIX_PRECISION);
    const int16_t edge_end_y = (int16_t)(cy + (int32_t)CIRC_Y(edge_radius, a1) * PIX_PRECISION);

    // Point sizes are always specified in 1/16th pixel units
    const int32_t outer_point_size = (int32_t)r1 * 16;
    const int32_t inner_point_size = (int32_t)r0 * 16;
    const int32_t end_point_size = (int32_t)thickness * 8;

    //--------------------------------------------------------------------------
    // Calculate the gradient bitmap dimensions
    //--------------------------------------------------------------------------

    // Initially assume the full circle height
    int32_t min_y = cy - radius;
    int32_t max_y = cy + radius;

    if (!full_circle)
    {
        // Include the radius of the rounded endpoints
        min_y = MIN(arc_start_y, arc_end_y) - end_point_size;
        max_y = MAX(arc_start_y, arc_end_y) + end_point_size;

        // Include the top of the circle if the arc passes through 180 degrees
        if ((uint16_t)(0x8000u - a0) <= range)
            min_y = cy - radius;

        // Include the bottom of the circle if the arc passes through 0 degrees
        if ((uint16_t)(0u - a0) <= range)
            max_y = cy + radius;
    }

    // Gradient position
    const int32_t grad_x = (int32_t)x - r1;

    // Ensure valid gradient coordinates
    if (grad_x < 0 || min_y < 0)
        return;

    // Convert the vertical boundaries to pixel coordinates
    const int32_t grad_y = min_y / PIX_PRECISION;
    const int32_t grad_y_end = (max_y + PIX_PRECISION - 1) / PIX_PRECISION;

    // Gradient origin in vertex units
    const int32_t grad_vertex_x = grad_x * PIX_PRECISION;
    const int32_t grad_vertex_y = grad_y * PIX_PRECISION;

    // Gradient dimensions
    const uint16_t grad_width = diameter;
    const uint16_t grad_height = (uint16_t)(grad_y_end - grad_y + 1);

    // Convert the source bitmap dimensions to bitmap transformation units
    const int32_t bitmap_width = (int32_t)bitmap->Width * 256L;
    const int32_t bitmap_height = (int32_t)bitmap->Height * 256L;

    // Calculate the bitmap scaling coefficients
    const int32_t scale_x = bitmap_width / grad_width;
    const int32_t scale_y = bitmap_height / grad_height;

    // Compensate for integer scaling truncation
    const int32_t offset_x = (bitmap_width - (scale_x * grad_width)) / 2;
    const int32_t offset_y = (bitmap_height - (scale_y * grad_height)) / 2;

    // Initialise both angular stencil bits
    // Bit 0: Active angular section
    // Bit 1: Area already drawn by the arc (initially clear)
    // Bit 7: Area outside the arc
    const uint8_t initial_stencil =
        (active_reverse ? 0x01u : 0) |
        ((!full_circle && !reverse) ? 0x80u : 0);

    //--------------------------------------------------------------------------
    // Prepare the alpha and stencil buffers
    //--------------------------------------------------------------------------

    // Save graphics context
    EVE_SAVE_CONTEXT();

    // Scissor to size of widget
    EVE_SCISSOR_SIZE(grad_width, grad_height);
    EVE_SCISSOR_XY(grad_x, grad_y);

    // Disable colour channels
    EVE_COLOR_MASK(0, 0, 0, 1);

    // Clear stencil and colour buffers
    EVE_CLEAR_COLOR_A(0);
    EVE_CLEAR_STENCIL(initial_stencil);
    EVE_STENCIL_MASK(255);
    EVE_CLEAR(1, 1, 0);

    // Prevent alpha from restricting stencil operations
    EVE_COLOR_A(255);
    EVE_ALPHA_FUNC(EVE_TEST_ALWAYS, 0);

    // Set initial stencil function
    EVE_STENCIL_FUNC(EVE_TEST_ALWAYS, 0, 255);

    //--------------------------------------------------------------------------
    // Generate the angular stencil masks
    //--------------------------------------------------------------------------

    if (active_range || !full_circle)
    {
        // Disable colours and alpha for stencilling
        EVE_COLOR_MASK(0, 0, 0, 0);

        // Invert the stencil where the preceding shape is drawn
        EVE_STENCIL_OP(EVE_STENCIL_INVERT, EVE_STENCIL_INVERT);

        //----------------------------------------------------------------------
        // Generate the active angular mask
        //----------------------------------------------------------------------

        if (active_range)
        {
            // Use the complementary arc for ranges >= 180 degrees
            const uint16_t sector_start = active_reverse ? fill_angle : a0;
            const uint16_t sector_range = active_reverse ?
                (uint16_t)(0u - active_range) : active_range;

            // Calculate the dynamic fill edge-strip coordinates
            const int16_t edge_fill_x = (int16_t)(cx - (int32_t)CIRC_X(edge_radius, fill_angle) * PIX_PRECISION);
            const int16_t edge_fill_y = (int16_t)(cy + (int32_t)CIRC_Y(edge_radius, fill_angle) * PIX_PRECISION);

            // Select the edge-strip coordinates
            const int16_t start_x = active_reverse ? edge_fill_x : edge_start_x;
            const int16_t start_y = active_reverse ? edge_fill_y : edge_start_y;

            const int16_t end_x = active_reverse ? edge_start_x : edge_fill_x;
            const int16_t end_y = active_reverse ? edge_start_y : edge_fill_y;

            // Select bit 0 for the active angular mask
            EVE_STENCIL_MASK(0x01);

            // Use an edge strip from the right
            EVE_BEGIN(EVE_BEGIN_EDGE_STRIP_R);

            // Add vertices
            EVE_VERTEX2F(start_x, start_y);
            EVE_VERTEX2F((int16_t)cx, (int16_t)cy);
            EVE_VERTEX2F(end_x, end_y);

            // Add an intermediate stretcher point for arcs > 90 degrees
            if (sector_range > 0x4000u)
            {
                const uint16_t a_int = (uint16_t)(sector_start + 0x4000u);
                const int16_t int_x = (int16_t)(cx - (int32_t)CIRC_X(edge_radius, a_int) * PIX_PRECISION);
                const int16_t int_y = (int16_t)(cy + (int32_t)CIRC_Y(edge_radius, a_int) * PIX_PRECISION);

                EVE_VERTEX2F(int_x, int_y);
            }

            EVE_VERTEX2F(start_x, start_y);
        }

        //----------------------------------------------------------------------
        // Generate the angular cut-out mask
        //----------------------------------------------------------------------

        if (!full_circle)
        {
            // Use the complementary arc for ranges >= 180 degrees
            const uint16_t sector_start = reverse ? a1 : a0;
            const uint16_t sector_range = reverse ?
                (uint16_t)(0u - range) : range;

            // Select the pre-computed edge-strip coordinates
            const int16_t start_x = reverse ? edge_end_x : edge_start_x;
            const int16_t start_y = reverse ? edge_end_y : edge_start_y;

            const int16_t end_x = reverse ? edge_start_x : edge_end_x;
            const int16_t end_y = reverse ? edge_start_y : edge_end_y;

            // Select bit 7 for the angular cut-out mask
            EVE_STENCIL_MASK(0x80);

            // Use an edge strip from the right
            EVE_BEGIN(EVE_BEGIN_EDGE_STRIP_R);

            // Add vertices
            EVE_VERTEX2F(start_x, start_y);
            EVE_VERTEX2F((int16_t)cx, (int16_t)cy);
            EVE_VERTEX2F(end_x, end_y);

            // Add an intermediate stretcher point for arcs > 90 degrees
            if (sector_range > 0x4000u)
            {
                const uint16_t a_int = (uint16_t)(sector_start + 0x4000u);
                const int16_t int_x = (int16_t)(cx - (int32_t)CIRC_X(edge_radius, a_int) * PIX_PRECISION);
                const int16_t int_y = (int16_t)(cy + (int32_t)CIRC_Y(edge_radius, a_int) * PIX_PRECISION);

                EVE_VERTEX2F(int_x, int_y);
            }

            EVE_VERTEX2F(start_x, start_y);
        }

        // Re-enable alpha writes
        EVE_COLOR_MASK(0, 0, 0, 1);
    }

    //--------------------------------------------------------------------------
    // Construct the active and inactive outer-circle alpha masks
    //--------------------------------------------------------------------------

    // Use bit 1 to identify pixels already drawn
    // Preserve the angular stencil bits
    EVE_STENCIL_MASK(0x02);
    EVE_STENCIL_OP(EVE_STENCIL_KEEP, EVE_STENCIL_INVERT);

    // Write source alpha directly into the alpha buffer,
    // preserving fractional coverage at the outer edge
    EVE_BLEND_FUNC(EVE_BLEND_ONE, EVE_BLEND_ZERO);

    // Draw a point
    EVE_BEGIN(EVE_BEGIN_POINTS);

    // Set its size
    EVE_POINT_SIZE(outer_point_size);

    // Draw the fully opaque active section
    // Bit 0 must be set and bit 7 must be clear
    if (active_range)
    {
        EVE_STENCIL_FUNC(EVE_TEST_EQUAL, 0x01, 0x81);
        EVE_VERTEX2F((int16_t)cx, (int16_t)cy);
    }

    // Draw the lower-alpha inactive section
    // Both bit 0 and bit 7 must be clear
    EVE_STENCIL_FUNC(EVE_TEST_EQUAL, 0x00, 0x81);

    if (alpha != 255)
        EVE_COLOR_A(alpha);

    EVE_VERTEX2F((int16_t)cx, (int16_t)cy);

    //--------------------------------------------------------------------------
    // Remove the inner circle from the alpha buffer
    //--------------------------------------------------------------------------

    if (alpha != 255)
        EVE_COLOR_A(255);

    // Only modify pixels already drawn by the outer circles
    EVE_STENCIL_OP(EVE_STENCIL_KEEP, EVE_STENCIL_KEEP);
    EVE_STENCIL_FUNC(EVE_TEST_EQUAL, 0x02, 0x02);

    // Remove from alpha buffer
    EVE_BLEND_FUNC(EVE_BLEND_ZERO, EVE_BLEND_ONE_MINUS_SRC_ALPHA);

    // Set point size
    EVE_POINT_SIZE(inner_point_size);

    // Draw point
    EVE_VERTEX2F((int16_t)cx, (int16_t)cy);

    //--------------------------------------------------------------------------
    // Draw the rounded ends and active fill point
    //--------------------------------------------------------------------------

    if (!full_circle || active_range)
    {
        // Configure the rounded points for the active section
        // Set bit 1 to identify pixels already drawn
        EVE_STENCIL_FUNC(EVE_TEST_ALWAYS, 0x02, 0x02);
        EVE_STENCIL_OP(EVE_STENCIL_KEEP, EVE_STENCIL_REPLACE);

        // Add to alpha buffer
        EVE_BLEND_FUNC(EVE_BLEND_ONE, EVE_BLEND_ONE_MINUS_SRC_ALPHA);

        // Set point size
        EVE_POINT_SIZE(end_point_size);

        // Starting point
        if (!full_circle)
        {
            EVE_VERTEX2F(arc_start_x, arc_start_y);
        }

        // Rounded point at the end of the active fill
        if (active_range)
        {
            EVE_VERTEX2F(fill_x, fill_y);
        }

        // Inactive endpoint
        if (!full_circle)
        {
            // Only draw where the arc has not already been drawn
            EVE_STENCIL_FUNC(EVE_TEST_EQUAL, 0x00, 0x02);
            EVE_STENCIL_OP(EVE_STENCIL_KEEP, EVE_STENCIL_INVERT);

            if (alpha != 255)
                EVE_COLOR_A(alpha);

            // Draw point
            EVE_VERTEX2F(arc_end_x, arc_end_y);

            if (alpha != 255)
                EVE_COLOR_A(255);
        }
    }

    //--------------------------------------------------------------------------
    // Draw the value indicator and its shadow
    //--------------------------------------------------------------------------

    // Calculate the indicator angle independently of the active fill
    const uint16_t indicator_angle =
        (uint16_t)(a0 + (((uint32_t)indicator_val * range) / 65536u));

    // Reuse the fill coordinates if the angles are identical
    const int16_t indicator_x = (indicator_angle == fill_angle) ?
        fill_x : (int16_t)(cx - CIRC_X(centreline_radius, indicator_angle));

    const int16_t indicator_y = (indicator_angle == fill_angle) ?
        fill_y : (int16_t)(cy + CIRC_Y(centreline_radius, indicator_angle));

    // Use the active stencil value (bit 1) for the indicator
    EVE_STENCIL_FUNC(EVE_TEST_ALWAYS, 0x02, 0x02);
    EVE_STENCIL_OP(EVE_STENCIL_KEEP, EVE_STENCIL_KEEP);

    // Remove the shadow area from the alpha buffer
    EVE_BLEND_FUNC(EVE_BLEND_ZERO, EVE_BLEND_ONE_MINUS_SRC_ALPHA);

    // Set indicator shadow size
    EVE_POINT_SIZE(((thickness / 2) + indicator_size) * 16);

    // Draw point
    EVE_VERTEX2F(indicator_x, indicator_y);

    // Add the indicator point to the alpha buffer
    EVE_STENCIL_OP(EVE_STENCIL_KEEP, EVE_STENCIL_REPLACE);
    EVE_BLEND_FUNC(EVE_BLEND_ONE, EVE_BLEND_ONE_MINUS_SRC_ALPHA);

    // Set point size
    EVE_POINT_SIZE((thickness / 3) * 16);

    // Draw indicator point
    EVE_VERTEX2F(indicator_x, indicator_y);

    //--------------------------------------------------------------------------
    // Apply the gradient to the complete alpha-composited arc
    //--------------------------------------------------------------------------

    // Both sections use the same gradient, so no stencil selection
    // is required when applying the colours
    EVE_STENCIL_OP(EVE_STENCIL_KEEP, EVE_STENCIL_KEEP);
    EVE_STENCIL_FUNC(EVE_TEST_ALWAYS, 0, 255);

    // Enable RGB writes whilst preserving the alpha mask
    EVE_COLOR_MASK(1, 1, 1, 0);

    // Preserve the bitmap colours
    EVE_COLOR_RGB(255, 255, 255);
    EVE_COLOR_A(255);

    // Blend the gradient bitmap into the shape using the
    // previously constructed alpha mask
    EVE_BLEND_FUNC(EVE_BLEND_DST_ALPHA, EVE_BLEND_ONE_MINUS_DST_ALPHA);

    // Configure the gradient bitmap
    EVE_BITMAP_HANDLE(bitmap->Handle);
    EVE_BITMAP_SOURCE(bitmap->RAM_G_Start);
    EVE_BITMAP_LAYOUT(bitmap->Format, bitmap->Stride, bitmap->Height);
    EVE_CELL(0);

    // Set the bitmap rendering dimensions
    EVE_BITMAP_SIZE(EVE_FILTER_NEAREST, EVE_WRAP_BORDER, EVE_WRAP_BORDER, grad_width, grad_height);

    // Scale the bitmap horizontally and vertically
    EVE_BITMAP_TRANSFORM_A(scale_x);
    EVE_BITMAP_TRANSFORM_B(0);
    EVE_BITMAP_TRANSFORM_C(offset_x);
    EVE_BITMAP_TRANSFORM_D(0);
    EVE_BITMAP_TRANSFORM_E(scale_y);
    EVE_BITMAP_TRANSFORM_F(offset_y);

    // Begin bitmaps
    EVE_BEGIN(EVE_BEGIN_BITMAPS);

    // Draw the gradient bitmap
    EVE_VERTEX2F((int16_t)grad_vertex_x, (int16_t)grad_vertex_y);

    // End drawing
    EVE_END();

    //--------------------------------------------------------------------------
    // Restore the graphics context
    //--------------------------------------------------------------------------

    EVE_RESTORE_CONTEXT();

    //--------------------------------------------------------------------------
    // Determine the gradient colour sampling address for external use
    //--------------------------------------------------------------------------

    if (colour_sample_addr && bitmap->Format == EVE_FORMAT_RGB565)
    {
        // Select the active fill endpoint or the indicator point
        const int16_t sample_x = sample_fill ? fill_x : indicator_x;
        const int16_t sample_y = sample_fill ? fill_y : indicator_y;

        // Calculate the sampling position relative to the gradient bitmap
        const int32_t local_x = (int32_t)sample_x - grad_vertex_x;
        const int32_t local_y = (int32_t)sample_y - grad_vertex_y;

        // Transform the sampling position into bitmap pixel coordinates
        const int32_t bitmap_x =
            ((local_x * scale_x) + (offset_x * PIX_PRECISION)) /
            (256 * PIX_PRECISION);

        const int32_t bitmap_y =
            ((local_y * scale_y) + (offset_y * PIX_PRECISION)) /
            (256 * PIX_PRECISION);

        // Restrict the sampling coordinates to the bitmap dimensions
        const uint16_t pixel_x = MAX(0, MIN((int32_t)bitmap->Width - 1, bitmap_x));
        const uint16_t pixel_y = MAX(0, MIN((int32_t)bitmap->Height - 1, bitmap_y));

        // Provide the RAM_G address of the RGB565 pixel so its colour
        // can be sampled and applied to other graphical elements
        *colour_sample_addr = (int32_t)(bitmap->RAM_G_Start +
                                        ((uint32_t)pixel_y * bitmap->Stride) +
                                        ((uint32_t)pixel_x * 2u));
    }
}

/**
 * @brief Configure a ring-shaped touch region and rotary tracker for the
 *        arc gauge, with a 10-pixel outer radius tolerance and a 20-pixel
 *        inner radius tolerance.
 *
 * @note inactive_tag (255) must be reserved and ignored by the touch input handler.
 */
static void add_arc_tracker(void) {

    // Add a touch tracker to the arc gauge
    // Save graphics context
    EVE_SAVE_CONTEXT();

    // Disable colour and alpha buffer writes
    EVE_COLOR_MASK(0, 0, 0, 0);

    // Enable tagging
    EVE_TAG_MASK(1);
    // Draw points
    EVE_BEGIN(EVE_BEGIN_POINTS);

    // Set desried touch tag
    EVE_TAG(arc_touch_tag);
    // Set size larger that outer radii
    EVE_POINT_SIZE((arc_radius_outer + 10) * 16);
    // Draw the outer tagged circle
    EVE_VERTEX2F(centre_x * PIX_PRECISION, centre_y * PIX_PRECISION);

    // Overwrite the inner circle with an unused tag
    EVE_TAG(inactive_tag);
    // Set size larger that outer radii
    EVE_POINT_SIZE((arc_radius_inner - 20) * 16);
    // Draw the inner circle
    EVE_VERTEX2F(centre_x * PIX_PRECISION, centre_y * PIX_PRECISION);

    // Add a rotary tracker at the centre of the gauge
    EVE_CMD_TRACK(centre_x, centre_y, 1, 1, arc_touch_tag);

    // Restore Grpahics contexg
    EVE_RESTORE_CONTEXT();
}

/**
 * @brief Render a vertically scrolling number readout using the supplied
 *        font, moving upwards for increasing values and downwards for
 *        decreasing values.
 *
 * @param font Pointer to the font asset properties structure.
 */
static void add_temperature_readout(const EVE_ASSET_PROPS *font)
{
    // Calculate the readout dimensions and scrolling interval
    const uint16_t width = font->Width * 2;
    const uint16_t height = font->Height;
    const int32_t spacing = height + readout_gap;

    // Calculate the lower numerical value and scrolling offset
    const int value = temperature_min + (readout_position / spacing);
    const int32_t offset = readout_position % spacing;

    // Calculate the vertical positions of the two consecutive numbers
    const int16_t current_y = (int32_t)centre_y - offset;
    const int16_t next_y = current_y + spacing;

    // Save graphics context
    EVE_SAVE_CONTEXT();

    // Restrict rendering to the readout area
    EVE_SCISSOR_XY(centre_x - (width / 2), centre_y - (height / 2));
    EVE_SCISSOR_SIZE(width, height);

    // Draw the lower numerical value
    EVE_CMD_NUMBER(centre_x, current_y, font->Handle, EVE_OPT_CENTER, value);

    // Draw the higher numerical value whilst scrolling
    if (offset)
    {
        EVE_CMD_NUMBER(centre_x, next_y, font->Handle, EVE_OPT_CENTER, value + 1);
    }

    // Restore graphics context
    EVE_RESTORE_CONTEXT();
}

/**
 * @brief Generate the static screen components and store the resulting
 *        display list in RAM_G for subsequent screen updates.
 *
 * @param ram_g_start Starting RAM_G address for the static display list.
 *
 * @return true if the static display list was successfully allocated,
 *         otherwise false.
 */
static bool generate_static_screen_contents(uint32_t ram_g_start)
{
    EVE_DEBUG_PRINTF("[%lu ms] Generating static screen components...\n", GET_TIME());

    // FT800 RAM_G capacity
    const uint32_t ram_g_size = EVE_RAM_G_SIZE;

    static_screen_size = 0;

    // Validate the supplied RAM_G address
    if (ram_g_start >= ram_g_size)
        return false;

    // Align the static display list to a 4-byte boundary
    static_screen_location = (ram_g_start + 3u) & ~3u;

    // Begin a new co-processor list
    EVE_LIB_BeginCoProList();
    EVE_CMD_DLSTART();

    // Clear the display
    EVE_CLEAR_COLOR_RGB(0, 0, 0);
    EVE_CLEAR_TAG(background_tag);
    EVE_CLEAR(1, 1, 1);

    // Configure the font
    EVE_BITMAP_HANDLE(custom_font_asset.Handle);
    EVE_BITMAP_SOURCE(custom_font_asset.Source);
    EVE_BITMAP_LAYOUT(custom_font_asset.Format, custom_font_asset.Stride,
                      custom_font_asset.Height);
    EVE_BITMAP_SIZE(EVE_FILTER_NEAREST, EVE_WRAP_BORDER, EVE_WRAP_BORDER,
                    custom_font_asset.Width, custom_font_asset.Height);
    EVE_CMD_SETFONT(custom_font_asset.Handle, custom_font_asset.RAM_G_Start);

    // Disable tagging for ordinary graphics primitives
    EVE_TAG_MASK(0);

    // Background gradient
    EVE_CMD_GRADIENT(0, 0, 0x000000, EVE_DISP_WIDTH, EVE_DISP_HEIGHT, 0x0006FF);

    // Draw shadow for temperature readout
    EVE_COLOR_RGB(0, 0, 0); // black
    EVE_COLOR_A(100); // semi alpha
    // Use a point
    EVE_BEGIN(EVE_BEGIN_POINTS);
    // Set size
    EVE_POINT_SIZE((arc_radius_inner / 2) * 16);
    // Draw point
    EVE_VERTEX2F(centre_x * PIX_PRECISION, centre_y * PIX_PRECISION);
    // End drawing
    EVE_END();

    // Add a touch tracker for the arc gauge
    add_arc_tracker();

    // Add labels
    // Set colour and alpha
    EVE_COLOR_RGB(255, 255, 255); // White
    EVE_COLOR_A(255); 

    // Add main label
    EVE_CMD_TEXT(centre_x, (centre_y + ((arc_radius_inner*3)/4)), 29, EVE_OPT_CENTER, "Temperature (C)");

    // Add informational label
    EVE_CMD_TEXT(centre_x, (centre_y + arc_radius_inner), 27, EVE_OPT_CENTERX, "Push button to set temperature");

    // Complete the co-processor list without displaying it
    EVE_LIB_EndCoProList();
    EVE_LIB_AwaitCoProEmpty();

    // Determine the generated display list size
    const uint32_t size = EVE_LIB_MemRead32(EVE_REG_CMD_DL);

    // Validate the display list size and ensure sufficient RAM_G is available
    if (!size || (size & 3u) ||
        size > EVE_RAM_DL_SIZE ||
        static_screen_location >= ram_g_size ||
        size > (ram_g_size - static_screen_location))
    {
        EVE_DEBUG_ERROR("[%lu ms] ERROR: Invalid static screen allocation.\n", GET_TIME());
        return false;
    }

    static_screen_size = size;

    // Copy the generated display list from RAM_DL to RAM_G
    EVE_LIB_BeginCoProList();
    EVE_CMD_MEMCPY(static_screen_location, EVE_RAM_DL, static_screen_size);
    EVE_LIB_EndCoProList();
    EVE_LIB_AwaitCoProEmpty();

    EVE_DEBUG_PRINTF("[%lu ms] Static screen -> RAM_G: %lu -> %lu (%lu bytes)\n",
                     GET_TIME(),
                     (unsigned long)static_screen_location,
                     (unsigned long)(static_screen_location + static_screen_size),
                     (unsigned long)static_screen_size);

    EVE_DEBUG_PRINTF("[%lu ms] Done.\n", GET_TIME());

    return true;
}

/**
 * @brief Generate and render the display list, including the set temperature
 *        indicator, current temperature fill and scrolling temperature readout.
 */
static void render_screen_update(void)
{

    // Begin a new co-processor list
    EVE_LIB_BeginCoProList();
    // Begin a display list
    EVE_CMD_DLSTART();

    // Append the previously generated static screen components
    EVE_CMD_APPEND(static_screen_location, static_screen_size);

    // RAM_G address from which to obtain the readout gradient colour
    int32_t arc_colour_sample_addr = -1;

    // Convert the set temperature to the normalised arc indicator position
    const uint16_t arc_value = temperature_to_arc_value(temperature_set);

    // Draw the set temperature indicator and current temperature fill,
    // sampling the gradient colour for the selected readout mode
    arc_point_gauge(centre_x, centre_y,
                    arc_radius_inner, arc_radius_outer,
                    arc_start, arc_end,
                    75, &gradient_bitmap_asset,
                    button_pressed ? NULL : &arc_colour_sample_addr,
                    arc_value, arc_fill, !show_set_temperature);

    // Set the readout opacity
    EVE_COLOR_A(255);

    // Set the readout colour based on the button state
    if (button_pressed)
    {
        // Override the readout colour whilst the button is pressed
        EVE_COLOR_RGB(0, 255, 0);
    }
    else if (arc_colour_sample_addr >= 0)
    {
        // End the current co-processor write transaction
        EVE_LIB_EndCoProList();

        // Sample the RGB565 colour from the arc gradient bitmap
        const uint16_t arc_colour = EVE_LIB_MemRead16((uint32_t)arc_colour_sample_addr);

        // Resume the co-processor write transaction
        EVE_LIB_BeginCoProList();

        // Convert the sampled RGB565 colour to RGB888
        const uint8_t r = (arc_colour >> 8) & 0xF8u;
        const uint8_t g = (arc_colour >> 3) & 0xFCu;
        const uint8_t b = (arc_colour << 3) & 0xF8u;

        // Apply the sampled arc gradient colour to the readout
        EVE_COLOR_RGB(r, g, b);
    }
    else
    {
        // Default to white if no valid colour sampling address is available
        EVE_COLOR_RGB(255, 255, 255);
    }

    // Render the scrolling temperature readout
    add_temperature_readout(&custom_font_asset);

    // Finish the display list
    EVE_DISPLAY();
    // Swap onto the screen to make it visible
    EVE_CMD_SWAP();
    // Finish the list of commands
    EVE_LIB_EndCoProList();
    // Await for the commands to be executed
    EVE_LIB_AwaitCoProEmpty();

    EVE_DEBUG_PRINTF("[%lu ms] Screen Rendered.\n", GET_TIME());
        
}

/* Example application */

/**
 * @brief Generate the static screen components, process user inputs,
 *        update animations and render the display when required.
 */
static void eve_display(void)
{
    // Generate and store the static screen components in RAM_G
    if (!generate_static_screen_contents(static_screen_location))
        return;

    // Initialise the graphical state from the application temperatures
    arc_fill_target = temperature_to_arc_value(temperature_current);
    arc_fill = arc_fill_target;

    // Initially display the current temperature
    readout_position = (temperature_current - temperature_min) *
                       (custom_font_asset.Height + readout_gap);

    // Render the initial screen, including touch tags and rotary tracker.
    render_screen_update();

    // Configure and enable touchscreen interrupts
    touch_interrupt_init();

    do
    {
        // Check for touches on the screen
        check_touch_input();

        // Read rotary encoder and button inputs and queue the set
        // temperature for transmission when confirmed via button release
        if (check_encoder_button_input())
            send_set_temperature();

        // Process serial communication events from Core 1
        process_serial_events();

        // Update the arc fill animation
        animate_arc_fill();

        // Update the temperature readout and synchronise with the arc fill
        update_temperature_readout(&custom_font_asset);

        // Check if we need to render a screen update
        if (screen_render)
        {
            // Clear the screen update flag
            screen_render = false;

            // Generate and render the display list
            render_screen_update();
        }

    } while (LOOP);
}

/**
 * @brief Initialise and calibrate the display, configure the IDM2040-21R
 *        inputs and serial, load the example assets and start the display loop.
 */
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