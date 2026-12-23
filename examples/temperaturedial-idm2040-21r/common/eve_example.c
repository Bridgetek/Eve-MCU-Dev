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
// The numerical readout supports values from 0 to 99.
static const int temperature_min = 0;
static const int temperature_max = 30;

// Inactivity timeout for displaying the unconfirmed set temperature
static const uint32_t set_temperature_timeout_ms = 3000u;

// Enable simulated current temperature updates
static const bool simulate_current_temperature = true;

/* Screen geometry */

// Set pixel precision to 1/16th of a pixel on EVE1
#define PIX_PRECISION 16

// Bitmap transformation coefficient precision (8 fractional bits)
#define BITMAP_TRANSFORM_PRECISION 256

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

// Arc fill step per animation interval; also sets the minimum readout scroll speed
static const int32_t arc_fill_step = 256;

// Minimum interval between display frame register reads
static const uint32_t frame_poll_interval_ms = 8u;

// Vertical gap between consecutive scrolling numbers in pixels
static const int32_t readout_gap = 24;

// Readout scrolling speed divisor (higher values reduce scrolling speed)
static const int32_t readout_speed_divisor = 24;

/* Touch */

// Arc tag for touch tracking
static const uint8_t arc_touch_tag = 10;

// Background and inactive area tags
static const uint8_t background_tag = 100;
static const uint8_t inactive_tag = 255;

// Screen coordinate value when no touch is present
#define TOUCH_SCREEN_NO_TOUCH 0x80008000u

/* EVE interrupt flags */

#define INTERRUPT_FLAGS (EVE_INT_CONVCOMPLETE)

/* Serial communication */

// Select the serial interface used for temperature communication
static const IDM2040_21R_SERIAL_PORT serial_port = IDM2040_21R_UART;

// Configure the serial interface baud rates
static const uint32_t uart_baud = 9600;
static const uint32_t rs485_baud = 9600;

/* LOCAL VARIABLES ****************************************************************/

/* Temperature state */
 
// Selected set temperature (degrees Celsius)
static int temperature_set = 0;

// Current measured or simulated temperature (degrees Celsius)
static int temperature_current = 0;

// Last confirmed set temperature (degrees Celsius)
static int temperature_confirmed = 0;

// Select whether the main readout displays the set or current temperature
static bool show_set_temperature = false;

// Timestamp of the last set temperature adjustment or arc touch release
static uint32_t last_set_temperature_activity = 0;

/* Input state */

// IDM2040-21R push-button state
static bool button_pressed = false;

// Touch tag and pen-down/pen-up detection
static uint8_t tag_val = 0;
static uint8_t last_tag_val = 0;
static uint8_t pen_down_tag = 0;
static uint8_t pen_up_tag = 0;

/* Screen state */

// Full display-list update required
static bool screen_render = false;

// Normalised current temperature fill and animation target (0 to 65535)
static uint16_t arc_fill = 0;
static uint16_t arc_fill_target = 0;

// Scrolling temperature number readout position
static int32_t readout_position = 0;

// Macro-only readout update required
static bool readout_render = false;

// Lower value of the readout pair selected for the display list
static int readout_rendered_value = -1;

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
 * @brief Check for an unconfirmed set temperature timeout.
 * @details Returns the numerical readout to displaying the current
 *          temperature following a period of inactivity. The timeout
 *          is suspended whilst the push-button or a touch initiated
 *          on the arc is held.
 * @note The selected and confirmed set temperatures remain unchanged
 *       when the timeout expires.
 */
static void check_set_temperature_timeout(void)
{
    // Only check the timeout while displaying the set temperature
    if (!show_set_temperature || button_pressed)
        return;

    // Suspend the timeout during an active arc touch
    if (pen_down_tag == arc_touch_tag)
        return;

    // Return to displaying the current temperature after inactivity
    if (((uint32_t)GET_TIME() - last_set_temperature_activity) >=
        set_temperature_timeout_ms)
    {
        show_set_temperature = false;
        screen_render = true;
    }
}

/**
 * @brief Update the selected set temperature and display its value.
 * @details Restarts the set temperature inactivity timeout following
 *          a rotary encoder or touchscreen adjustment.
 * @param temperature Requested set temperature in degrees Celsius.
 */
static void update_set_temperature(int temperature)
{
    // Limit the temperature to the permitted range
    temperature = MAX(temperature_min, MIN(temperature_max, temperature));

    // Restart the set temperature inactivity timeout
    last_set_temperature_activity = GET_TIME();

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
 * @details Limits the supplied temperature to the permitted range and
 *          requests a screen update when the current temperature changes.
 *          Generates a debug message when the current temperature changes
 *          to match the confirmed set point.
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

        // Report when the current temperature reaches the confirmed set point
        if (temperature_current == temperature_confirmed)
        {
            EVE_DEBUG_PRINTF("[%lu ms] Current temperature reached set point: %d\n",
                            GET_TIME(), temperature_current);
        }

        // Update arc fill target
        arc_fill_target = temperature_to_arc_value(temperature_current);

        // Request a screen update
        screen_render = true;
    }
}

/**
 * @brief Select the lower of two consecutive temperatures used to render
 *        the two consecutive numbers required for readout scrolling.
 * @param font Font asset properties.
 * @return Lower temperature of the numerical pair, within the permitted range.
 */
static int get_readout_lower_temperature(const EVE_ASSET_PROPS *font)
{
    // Calculate the vertical spacing between consecutive numbers
    const int32_t spacing = font->Height + readout_gap;

    // Select the target temperature based on the current display mode
    const int target = (show_set_temperature || button_pressed) ?
                       temperature_set : temperature_current;

    // Convert the target temperature to a scroll position in pixels
    const int32_t target_position =
        (target - temperature_min) * spacing;

    // Determine the lower temperature from the current scroll position
    int value = temperature_min +
                (readout_position / spacing);

    // When a number is centred and scrolling towards a lower temperature,
    // select the preceding pair so the incoming number is already available
    if ((readout_position % spacing == 0) &&
        (target_position < readout_position) &&
        (value > temperature_min))
    {
        value--;
    }

    // Retain the final valid pair to avoid displaying a temperature
    // above the permitted maximum
    return MIN(value, temperature_max - 1);
}

/**
 * @brief Advance the scrolling readout and request a full or macro-only update.
 * @details Show the set value immediately while the button is pressed, scroll
 *          towards it during adjustment, or follow the current-temperature arc.
 * @param font Font asset properties.
 */
static void update_temperature_readout(const EVE_ASSET_PROPS *font)
{
    // Calculate the vertical spacing between consecutive temperatures in pixels
    const int32_t spacing = font->Height + readout_gap;

    // Calculate the total temperature range in degrees Celsius
    const int32_t temperature_range = temperature_max - temperature_min;

    // New scroll position of the numerical readout in pixels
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
        // Calculate the minimum scrolling step relative to the arc fill step
        const int32_t min_step = MAX(1, (int32_t)(
            ((uint32_t)arc_fill_step * temperature_range *
             spacing + 32767u) / 65535u));

        // Limit the maximum scrolling step to maintain visible movement
        const int32_t max_step = MAX(1, spacing / 2);

        // Calculate the target scrolling position
        const int32_t target = (temperature_set - temperature_min) * spacing;

        // Calculate the signed remaining distance
        const int32_t remaining = target - readout_position;
        const int32_t distance = (remaining < 0) ? -remaining : remaining;

        // Calculate the scrolling step based on the remaining distance
        const int32_t readout_step =
            MIN(max_step, MAX(min_step, distance / readout_speed_divisor));

        // Limit the step to prevent overshooting the target
        const int32_t step = MIN(readout_step, distance);

        // Update the position in the direction of the temperature change
        position = readout_position + ((remaining < 0) ? -step : step);
    }

    // Request an update only when the scroll position changes
    if (position != readout_position)
    {
        readout_position = position;

        // Calculate the scroll offset in pixels from the lower temperature
        // of the numerical pair currently included in the display list
        const int32_t offset = readout_position -
            ((readout_rendered_value - temperature_min) * spacing);

        // Regenerate the display list only if the readout moves
        // outside the numerical pair currently being displayed
        if (offset < 0 || offset > spacing)
        {
            // Request a screen update
            screen_render = true;
        }
        else
        {
            // Request a readout update
            readout_render = true;
        }
    }
}

/**
 * @brief Check whether the temperature readout requires further scrolling.
 * @param font Font asset properties.
 * @return True if the readout has yet to reach its target position.
 */
static bool readout_animation_active(const EVE_ASSET_PROPS *font)
{
    // Select the target temperature based on the current display mode
    const int temperature = (show_set_temperature || button_pressed) ?
                            temperature_set : temperature_current;

    // Check whether the readout has reached the target scroll position in pixels
    return readout_position != ((temperature - temperature_min) *
                               (font->Height + readout_gap));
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
 * @brief Process rotary encoder and push-button inputs.
 * @details Updates the selected set temperature and confirms the selection
 *          on button release. When current temperature simulation is enabled,
 *          the current temperature is updated to the confirmed set point.
 *          Generates a debug message if the current temperature already
 *          matches the confirmed set point.
 * @return True if the push-button has been released and the selected
 *         set temperature confirmed, otherwise false.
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

        // Confirm the selected set temperature when the button is released
        if (!button_pressed)
        {
            temperature_confirmed = temperature_set;

            // Report if the confirmed set point matches the current temperature
            if (temperature_confirmed == temperature_current)
            {
                EVE_DEBUG_PRINTF("[%lu ms] Current temperature matches confirmed set point: %d\n",
                                GET_TIME(), temperature_current);
            }

            // Simulate the current temperature when enabled
            if (simulate_current_temperature)
                update_current_temperature(temperature_confirmed);
        }

        // Request a screen update
        screen_render = true;
    }

    // Indicate whether the set temperature has been confirmed
    return (button_value == IDM2040_21R_BUTTON_RELEASE);
}

/**
 * @brief Process touchscreen input and update the set temperature
 *        using the rotary arc tracker.
 * @details Called by process_eve_interrupts() following a touch
 *          conversion complete interrupt. As the touch tag lookup
 *          takes a full display frame, screen coordinates and tag
 *          values may not be synchronised. Physical contact is
 *          therefore determined independently of the touch tag.
 *          Pen-down and pen-up tag transitions are detected before
 *          filtering background and inactive touch regions.
 *          Releasing a touch initiated on the arc restarts the set
 *          temperature inactivity timeout.
 * @note The pen-down tag is retained until release. The pen-up tag is
 *       retained until processed by the application or a new tagged
 *       touch begins.
 * @note Rotary tracking requires the initial touch to occur on the arc
 *       and the current touch tag to remain within the arc region.
 */
static void process_touch_input(void)
{
    EVE_DEBUG_PRINTF("[%lu ms] Touch interrupt detected.\n", GET_TIME());

    // Determine physical contact independently of the touch tag,
    // as the tag lookup takes a full display frame
    const bool touching =
        (EVE_LIB_MemRead32(EVE_REG_TOUCH_SCREEN_XY) != TOUCH_SCREEN_NO_TOUCH);

    // Read the touch tag whilst contact is maintained, otherwise force
    // it to zero to detect pen-up without waiting for the tag to update
    tag_val = touching ? EVE_LIB_MemRead8(EVE_REG_TOUCH_TAG) : 0;

    // Preserve the previous tag if contact is maintained but the tag
    // lookup has not yet completed, preventing a false pen-up event
    if (touching && tag_val == 0)
        return;

    /* Restart the set temperature timeout when an arc touch is released */
    if (!touching && pen_down_tag == arc_touch_tag)
        last_set_temperature_activity = GET_TIME();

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

    // Retain the tag for transition detection
    last_tag_val = tag_val;

    // Ignore background and inactive touch regions
    if (tag_val == background_tag || tag_val == inactive_tag)
        return;

    /* Perform logic for the arc touch tracker */

    // Track only touches initiated on and still within the arc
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

/* EVE interrupt handling */

/**
 * @brief Configure and enable the selected EVE interrupts on INT#.
 * @details Configures the interrupt mask using INTERRUPT_FLAGS and
 *          consumes any pending configured interrupt flags before
 *          enabling the EVE interrupt output.
 */
static void eve_interrupt_init(void)
{
    EVE_DEBUG_PRINTF("[%lu ms] Initialising EVE interrupts...\n",
                     GET_TIME());

    // Disable the EVE interrupt output during configuration
    EVE_LIB_MemWrite8(EVE_REG_INT_EN, 0);

    // Enable configured interrupts only
    EVE_LIB_MemWrite8(EVE_REG_INT_MASK, INTERRUPT_FLAGS);

    // Consume any pending configured interrupt flags
    EVE_LIB_GetInterrupt(INTERRUPT_FLAGS);

    // Enable the EVE INT# output
    EVE_LIB_MemWrite8(EVE_REG_INT_EN, 1);
}

/**
 * @brief Check and process the configured EVE interrupt flags.
 * @details Checks the active-low INT# signal before retrieving the
 *          configured interrupt flags to minimise SPI transactions.
 *          Each returned flag is checked independently and the
 *          corresponding processing function is called.
 */
static void process_eve_interrupts(void)
{
    // Only read the interrupt flags when INT# is asserted
    if (EVE_LIB_Int() != 0)
        return;

    // Retrieve and consume the configured interrupt flags
    const uint8_t flags = EVE_LIB_GetInterrupt(INTERRUPT_FLAGS);

    // Process touch conversion complete interrupt
    if (flags & EVE_INT_CONVCOMPLETE)
    {
        process_touch_input();
    }
}

/* Serial communication */

/**
 * @brief Queue the confirmed set temperature for transmission on Core 1.
 * @note The temperature is transmitted as an ASCII string terminated
 *       with a carriage return and line feed.
 * @note Transmission is independent of the current temperature and
 *       whether current temperature simulation is enabled.
 */
static void send_confirmed_temperature(void)
{
    char data[16];

    // Convert the confirmed set temperature to an ASCII string
    const int length = snprintf(data, sizeof(data), "%d\r\n", temperature_confirmed);

    // Validate the formatted string length
    if (length <= 0 || (size_t)length >= sizeof(data))
        return;

    // Queue the confirmed set temperature for transmission on Core 1
    if (serial_async_write(serial_port, (const uint8_t *)data, (size_t)length))
    {
        EVE_DEBUG_PRINTF("[%lu ms] Set temperature transmission queued on %s, value: %d\n",
                         GET_TIME(),
                         (serial_port == IDM2040_21R_UART) ? "UART" : "RS485",
                         temperature_confirmed);
    }
    else
    {
        EVE_DEBUG_ERROR("[%lu ms] ERROR: Unable to queue set temperature transmission on %s.\n",
                        GET_TIME(),
                        (serial_port == IDM2040_21R_UART) ? "UART" : "RS485");
    }
}

/**
 * @brief Process incoming ASCII current temperature measurements.
 * @details Accumulates numerical characters across serial receive events
 *          and updates the current temperature when a valid integer
 *          terminated by a carriage return or line feed is received.
 *          Valid measurements are reported through debug output.
 *          Invalid or out-of-range messages are discarded until the next
 *          line terminator. Receive error events invalidate the accumulated
 *          measurement until the next line terminator is received.
 * @param event Serial receive data or receive error event.
 * @note Only processes the selected serial interface when
 *       current temperature simulation is disabled.
 */
static void process_serial_rx_data(const SERIAL_EVENT *event)
{
    enum { RX_EMPTY = -1, RX_INVALID = -2 };

    static int temperature = RX_EMPTY;

    // Ignore received data when simulation is enabled or from unused interfaces
    if (simulate_current_temperature || event->port != serial_port)
        return;

    // Invalidate the accumulated measurement following a receive error
    if (event->type == SERIAL_EVENT_RX_ERROR)
    {
        temperature = RX_INVALID;
        return;
    }

    // Process received characters
    for (size_t i = 0; i < event->length; i++)
    {
        const uint8_t c = event->data[i];

        // Process a complete temperature message
        if (c == '\r' || c == '\n')
        {
            if (temperature >= temperature_min &&
                temperature <= temperature_max)
            {
                // Report the received current temperature
                EVE_DEBUG_PRINTF("[%lu ms] Current temperature received on %s, value: %d\n",
                                 GET_TIME(),
                                 event->port == IDM2040_21R_UART ? "UART" : "RS485",
                                 temperature);

                update_current_temperature(temperature);
            }

            temperature = RX_EMPTY;
        }
        // Accumulate numerical characters
        else if (temperature != RX_INVALID && c >= '0' && c <= '9')
        {
            if (temperature == RX_EMPTY)
                temperature = 0;

            temperature = (temperature * 10) + (c - '0');

            if (temperature > temperature_max)
                temperature = RX_INVALID;
        }
        else
        {
            temperature = RX_INVALID;
        }
    }
}

/**
 * @brief Process serial communication events received from Core 1.
 * @details Processes transmission results, incoming current temperature
 *          measurements and accumulated receive errors on Core 0.
 *          A maximum of eight events are processed per application
 *          iteration to limit the impact on display updates.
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
            // Process incoming current temperature measurements
            process_serial_rx_data(&event);
        }
        else if (event.type == SERIAL_EVENT_RX_ERROR)
        {
            // Discard any incomplete temperature message
            process_serial_rx_data(&event);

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
 * @param a0 Start angle in furmans.
 * @param a1 End angle in furmans.
 * @param alpha Inactive arc opacity (0 to 255).
 * @param bitmap Loaded gradient bitmap asset with a valid handle.
 * @param[out] colour_sample_addr RAM_G address of the selected RGB565 pixel.
 *                                Pass NULL to disable sampling. For valid
 *                                radii, initialised to -1 if sampling fails.
 * @param indicator_val Indicator position (0 to 65535).
 * @param fill_val Active fill position (0 to 65535).
 * @param sample_fill True to sample the fill endpoint; false for the indicator.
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
        reverse = 1;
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
        // Include the rounded endpoint radii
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
    const int32_t bitmap_width = (int32_t)bitmap->Width * BITMAP_TRANSFORM_PRECISION;
    const int32_t bitmap_height = (int32_t)bitmap->Height * BITMAP_TRANSFORM_PRECISION;

    // Calculate the bitmap scaling coefficients
    const int32_t scale_x = bitmap_width / grad_width;
    const int32_t scale_y = bitmap_height / grad_height;

    // Compensate for integer scaling truncation
    const int32_t offset_x = (bitmap_width - (scale_x * grad_width)) / 2;
    const int32_t offset_y = (bitmap_height - (scale_y * grad_height)) / 2;

    // Initialise the stencil bits
    // Bit 0: Active angular section
    // Bit 1: Pixels already drawn by the arc (initially clear)
    // Bit 7: Angular cut-out outside the arc
    const uint8_t initial_stencil =
        (active_reverse ? 0x01u : 0) |
        ((!full_circle && !reverse) ? 0x80u : 0);

    //--------------------------------------------------------------------------
    // Prepare the alpha and stencil buffers
    //--------------------------------------------------------------------------

    EVE_SAVE_CONTEXT();

    // Restrict drawing to the gradient bounds
    EVE_SCISSOR_SIZE(grad_width, grad_height);
    EVE_SCISSOR_XY(grad_x, grad_y);

    // Enable alpha writes only
    EVE_COLOR_MASK(0, 0, 0, 1);

    // Clear alpha and stencil within the scissor region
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

        // Invert stencil bits when drawing the angular masks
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

            // Define the angular sector
            EVE_VERTEX2F(start_x, start_y);
            EVE_VERTEX2F((int16_t)cx, (int16_t)cy);
            EVE_VERTEX2F(end_x, end_y);

            // Extend the sector boundary for spans over 90 degrees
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

            // Define the angular sector
            EVE_VERTEX2F(start_x, start_y);
            EVE_VERTEX2F((int16_t)cx, (int16_t)cy);
            EVE_VERTEX2F(end_x, end_y);

            // Extend the sector boundary for spans over 90 degrees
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
        // Configure the rounded endpoints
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
    // Draw the indicator and its shadow
    //--------------------------------------------------------------------------

    // Calculate the indicator angle independently of the active fill
    const uint16_t indicator_angle =
        (uint16_t)(a0 + (((uint32_t)indicator_val * range) / 65536u));

    // Reuse the fill coordinates if the angles are identical
    const int16_t indicator_x = (indicator_angle == fill_angle) ?
        fill_x : (int16_t)(cx - CIRC_X(centreline_radius, indicator_angle));

    const int16_t indicator_y = (indicator_angle == fill_angle) ?
        fill_y : (int16_t)(cy + CIRC_Y(centreline_radius, indicator_angle));

    // Set bit 1 as the indicator stencil reference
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

    // Preserve the gradient bitmap colours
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

        // Transform the sampling position into bitmap pixel coordinates,
        // accounting for vertex and bitmap transformation fixed-point precision
        const int32_t bitmap_x =
            ((local_x * scale_x) + (offset_x * PIX_PRECISION)) /
            (BITMAP_TRANSFORM_PRECISION * PIX_PRECISION);

        const int32_t bitmap_y =
            ((local_y * scale_y) + (offset_y * PIX_PRECISION)) /
            (BITMAP_TRANSFORM_PRECISION * PIX_PRECISION);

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
 * @brief Add a ring-shaped touch region and configure the rotary tracker.
 * @details Extend the outer radius by 10 pixels and the inner region towards
 *          the centre by 20 pixels.
 * @note The input handler must ignore inactive_tag.
 */
static void add_arc_tracker(void)
{

    EVE_SAVE_CONTEXT();

    // Disable colour and alpha buffer writes
    EVE_COLOR_MASK(0, 0, 0, 0);

    // Enable tagging
    EVE_TAG_MASK(1);
    EVE_BEGIN(EVE_BEGIN_POINTS);

    // Tag the outer circle with a 10-pixel tolerance
    EVE_TAG(arc_touch_tag);
    EVE_POINT_SIZE((arc_radius_outer + 10) * 16);
    EVE_VERTEX2F(centre_x * PIX_PRECISION, centre_y * PIX_PRECISION);

    // Exclude the centre, leaving a 20-pixel inner tolerance
    EVE_TAG(inactive_tag);
    EVE_POINT_SIZE((arc_radius_inner - 20) * 16);
    EVE_VERTEX2F(centre_x * PIX_PRECISION, centre_y * PIX_PRECISION);

    // Add a rotary tracker at the centre of the gauge
    EVE_CMD_TRACK(centre_x, centre_y, 1, 1, arc_touch_tag);

    EVE_RESTORE_CONTEXT();
}

/**
 * @brief Update the two temperature readout vertices without regenerating the display list.
 * @param font Font asset properties.
 * @note Even and odd values retain their respective macro registers.
 */
static void update_readout_macros(const EVE_ASSET_PROPS *font)
{
    const int32_t spacing = font->Height + readout_gap;

    // Calculate the offset relative to the active numerical pair
    const int32_t offset = readout_position -
        ((readout_rendered_value - temperature_min) * spacing);

    const int32_t x = centre_x - font->Width;
    const int32_t y = centre_y - (font->Height / 2);

    // Assign even temperatures to MACRO_0 and odd temperatures to MACRO_1,
    // ensuring a temperature shared by consecutive readout pairs retains
    // its macro assignment when the display list is regenerated
    const uint32_t current_reg = (readout_rendered_value & 1) ?
                                 EVE_REG_MACRO_1 : EVE_REG_MACRO_0;

    const uint32_t next_reg = (readout_rendered_value & 1) ?
                              EVE_REG_MACRO_0 : EVE_REG_MACRO_1;

    // Update the lower temperature's macro register with a VERTEX2F instruction,
    // applying the current vertical scroll offset
    EVE_LIB_MemWrite32(current_reg,
                      EVE_ENC_VERTEX2F((x * PIX_PRECISION), (y - offset) * PIX_PRECISION));

    // Update the higher temperature's macro register with a VERTEX2F instruction,
    // positioning it one numerical spacing below the lower temperature
    EVE_LIB_MemWrite32(next_reg,
                      EVE_ENC_VERTEX2F((x * PIX_PRECISION), (y + spacing - offset) * PIX_PRECISION));
}

/**
 * @brief Draw a horizontally centred numerical value using a macro-defined position.
 * @param font Legacy font asset properties, including character width metrics.
 * @param value Numerical value in the range 0 to 99.
 * @param macro Macro register index (0 or 1).
 * @note Supports legacy EVE font conversions with ASCII-indexed character
 *       widths and bitmap cells.
 */
static void add_readout_number(const EVE_ASSET_PROPS *font,
                               int value, uint8_t macro)
{
    // Access the ASCII-indexed character widths stored in the first
    // 128 bytes of the converted legacy font data, avoiding the need
    // to read font metrics back from EVE
    const uint8_t *widths = font->Array_Ptr;

    // Convert the units and tens digits to ASCII codes for indexing
    // the legacy font metrics width table and selecting the bitmap cells
    const uint8_t units = '0' + (value % 10);
    const uint8_t tens = '0' + (value / 10);

    // Calculate the combined character width in pixels for horizontal centring
    uint16_t width = widths[units];

    // Include the tens digit width only for double-digit values, avoiding leading zeros
    if (value >= 10)
        width += widths[tens];

    // Centre the number within the readout area
    int32_t x = ((font->Width * 2) - width) / 2;

    // Draw the tens digit for double-digit temperatures
    if (value >= 10)
    {
        // Apply the horizontal offset using the bitmap transform
        EVE_BITMAP_TRANSFORM_C(-x * BITMAP_TRANSFORM_PRECISION);

        // Select the tens digit and draw at the macro-defined position
        EVE_CELL(tens);
        EVE_MACRO(macro);

        // Advance the horizontal offset by the tens digit width
        x += widths[tens];
    }

    // Position the units digit, maintaining horizontal centring
    EVE_BITMAP_TRANSFORM_C(-x * BITMAP_TRANSFORM_PRECISION);

    // Select the units digit and draw using the same scrolling position
    EVE_CELL(units);
    EVE_MACRO(macro);
}

/**
 * @brief Add two centred, macro-positioned numbers clipped to the readout area.
 * @param font Font asset properties.
 * @note The active pair remains valid at both endpoints of the scroll interval.
 */
static void add_temperature_readout(const EVE_ASSET_PROPS *font)
{
    const uint16_t width = font->Width * 2;
    const uint16_t height = font->Height;

    // Use the numerical pair selected for the display list
    const int value = readout_rendered_value;

    // Select macro registers based on numerical parity
    const uint8_t current_macro = value & 1;
    const uint8_t next_macro = current_macro ^ 1u;

    EVE_SAVE_CONTEXT();

    // Restrict rendering to the readout area
    EVE_SCISSOR_XY(centre_x - (width / 2),
                   centre_y - (height / 2));

    EVE_SCISSOR_SIZE(width, height);

    // Reset the bitmap transform before drawing the font
    EVE_CMD_LOADIDENTITY();
    EVE_CMD_SETMATRIX();

    // Select the custom font
    EVE_BITMAP_HANDLE(font->Handle);

    EVE_BITMAP_SIZE(EVE_FILTER_NEAREST,
                    EVE_WRAP_BORDER, EVE_WRAP_BORDER,
                    width, height);

    EVE_BEGIN(EVE_BEGIN_BITMAPS);

    // Draw the lower numerical value
    add_readout_number(font, value, current_macro);

    // Draw the higher numerical value
    if (value < temperature_max)
        add_readout_number(font, value + 1, next_macro);

    EVE_END();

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

    // Draw a shadow behind the readout
    EVE_COLOR_RGB(0, 0, 0);
    EVE_COLOR_A(100);
    EVE_BEGIN(EVE_BEGIN_POINTS);
    EVE_POINT_SIZE((arc_radius_inner / 2) * 16);
    EVE_VERTEX2F(centre_x * PIX_PRECISION, centre_y * PIX_PRECISION);
    EVE_END();

    // Add a touch tracker for the arc gauge
    add_arc_tracker();

    // Add labels
    // Set the label colour and opacity
    EVE_COLOR_RGB(255, 255, 255);
    EVE_COLOR_A(255);

    // Add main label
    EVE_CMD_TEXT(centre_x, (centre_y + ((arc_radius_inner*3)/4)), 29, EVE_OPT_CENTER, "Temperature (C)");

    // Add informational label
    EVE_CMD_TEXT(centre_x, (centre_y + arc_radius_inner), 27, EVE_OPT_CENTERX, "Push button to set temperature");

    // Add set point label
    EVE_CMD_TEXT(centre_x - ((arc_radius_inner * 4) / 10) - 1,
                centre_y + ((arc_radius_inner * 4) / 3),
                27, EVE_OPT_CENTERY, "Set point (C):");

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

    return true;
}

/**
 * @brief Load the display assets, generate the static screen content,
 *        configure EVE interrupts, process pending interrupts and user
 *        inputs, handle serial communication, check the set temperature
 *        timeout, update animations and render the display when required.
 */
static void render_screen_update(void)
{
    // Select the lower of the two consecutive temperatures required
    // for the scrolling readout
    readout_rendered_value =
        get_readout_lower_temperature(&custom_font_asset);

    // Update the macro-defined vertex positions before generating the
    // new display list. Consistent macro assignments for even and odd
    // temperatures help maintain continuity during transitions
    update_readout_macros(&custom_font_asset);

    // Begin a new co-processor list
    EVE_LIB_BeginCoProList();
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

    // Select the readout colour from the button state or arc gradient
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

        // Expand RGB565 channels to 8-bit values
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

    // Render the confirmed temperature set point
    EVE_COLOR_RGB(255, 255, 255);
    EVE_CMD_NUMBER(centre_x + ((arc_radius_inner * 4) / 10) + 1,
                centre_y + ((arc_radius_inner * 4) / 3),
                27, EVE_OPT_RIGHTX | EVE_OPT_CENTERY,
                temperature_confirmed);

    // Finish the display list
    EVE_DISPLAY();
    // Swap onto the screen to make it visible
    EVE_CMD_SWAP();
    EVE_LIB_EndCoProList();
    // Await for the commands to be executed
    EVE_LIB_AwaitCoProEmpty();

    // A full render also updates the readout
    readout_render = false;

    EVE_DEBUG_PRINTF("[%lu ms] Screen rendered.\n", GET_TIME());

}

/* Example application */

/**
 * @brief Load the display assets, generate the static screen content,
 *        process user inputs, handle serial communication, check the
 *        set temperature timeout, update animations and render the
 *        display when required.
 */
static void eve_display(void)
{
    // Load the display assets and allocate the static screen location
    EVE_DEBUG_PRINTF("[%lu ms] Loading example assets into RAM_G...\n", GET_TIME());
    static_screen_location = eve_load_assets(0);

    // Generate and store the static screen components in RAM_G
    if (!generate_static_screen_contents(static_screen_location))
        return;

    // Initialise the graphical state from the application temperatures
    arc_fill_target = temperature_to_arc_value(temperature_current);
    arc_fill = arc_fill_target;

    // Initially display the current temperature
    readout_position = (temperature_current - temperature_min) *
                       (custom_font_asset.Height + readout_gap);

    EVE_DEBUG_PRINTF("[%lu ms] Graphical state initialised: Temperature: %d, arc fill: %u, readout position: %ld.\n",
                     GET_TIME(),
                     temperature_current,
                     (unsigned int)arc_fill,
                     (long)readout_position);

    // Initial screen render
    EVE_DEBUG_PRINTF("[%lu ms] Initial application screen render...\n", GET_TIME());
    render_screen_update();

    // Configure and enable EVE interrupts
    eve_interrupt_init();

    // Initialise frame synchronisation for macro-based readout updates
    uint32_t last_frame = EVE_LIB_MemRead32(EVE_REG_FRAMES);
    uint32_t last_frame_poll = platform_get_time();

    do
    {
        // Process pending EVE interrupts
        process_eve_interrupts();

        // Read rotary encoder and button inputs and queue the set
        // temperature for transmission when confirmed via button release
        if (check_encoder_button_input())
            send_confirmed_temperature();

        // Process serial communication events from Core 1
        process_serial_events();

        // Check for an unconfirmed set temperature timeout
        check_set_temperature_timeout();

        // Advance the arc fill animation, requesting a full render if required
        animate_arc_fill();

        // Advance the readout when a full screen render is already required,
        // utilising the frame synchronisation provided by CMD_SWAP
        if (screen_render)
        {
            update_temperature_readout(&custom_font_asset);
        }
        // Macro register writes do not provide frame synchronisation.
        // Limit standalone readout updates to the display frame rate
        // to prevent the scrolling animation from running too quickly
        else if (readout_animation_active(&custom_font_asset))
        {
            const uint32_t now = platform_get_time();

            // Limit frame counter polling to minimise SPI transactions
            if ((now - last_frame_poll) >= frame_poll_interval_ms)
            {
                last_frame_poll = now;

                const uint32_t frame = EVE_LIB_MemRead32(EVE_REG_FRAMES);

                // Advance the scrolling animation only when a new frame is detected
                if (frame != last_frame)
                {
                    last_frame = frame;

                    update_temperature_readout(&custom_font_asset);
                }
            }
        }

        // Regenerate the display list when a full screen update is required
        if (screen_render)
        {
            screen_render = false;
            render_screen_update();
        }
        // Otherwise, update the scrolling readout using the macro registers
        else if (readout_render)
        {
            readout_render = false;
            update_readout_macros(&custom_font_asset);

            EVE_DEBUG_PRINTF("[%lu ms] Scrolling readout vertices updated.\n", GET_TIME());
        }

    } while (LOOP);
}

/**
 * @brief Initialise and calibrate the display, configure the IDM2040-21R
 *        inputs and Core 1 serial interfaces, and start the application.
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
