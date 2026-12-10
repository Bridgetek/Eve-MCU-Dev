/**
 * @file idm2040_21r_input.c
 * @brief Rotary encoder and push-button support for the IDM2040-21R.
 * @note Initialise and poll the inputs on the same RP2040 core. GPIO 
 *       interrupts are handled on that core. Local interrupt masking 
 *       does not provide multicore synchronisation.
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

/* Include IDM2040-21R input header */
#include "idm2040_21r_input.h"

/* Include required standard library headers */
#include <stdint.h>
#include <stdbool.h>
#include <limits.h>

/* Include required Pico SDK headers */
#include <pico/time.h>
#include <hardware/sync.h>
#include <hardware/gpio.h>

/* Include the EVE macros and settings derived from the EVE configuration */
#include <EVE_settings.h>

/* Include the EVE debug-output macros */
#include <EVE_debug.h>

#if !defined(EVE_MODULE) || (EVE_MODULE != EVE_IDM204021R)
#error "Rotary encoder and push-button support requires the IDM2040-21R module."
#endif // EVE_MODULE

/* MACROS **************************************************************************/

// Get the elapsed time since boot in milliseconds
#define GET_TIME() ((uint32_t)to_ms_since_boot(get_absolute_time()))

/* CONSTANTS ***********************************************************************/

// Enable interrupts on both rising and falling GPIO edges
#define GPIO_IRQ_EVENTS (GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL)

/* LOCAL VARIABLES ****************************************************************/

// Input initialisation state, accessed only from the owning core
static bool input_initialised = false;

// Encoder state; encoder_delta is shared with the local GPIO ISR
static volatile int encoder_delta = 0;
static uint8_t encoder_previous_state = 0;
static int8_t encoder_transition_count = 0;

// Button state; raw state and timestamp are shared with the local GPIO ISR
static volatile bool button_raw_pressed = false;
static volatile uint32_t button_last_change = 0;
static bool button_pressed = false;

// Quadrature transition table: (previous state << 2) | current state.
// Channel A is bit 1, channel B is bit 0.
static const int8_t encoder_transition_table[16] =
{
     0,  1, -1,  0,
    -1,  0,  0,  1,
     1,  0,  0, -1,
     0, -1,  1,  0
};

/* FUNCTIONS ***********************************************************************/

/**
 * @brief Read the current state of both rotary encoder channels simultaneously.
 *
 * @return Two-bit encoder state, with channel A in bit 1 and channel B in bit 0.
 */
static uint8_t encoder_get_state(void)
{
    // Read all GPIO states simultaneously
    const uint32_t pins = gpio_get_all();

    // Extract and combine the encoder channel states
    return (uint8_t)((((pins >> IDM2040_21R_ENCODER_PIN_A) & 1u) << 1) |
                     ((pins >> IDM2040_21R_ENCODER_PIN_B) & 1u));
}

/**
 * @brief Process GPIO interrupts from the rotary encoder and push-button.
 *
 * @details Decode rotary encoder transitions, accumulate encoder movement
 *          and record button state changes for foreground debouncing.
 *
 * @param gpio GPIO pin which generated the interrupt.
 * @param events GPIO interrupt event mask.
 *
 * @note Executes on the core configured during input initialisation.
 *       GPIO interrupt events are acknowledged automatically by the SDK.
 */
static void gpio_callback(uint gpio, uint32_t events)
{
    // Ignore events other than rising and falling edges
    if (!(events & GPIO_IRQ_EVENTS))
        return;

    // Process interrupts from either rotary encoder channel
    if ((gpio == IDM2040_21R_ENCODER_PIN_A) ||
        (gpio == IDM2040_21R_ENCODER_PIN_B))
    {
        // Read both encoder channels simultaneously
        const uint8_t state = encoder_get_state();

        // A simultaneous change on both channels is an invalid
        // quadrature transition, so discard the partial step
        if ((state ^ encoder_previous_state) == 3u)
        {
            encoder_transition_count = 0;
        }
        else
        {
            // Accumulate the signed quadrature transition
            encoder_transition_count +=
                encoder_transition_table[(encoder_previous_state << 2) | state];

            // Check for a complete clockwise encoder step
            if (encoder_transition_count >=
                (int)IDM2040_21R_ENCODER_TRANSITIONS_PER_CLICK)
            {
                // Increment the accumulated movement without overflowing
                if (encoder_delta < INT_MAX)
                    encoder_delta++;

                // Reset the transition counter for the next step
                encoder_transition_count = 0;
            }
            // Check for a complete anticlockwise encoder step
            else if (encoder_transition_count <=
                     -(int)IDM2040_21R_ENCODER_TRANSITIONS_PER_CLICK)
            {
                // Decrement the accumulated movement without overflowing
                if (encoder_delta > INT_MIN)
                    encoder_delta--;

                // Reset the transition counter for the next step
                encoder_transition_count = 0;
            }
        }

        // Retain the current encoder state for the next transition
        encoder_previous_state = state;
    }
    // Process interrupts from the push-button
    else if (gpio == IDM2040_21R_BUTTON_PIN)
    {
        // Record the active-low button state
        button_raw_pressed = !gpio_get(IDM2040_21R_BUTTON_PIN);

        // Record the time of the transition for foreground debouncing
        button_last_change = GET_TIME();
    }
}

/**
 * @brief Initialise the rotary encoder GPIO inputs and decoder state.
 */
static void encoder_init(void)
{
    // Disable encoder interrupts on the current core during initialisation
    gpio_set_irq_enabled(IDM2040_21R_ENCODER_PIN_A, GPIO_IRQ_EVENTS, false);
    gpio_set_irq_enabled(IDM2040_21R_ENCODER_PIN_B, GPIO_IRQ_EVENTS, false);

    // Configure encoder channel A as an input with a pull-up resistor
    gpio_init(IDM2040_21R_ENCODER_PIN_A);
    gpio_set_dir(IDM2040_21R_ENCODER_PIN_A, GPIO_IN);
    gpio_pull_up(IDM2040_21R_ENCODER_PIN_A);

    // Configure encoder channel B as an input with a pull-up resistor
    gpio_init(IDM2040_21R_ENCODER_PIN_B);
    gpio_set_dir(IDM2040_21R_ENCODER_PIN_B, GPIO_IN);
    gpio_pull_up(IDM2040_21R_ENCODER_PIN_B);

    // Reset the accumulated encoder movement and transition counter
    encoder_delta = 0;
    encoder_transition_count = 0;

    // Initialise the decoder from the current GPIO states
    encoder_previous_state = encoder_get_state();

    EVE_DEBUG_PRINTF("[%lu ms] IDM2040-21R: Encoder initialised (GPIO %u, %u).\n",
                     (unsigned long)GET_TIME(),
                     IDM2040_21R_ENCODER_PIN_A,
                     IDM2040_21R_ENCODER_PIN_B);
}

/**
 * @brief Read and clear the accumulated rotary encoder movement.
 *
 * @param[out] data Signed number of clicks since the previous read:
 *                  positive for right, negative for left and zero for no net
 *                  movement. If NULL, the accumulated value is not cleared.
 * @note Call from foreground code on the initialising core.
 */
void encoder_read(int *data)
{
    // Ensure a valid output pointer has been supplied
    if (!data)
        return;

    // Return no movement if the inputs are not initialised
    if (!input_initialised)
    {
        *data = 0;
        return;
    }

    // Disable local interrupts to protect the read-and-clear from the GPIO ISR
    const uint32_t irq_state = save_and_disable_interrupts();

    // Read and clear the accumulated encoder movement
    *data = encoder_delta;
    encoder_delta = 0;

    // Restore the previous interrupt state
    restore_interrupts(irq_state);

    // Report encoder movement outside the interrupt handler
    if (*data > 0)
        EVE_DEBUG_PRINTF("[%lu ms] IDM2040-21R: Encoder right (%+d).\n",
                         (unsigned long)GET_TIME(), *data);
    else if (*data < 0)
        EVE_DEBUG_PRINTF("[%lu ms] IDM2040-21R: Encoder left (%+d).\n",
                         (unsigned long)GET_TIME(), *data);
}

/**
 * @brief Initialise the active-low push-button GPIO and debounce state.
 */
static void button_init(void)
{
    // Disable button interrupts on the current core during initialisation
    gpio_set_irq_enabled(IDM2040_21R_BUTTON_PIN, GPIO_IRQ_EVENTS, false);

    // Configure the push-button as an input with a pull-up resistor
    gpio_init(IDM2040_21R_BUTTON_PIN);
    gpio_set_dir(IDM2040_21R_BUTTON_PIN, GPIO_IN);
    gpio_pull_up(IDM2040_21R_BUTTON_PIN);

    // Initialise the raw and debounced button states from the GPIO level
    button_raw_pressed = !gpio_get(IDM2040_21R_BUTTON_PIN);
    button_pressed = button_raw_pressed;

    // Initialise the debounce timestamp
    button_last_change = GET_TIME();

    EVE_DEBUG_PRINTF("[%lu ms] IDM2040-21R: Button initialised (GPIO %u, %s).\n",
                     (unsigned long)GET_TIME(),
                     IDM2040_21R_BUTTON_PIN,
                     button_pressed ? "pressed" : "released");
}

/**
 * @brief Read the debounced push-button event.
 *
 * @param[out] data Button event: IDM2040_21R_BUTTON_NONE,
 *                  IDM2040_21R_BUTTON_PRESS or IDM2040_21R_BUTTON_RELEASE.
 *                  If NULL, no event is processed.
 * @note Call regularly from foreground code on the initialising core.
 */
void button_read(int *data)
{
    // Ensure a valid output pointer has been supplied
    if (!data)
        return;

    // Initialise the button event
    *data = IDM2040_21R_BUTTON_NONE;

    // No button events are available until initialisation has completed
    if (!input_initialised)
        return;

    // Disable local interrupts to protect the button state and timestamp
    const uint32_t irq_state = save_and_disable_interrupts();

    // Check whether the raw button state has changed and remained stable
    // for the required debounce interval
    if ((button_raw_pressed != button_pressed) &&
        ((GET_TIME() - button_last_change) >=
         IDM2040_21R_BUTTON_DEBOUNCE_MS))
    {
        // Update the debounced button state
        button_pressed = button_raw_pressed;

        // Report the corresponding button event
        *data = button_pressed ?
                IDM2040_21R_BUTTON_PRESS : IDM2040_21R_BUTTON_RELEASE;
    }

    // Restore the previous interrupt state
    restore_interrupts(irq_state);

    // Report button events outside the interrupt handler
    if (*data == IDM2040_21R_BUTTON_PRESS)
        EVE_DEBUG_PRINTF("[%lu ms] IDM2040-21R: Button pressed.\n",
                         (unsigned long)GET_TIME());
    else if (*data == IDM2040_21R_BUTTON_RELEASE)
        EVE_DEBUG_PRINTF("[%lu ms] IDM2040-21R: Button released.\n",
                         (unsigned long)GET_TIME());
}

/**
 * @brief Initialise the rotary encoder and push-button and configure
 *        their shared GPIO interrupt callback.
 *
 * @return true if initialisation has completed or the inputs are
 *         already initialised.
 *
 * @note Call on the core responsible for input handling.
 *       This function configures that core's default GPIO callback.
 */
bool idm2040_21r_input_init(void)
{
    // Prevent duplicate initialisation
    if (input_initialised)
        return true;

    // Initialise the rotary encoder and push-button GPIOs
    encoder_init();
    button_init();

    // Register the default GPIO callback and enable channel A interrupts on this core
    gpio_set_irq_enabled_with_callback(IDM2040_21R_ENCODER_PIN_A,
                                       GPIO_IRQ_EVENTS, true, &gpio_callback);

    // Enable encoder channel B interrupts on this core using the same callback
    gpio_set_irq_enabled(IDM2040_21R_ENCODER_PIN_B, GPIO_IRQ_EVENTS, true);

    // Enable push-button interrupts on this core using the same callback
    gpio_set_irq_enabled(IDM2040_21R_BUTTON_PIN, GPIO_IRQ_EVENTS, true);

    // Record completion of the initialisation sequence
    input_initialised = true;

    EVE_DEBUG_PRINTF("[%lu ms] IDM2040-21R: Input initialisation complete.\n",
                (unsigned long)GET_TIME());

    return true;
}
