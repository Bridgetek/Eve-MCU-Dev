/**
 * @file idm2040_21r_serial.c
 * @brief UART and RS485 serial communication support for the IDM2040-21R.
 * @details Interrupt-driven reception, blocking transmission and RS485
 *          driver enable control and local echo verification.
 * @note Initialise and access the driver on the same RP2040 core. Local
 *       interrupt masking does not provide inter-core synchronisation.
 * @note Both UART peripherals and their IRQ handlers are reserved by this
 *       driver. UART0 must not be used for standard I/O.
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

/* Include IDM2040-21R serial header */
#include "idm2040_21r_serial.h"

/* Include required Pico SDK headers */
#include "pico/time.h"
#include "hardware/gpio.h"
#include "hardware/uart.h"
#include "hardware/irq.h"
#include "hardware/sync.h"

/* Include the EVE macros and settings derived from the EVE configuration */
#include <EVE_settings.h>

/* Include the EVE debug-output macros */
#include <EVE_debug.h>

#if !defined(EVE_MODULE) || (EVE_MODULE != EVE_IDM204021R)
#error "UART and RS485 serial interface support requires the IDM2040-21R module."
#endif // EVE_MODULE

/* CONSTANTS ***********************************************************************/

// External UART interface (UART0)
#define SERIAL_UART      uart0
#define UART_TX_PIN      0u
#define UART_RX_PIN      1u
#define UART_PARITY      UART_PARITY_NONE

// Half-duplex RS485 interface (UART1)
#define SERIAL_RS485     uart1
#define RS485_TX_PIN     8u
#define RS485_RX_PIN     9u
#define RS485_POL_PIN    16u // Transceiver polarity control
#define RS485_DE_PIN     27u // Active-high driver enable
#define RS485_PARITY     UART_PARITY_NONE
#define RS485_POLARITY   0u

// Driver settling time before transmission (us)
#define RS485_DE_SETUP_US 10u

// Power-of-two buffer size for mask-based wrapping. One slot is reserved
// to distinguish full from empty, leaving 511 usable bytes per interface.
#define RX_BUFFER_SIZE   512u
#define RX_BUFFER_MASK   (RX_BUFFER_SIZE - 1u)

// Limit RS485 TX to 256 bytes, leaving room for echo and incoming data.
#define RS485_TX_MAX     (RX_BUFFER_SIZE / 2u)

// UART DR bits 11:8: overrun, break, parity and framing errors.
#define RX_DR_ERROR_MASK 0x0F00u

/* TYPES ***************************************************************************/

// Receive state shared by the ISR and foreground code on the owning core.
typedef struct
{
    uint8_t data[RX_BUFFER_SIZE];
    volatile uint32_t head;   // Next write position (ISR)
    volatile uint32_t tail;   // Next read position (foreground)
    volatile uint32_t errors; // Accumulated receive error flags
} SERIAL_RX_BUFFER;

/* LOCAL VARIABLES ****************************************************************/

// Independent receive buffers, initially empty (head == tail)
static SERIAL_RX_BUFFER uart_rx;
static SERIAL_RX_BUFFER rs485_rx;

// Timeout for missing echo bytes after transmission (us)
static uint32_t rs485_echo_timeout_us;

// Serial interface initialisation state
static bool serial_initialised = false;

// Error flags from the most recent transmission attempt
static uint32_t serial_tx_errors = 0;

/* FUNCTIONS ***********************************************************************/

/**
 * @brief Drain the receive FIFO into the associated software ring buffer.
 * @param uart UART peripheral.
 * @param rx Receive ring buffer.
 * @note Called from the owning core's UART ISR. Invalid bytes and bytes
 *       that cannot be stored are discarded and flagged.
 */
static void serial_rx_irq(uart_inst_t *uart, SERIAL_RX_BUFFER *rx)
{
    // Process all available bytes in the hardware receive FIFO
    while (uart_is_readable(uart))
    {
        // Read DR directly to preserve the receive error bits
        const uint32_t raw = uart_get_hw(uart)->dr;

        // Discard invalid entries and retain the error flag
        if (raw & RX_DR_ERROR_MASK)
        {
            rx->errors |= IDM2040_21R_RX_UART_ERROR;
            continue;
        }

        // Calculate the next write position with index wrapping
        const uint32_t head = rx->head;
        const uint32_t next = (head + 1u) & RX_BUFFER_MASK;

        // Buffer full: discard the newest byte rather than overwrite unread data
        if (next == rx->tail)
        {
            rx->errors |= IDM2040_21R_RX_OVERFLOW;
            continue;
        }

        // Store the byte before publishing the new write position
        rx->data[head] = (uint8_t)raw;
        rx->head = next;
    }
}

/**
 * @brief UART0 receive interrupt handler.
 */
static void uart_rx_irq_handler(void)
{
    serial_rx_irq(SERIAL_UART, &uart_rx);
}

/**
 * @brief UART1 RS485 receive interrupt handler.
 * @note Also receives the local echo during transmission.
 */
static void rs485_rx_irq_handler(void)
{
    serial_rx_irq(SERIAL_RS485, &rs485_rx);
}

/**
 * @brief Configure a UART peripheral for interrupt-driven reception.
 * @param uart UART peripheral.
 * @param baud Requested baud rate.
 * @param tx_pin Transmit GPIO.
 * @param rx_pin Receive GPIO.
 * @param parity UART parity configuration.
 * @param irq UART interrupt number.
 * @param handler UART interrupt handler.
 * @return Actual baud rate after divider rounding.
 * @note The corresponding IRQ must remain disabled on the other core.
 */
static uint32_t serial_uart_init(uart_inst_t *uart, uint32_t baud,
                                 uint tx_pin, uint rx_pin,
                                 uart_parity_t parity,
                                 uint irq, irq_handler_t handler)
{
    // Disable the UART interrupt during configuration
    irq_set_enabled(irq, false);

    // Hold the serial pins high before configuring the UART
    gpio_pull_up(tx_pin);
    gpio_pull_up(rx_pin);

    // Initialise the UART peripheral
    const uint32_t actual_baud = uart_init(uart, baud);

    // Configure the transmit and receive GPIO functions
    gpio_set_function(tx_pin, GPIO_FUNC_UART);
    gpio_set_function(rx_pin, GPIO_FUNC_UART);

    // Disable hardware flow control
    uart_set_hw_flow(uart, false, false);

    // Configure 8 data bits, one stop bit and the selected parity
    uart_set_format(uart, 8, 1, parity);

    // Enable the hardware FIFOs
    uart_set_fifo_enabled(uart, true);

    // Register the exclusive UART interrupt handler
    irq_set_exclusive_handler(irq, handler);

    // Enable RX and receive timeout interrupts, but not TX interrupts
    uart_set_irqs_enabled(uart, true, false);

    // Enable the UART interrupt on the executing core
    irq_set_enabled(irq, true);

    return actual_baud;
}

/**
 * @brief Initialise both serial interfaces and their receive interrupts.
 * @param uart_baud UART0 baud rate (non-zero).
 * @param rs485_baud UART1 baud rate (1 to 500000 for MAX33072E).
 * @return true on completion; false for invalid rates or repeated initialisation.
 * @note Call on the core that will own the serial interfaces.
 */
bool idm2040_21r_serial_init(uint32_t uart_baud, uint32_t rs485_baud)
{
    // Validate the requested baud rates and initialisation state
    if (serial_initialised || !uart_baud || !rs485_baud ||
        rs485_baud > 500000u)
    {
        return false;
    }

    // Initialise DE low to leave the RS485 driver disabled
    gpio_init(RS485_DE_PIN);
    gpio_put(RS485_DE_PIN, 0);
    gpio_set_dir(RS485_DE_PIN, GPIO_OUT);

    // Configure the RS485 transceiver polarity
    gpio_init(RS485_POL_PIN);
    gpio_put(RS485_POL_PIN, RS485_POLARITY);
    gpio_set_dir(RS485_POL_PIN, GPIO_OUT);

    // Initialise the UART interface
    serial_uart_init(SERIAL_UART, uart_baud,
                     UART_TX_PIN, UART_RX_PIN,
                     UART_PARITY, UART0_IRQ,
                     uart_rx_irq_handler);

    // Initialise the RS485 interface
    const uint32_t actual_baud =
        serial_uart_init(SERIAL_RS485, rs485_baud,
                         RS485_TX_PIN, RS485_RX_PIN,
                         RS485_PARITY, UART1_IRQ,
                         rs485_rx_irq_handler);

    // Allow 32 bit periods at the actual baud rate plus a 5000 us margin
    rs485_echo_timeout_us = 5000u + (32000000u / actual_baud);

    // Enable access to the serial interfaces once configuration is complete
    serial_initialised = true;

    // Report the requested baud rates
    EVE_DEBUG_PRINTF("[%lu ms] IDM2040-21R: Serial initialisation complete "
                "(UART: %lu baud, RS485: %lu baud).\n",
                (unsigned long)to_ms_since_boot(get_absolute_time()),
                (unsigned long)uart_baud,
                (unsigned long)rs485_baud);

    return true;
}

/**
 * @brief Select the receive buffer for the requested serial interface.
 * @param port Serial interface.
 * @return Pointer to the receive buffer, or NULL for an invalid interface.
 */
static SERIAL_RX_BUFFER *serial_rx_buffer(IDM2040_21R_SERIAL_PORT port)
{
    if (port == IDM2040_21R_UART)
        return &uart_rx;

    if (port == IDM2040_21R_RS485)
        return &rs485_rx;

    return NULL;
}

/**
 * @brief Read received data and optionally retrieve accumulated receive errors.
 * @details When error retrieval is enabled, accumulated receive errors
 *          are retrieved and cleared under the same interrupt protection
 *          as the receive buffer. If errors are detected, buffered data
 *          is discarded instead of being returned.
 * @param port Serial interface.
 * @param[out] data Destination buffer with room for length bytes.
 * @param length Maximum number of bytes to read.
 * @param[out] errors Accumulated receive error flags, or NULL to disable
 *                   error retrieval and buffer discarding.
 * @return Number of bytes read, or zero if unavailable, invalid or discarded.
 * @note Returns raw bytes without a string terminator or message framing.
 */
size_t serial_read_with_errors(IDM2040_21R_SERIAL_PORT port,
                               uint8_t *data, size_t length,
                               uint32_t *errors)
{
    SERIAL_RX_BUFFER *rx = serial_rx_buffer(port);

    // Initialise the returned error flags
    if (errors)
        *errors = 0;

    // Validate the serial interface and destination buffer
    if (!serial_initialised || !rx || !data)
        return 0;

    size_t count = 0;

    // Protect the receive buffer and error flags from the RX ISR
    const uint32_t irq_state = save_and_disable_interrupts();

    // Retrieve and clear accumulated receive errors
    if (errors)
    {
        *errors = rx->errors;
        rx->errors = 0;

        // Discard potentially corrupted buffered data
        if (*errors)
        {
            rx->tail = rx->head;

            restore_interrupts(irq_state);
            return 0;
        }
    }

    // Consume available bytes until the destination or buffer is exhausted
    while (count < length && rx->tail != rx->head)
    {
        data[count++] = rx->data[rx->tail];

        // Advance and wrap the read position
        rx->tail = (rx->tail + 1u) & RX_BUFFER_MASK;
    }

    // Restore the previous interrupt state
    restore_interrupts(irq_state);

    return count;
}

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
size_t serial_read(IDM2040_21R_SERIAL_PORT port, uint8_t *data, size_t length)
{
    return serial_read_with_errors(port, data, length, NULL);
}

/**
 * @brief Verify and consume the RS485 local echo.
 * @param data Original transmitted data.
 * @param length Number of transmitted bytes.
 * @return Zero on success, otherwise the associated TX error flag.
 * @note The receive buffer must be empty before transmission begins.
 */
static uint32_t rs485_check_echo(const uint8_t *data, size_t length)
{
    // Record the start time for echo verification
    const uint32_t start = time_us_32();

    for (size_t i = 0; i < length; i++)
    {
        // Wait for the next echoed byte
        while (rs485_rx.tail == rs485_rx.head)
        {
            // Check whether the overall echo timeout has expired
            if ((uint32_t)(time_us_32() - start) >= rs485_echo_timeout_us)
                return IDM2040_21R_TX_ECHO_TIMEOUT;

            tight_loop_contents();
        }

        // Disable local interrupts to protect the receive buffer
        const uint32_t irq_state = save_and_disable_interrupts();

        // Check the received byte against the transmitted byte
        const uint32_t tail = rs485_rx.tail;

        if (rs485_rx.data[tail] != data[i])
        {
            restore_interrupts(irq_state);
            return IDM2040_21R_TX_ECHO_MISMATCH;
        }

        // Consume the verified echo byte
        rs485_rx.tail = (tail + 1u) & RX_BUFFER_MASK;

        // Restore the previous interrupt state
        restore_interrupts(irq_state);
    }

    return 0;
}

/**
 * @brief Transmit data and wait for transmission to complete.
 * @param port Serial interface.
 * @param data Source buffer.
 * @param length Number of bytes to transmit.
 * @return true on completion, including verified RS485 echo,
 *         otherwise false.
 * @note Call from foreground code with interrupts enabled.
 *       RS485 requires bus ownership and an empty receive buffer.
 * @note Transmission errors can be retrieved using serial_get_tx_errors().
 */
bool serial_write(IDM2040_21R_SERIAL_PORT port,
                  const uint8_t *data, size_t length)
{
    // Clear errors from the previous transmission attempt
    serial_tx_errors = 0;

    // Ensure the serial interfaces have been initialised
    if (!serial_initialised)
    {
        serial_tx_errors = IDM2040_21R_TX_NOT_INITIALISED;
        return false;
    }

    // Validate the serial interface and source buffer
    if (!data || !serial_rx_buffer(port))
    {
        serial_tx_errors = IDM2040_21R_TX_INVALID_PARAM;
        return false;
    }

    // Nothing to transmit
    if (!length)
        return true;

    // Transmit data using the UART interface
    if (port == IDM2040_21R_UART)
    {
        // Write the data to the UART
        uart_write_blocking(SERIAL_UART, data, length);

        // Wait for transmission of the final stop bit
        uart_tx_wait_blocking(SERIAL_UART);

        return true;
    }

    // Ensure the RS485 transmission length is supported
    if (length > RS485_TX_MAX)
    {
        serial_tx_errors = IDM2040_21R_TX_LENGTH_ERROR;
        return false;
    }

    // Ensure no unread data is present before receiving the local echo
    if (rs485_rx.head != rs485_rx.tail ||
        uart_is_readable(SERIAL_RS485))
    {
        serial_tx_errors = IDM2040_21R_TX_RX_PENDING;
        return false;
    }

    // Enable the RS485 transmitter
    gpio_put(RS485_DE_PIN, 1);

    // Allow the RS485 driver to settle
    sleep_us(RS485_DE_SETUP_US);

    // Transmit the data
    uart_write_blocking(SERIAL_RS485, data, length);

    // Wait for transmission of the final stop bit
    uart_tx_wait_blocking(SERIAL_RS485);

    // Disable the RS485 transmitter and release the bus
    gpio_put(RS485_DE_PIN, 0);

    // Verify the local echo and record any transmission errors
    serial_tx_errors = rs485_check_echo(data, length);

    // Invalidate received data if local echo verification fails
    if (serial_tx_errors)
    {
        const uint32_t irq_state = save_and_disable_interrupts();

        rs485_rx.errors |= IDM2040_21R_RX_ECHO_ERROR;

        restore_interrupts(irq_state);
    }

    return (serial_tx_errors == 0);
}

/**
 * @brief Retrieve and clear accumulated receive error flags.
 * @param port Serial interface.
 * @return Combined error flags, or zero if none are present or the port is invalid.
 * @note Clears flags only, not buffered data; flags are not error counts.
 */
uint32_t serial_get_rx_errors(IDM2040_21R_SERIAL_PORT port)
{
    SERIAL_RX_BUFFER *rx = serial_rx_buffer(port);

    // Validate the serial interface
    if (!serial_initialised || !rx)
        return 0;

    // Protect the read-and-clear operation from the local RX ISR
    const uint32_t irq_state = save_and_disable_interrupts();

    // Capture and clear the sticky error flags without discarding received data
    const uint32_t errors = rx->errors;
    rx->errors = 0;

    // Restore the previous interrupt state
    restore_interrupts(irq_state);

    return errors;
}

/**
 * @brief Retrieve the error flags from the most recent transmission attempt.
 * @return Transmission error flags, or zero if no errors occurred.
 */
uint32_t serial_get_tx_errors(void)
{
    // Return the errors recorded by the most recent serial_write() call
    return serial_tx_errors;
}
