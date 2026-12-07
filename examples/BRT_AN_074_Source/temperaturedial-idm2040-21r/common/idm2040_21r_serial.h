/**
 * @file idm2040_21r_serial.h
 * @brief UART and RS485 serial communication support for the IDM2040-21R.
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

#ifndef _IDM2040_21R_SERIAL_H
#define _IDM2040_21R_SERIAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* TYPES ***************************************************************************/

// Available serial interfaces
typedef enum
{
    IDM2040_21R_UART = 0,
    IDM2040_21R_RS485
} IDM2040_21R_SERIAL_PORT;

/* CONSTANTS ***********************************************************************/

// Receive error flags
#define IDM2040_21R_RX_OVERFLOW   0x01u
#define IDM2040_21R_RX_UART_ERROR 0x02u

/* FUNCTION PROTOTYPES *************************************************************/

/**
 * @brief Initialise both IDM2040-21R serial interfaces.
 * @param uart_baud UART baud rate.
 * @param rs485_baud RS485 baud rate (maximum 500000).
 * @return true if initialisation is successful, otherwise false.
 * @note Initialise and access the serial interfaces from the same RP2040 core.
 */
bool idm2040_21r_serial_init(uint32_t uart_baud, uint32_t rs485_baud);

/**
 * @brief Read available received data without blocking.
 * @param port Serial interface.
 * @param[out] data Destination buffer.
 * @param length Maximum number of bytes to read.
 * @return Number of bytes read.
 */
size_t serial_read(IDM2040_21R_SERIAL_PORT port, uint8_t *data, size_t length);

/**
 * @brief Transmit data and wait for transmission to complete.
 * @param port Serial interface.
 * @param data Source buffer.
 * @param length Number of bytes to transmit.
 * @return true if successful, otherwise false.
 * @note RS485 transmission includes local echo verification and requires
 *       bus ownership and an empty receive buffer.
 *       Call from foreground code with interrupts enabled.
 */
bool serial_write(IDM2040_21R_SERIAL_PORT port, const uint8_t *data, size_t length);

/**
 * @brief Retrieve and clear the accumulated receive error flags.
 * @param port Serial interface.
 * @return Receive error flags, or zero if no errors are present.
 */
uint32_t serial_get_rx_errors(IDM2040_21R_SERIAL_PORT port);

#ifdef __cplusplus
}
#endif

#endif // _IDM2040_21R_SERIAL_H