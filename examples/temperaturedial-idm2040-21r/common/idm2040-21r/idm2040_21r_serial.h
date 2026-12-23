/**
 * @file idm2040_21r_serial.h
 * @brief UART and RS485 serial communication interface for the IDM2040-21R.
 * @details Interrupt-driven reception and blocking transmission of raw bytes
 *          using 8N1 communication without hardware flow control.
 * @note Initialise and access the driver on the same RP2040 core. Local IRQ
 *       masking is not inter-core synchronisation. In the dual-core example,
 *       Core 0 must use the asynchronous interface instead.
 * @note Both UARTs and their IRQ handlers are reserved; disable UART stdio.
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

/* Include required standard library headers */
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
    IDM2040_21R_UART = 0, /**< External UART (UART0). */
    IDM2040_21R_RS485     /**< Half-duplex RS485 (UART1). */
} IDM2040_21R_SERIAL_PORT;

/* CONSTANTS ***********************************************************************/

// Receive error flags, combined per port and cleared on retrieval
// Receive error flags, combined per port and cleared on retrieval
#define IDM2040_21R_RX_OVERFLOW   0x01u /**< Software buffer full; newest byte discarded. */
#define IDM2040_21R_RX_UART_ERROR 0x02u /**< Framing, parity, break or overrun error. */
#define IDM2040_21R_RX_ECHO_ERROR 0x04u /**< RS485 local echo verification failed. */

// Transmission error flags
#define IDM2040_21R_TX_NOT_INITIALISED 0x01u
#define IDM2040_21R_TX_INVALID_PARAM    0x02u
#define IDM2040_21R_TX_LENGTH_ERROR     0x04u
#define IDM2040_21R_TX_RX_PENDING       0x08u
#define IDM2040_21R_TX_ECHO_TIMEOUT     0x10u
#define IDM2040_21R_TX_ECHO_MISMATCH    0x20u

/* FUNCTION PROTOTYPES *************************************************************/

/**
 * @brief Initialise both serial interfaces and their receive interrupts.
 * @param uart_baud Requested UART baud rate (non-zero).
 * @param rs485_baud Requested RS485 baud rate (1 to 500000).
 * @return true on completion; false for invalid rates or repeated initialisation.
 * @note Call on the owning core; UART IRQs must remain disabled on the other core.
 *       Actual baud rates may differ due to divider rounding.
 */
bool idm2040_21r_serial_init(uint32_t uart_baud, uint32_t rs485_baud);

/**
 * @brief Read and consume available received bytes without blocking.
 * @param port Serial interface.
 * @param[out] data Destination buffer with room for length bytes.
 * @param length Maximum number of bytes to read.
 * @return Number of bytes read, or zero if unavailable or invalid.
 * @note Returns raw bytes without a string terminator or message framing.
 *       Read regularly to avoid overflowing the 511-byte usable RX buffer.
 * @note Does not retrieve or clear receive error flags, or discard
 *       buffered data when receive errors are detected.
 * @see serial_read_with_errors()
 * @see serial_get_rx_errors()
 */
size_t serial_read(IDM2040_21R_SERIAL_PORT port, uint8_t *data, size_t length);

/**
 * @brief Read received data and optionally retrieve accumulated receive errors.
 * @param port Serial interface.
 * @param[out] data Destination buffer with room for length bytes.
 * @param length Maximum number of bytes to read.
 * @param[out] errors Accumulated receive error flags, or NULL to disable
 *                   error retrieval and buffer discarding.
 * @return Number of bytes read, or zero if unavailable, invalid or discarded.
 * @note When error retrieval is enabled, error flags are retrieved and
 *       cleared under the same interrupt protection as receive buffer access.
 *       Buffered data is discarded if receive errors are detected.
 * @note Returns raw bytes without a string terminator or message framing.
 */
size_t serial_read_with_errors(IDM2040_21R_SERIAL_PORT port, uint8_t *data, size_t length, uint32_t *errors);

/**
 * @brief Transmit data and wait for completion, including RS485 echo checking.
 * @param port Serial interface.
 * @param data Source buffer (non-NULL).
 * @param length Number of bytes to transmit (maximum 256 for RS485).
 * @return true on success; false for invalid requests or RS485 failure.
 * @note Call from foreground code with interrupts enabled. A valid zero-length
 *       request succeeds without transmitting.
 * @note RS485 requires bus ownership and an empty receive buffer and FIFO.
 * @note Failure may occur after transmission, leaving unread echo data.
 *       Local echo is not a remote acknowledgement; no automatic retry is made.
 */
bool serial_write(IDM2040_21R_SERIAL_PORT port, const uint8_t *data, size_t length);

/**
 * @brief Retrieve and clear accumulated receive error flags.
 * @param port Serial interface.
 * @return Combined error flags, or zero if none are present or the port is invalid.
 * @note Flags indicate occurrence, not counts. Buffered data is not cleared.
 *       Echo verification failures are reported by serial_write().
 */
uint32_t serial_get_rx_errors(IDM2040_21R_SERIAL_PORT port);

/**
 * @brief Retrieve the error flags from the most recent transmission attempt.
 * @return Transmission error flags, or zero if no errors occurred.
 * @note The flags are reset at the start of each serial_write() call.
 */
uint32_t serial_get_tx_errors(void);

#ifdef __cplusplus
}
#endif

#endif // _IDM2040_21R_SERIAL_H
