/**
 * @file idm2040_21r_input.h
 * @brief Rotary encoder and push-button support for the IDM2040-21R.
 * @note All functions must be called from foreground code on the same RP2040
 *       core. This module is not multicore-safe.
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

#ifndef _IDM2040_21R_INPUT_H
#define _IDM2040_21R_INPUT_H

/* Include required standard library headers */
#include <stdbool.h>

// RP2040 GPIO assignments
#define IDM2040_21R_BUTTON_PIN           21u
#define IDM2040_21R_ENCODER_PIN_A        23u
#define IDM2040_21R_ENCODER_PIN_B        24u

// Number of valid quadrature transitions per physical detent.
// Use 4 for full-cycle detents or 2 for half-cycle detents.
#ifndef IDM2040_21R_ENCODER_TRANSITIONS_PER_CLICK
#define IDM2040_21R_ENCODER_TRANSITIONS_PER_CLICK 4
#endif

#if (IDM2040_21R_ENCODER_TRANSITIONS_PER_CLICK != 4) && \
    (IDM2040_21R_ENCODER_TRANSITIONS_PER_CLICK != 2)
#error "Encoder transitions per click must be 2 or 4"
#endif

// Button debounce interval in milliseconds
#define IDM2040_21R_BUTTON_DEBOUNCE_MS   20u

// Button events returned by button_read()
#define IDM2040_21R_BUTTON_NONE          0
#define IDM2040_21R_BUTTON_PRESS         1
#define IDM2040_21R_BUTTON_RELEASE       2

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialise the rotary encoder and push-button and configure
 *        their shared GPIO interrupt callback.
 * @return true if initialisation has completed or the inputs are
 *         already initialised.
 * @note Call on the core responsible for input handling. This function
 *       configures that core's default GPIO callback. Do not replace the
 *       callback or enable these GPIO interrupts on the other core.
 */
bool idm2040_21r_input_init(void);

/**
 * @brief Read and clear the accumulated rotary encoder movement.
 * @param[out] data Signed movement since the previous read: positive for
 *                  right, negative for left, zero for no net movement.
 * @note If data is NULL, the accumulated movement is not cleared.
 *       Returns zero movement if the inputs are not initialised.
 * @note Call from foreground code on the initialising core.
 */
void encoder_read(int *data);

/**
 * @brief Update the debounced button state and read a button event.
 * @param[out] data IDM2040_21R_BUTTON_NONE, IDM2040_21R_BUTTON_PRESS
 *                  or IDM2040_21R_BUTTON_RELEASE.
 * @note If data is NULL, no event is processed. NONE indicates no change
 *       in debounced state or that the inputs are not initialised.
 *       The initial button state is sampled during setup without an event.
 * @note Call regularly from foreground code on the initialising core.
 */
void button_read(int *data);

#ifdef __cplusplus
}
#endif

#endif /* _IDM2040_21R_INPUT_H */