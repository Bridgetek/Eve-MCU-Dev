/**
 * @file idm2040_21r_serial_async.c
 * @brief Core 1 serial processing and inter-core queues for the IDM2040-21R.
 * @details Core 0 queues requests and processes events; Core 1 owns the
 *          UART and RS485 driver, keeping blocking transfers off Core 0.
 * @note Call the public asynchronous interface from Core 0 only.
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

/* Include IDM2040-21R asynchronous serial header */
#include "idm2040_21r_serial_async.h"

/* Include required standard library headers */
#include <string.h>

/* Include required Pico SDK headers */
#include <pico/multicore.h>
#include <pico/util/queue.h>
#include <pico/time.h>
#include <hardware/irq.h>
#include <hardware/sync.h>

/* Include the EVE macros and settings derived from the EVE configuration */
#include <EVE_settings.h>

#if !defined(EVE_MODULE) || (EVE_MODULE != EVE_IDM204021R)
#error "Asynchronous serial interface support requires the IDM2040-21R module."
#endif // EVE_MODULE

/* CONSTANTS ***********************************************************************/

// Inter-core queue capacities (number of entries)
#define SERIAL_TX_QUEUE_SIZE    8u
#define SERIAL_EVENT_QUEUE_SIZE 32u

// Delay between Core 1 service iterations; RX remains interrupt-driven
#define SERIAL_SERVICE_US       100u

// Initialisation timeout after Core 1 has been launched (ms)
#define SERIAL_INIT_TIMEOUT_MS 1000u

/* TYPES ***************************************************************************/

// Transmission request containing its own copy of the source data
typedef struct
{
    IDM2040_21R_SERIAL_PORT port;
    size_t length;
    uint8_t data[SERIAL_ASYNC_DATA_SIZE];
} SERIAL_TX_REQUEST;

/* LOCAL VARIABLES ****************************************************************/

// Multicore-safe queues: Core 0 produces TX requests, Core 1 produces events
static queue_t tx_queue;
static queue_t event_queue;

// Configuration written before launch and read by Core 1
static uint32_t serial_uart_baud;
static uint32_t serial_rs485_baud;

// Core 0 only: prevent repeated launches and track successful initialisation
static bool serial_core_started = false;
static bool serial_async_initialised = false;

/* FUNCTIONS ***********************************************************************/

/* Core 1 serial processing */

/**
 * @brief Process a queued serial transmission request.
 * @note Called exclusively from Core 1.
 */
static void serial_process_tx(void)
{
    SERIAL_TX_REQUEST request;

    // Ensure space is available for the transmission result
    if (queue_is_full(&event_queue))
        return;

    // Retrieve the next queued transmission request
    if (!queue_try_remove(&tx_queue, &request))
        return;

    SERIAL_EVENT event = {0};

    event.type = SERIAL_EVENT_TX_COMPLETE;
    event.port = request.port;
    event.length = request.length;

    // Retain the original requested data for reporting
    memcpy(event.data, request.data, request.length);

    // Perform the blocking serial transmission on Core 1
    event.success = serial_write(request.port, request.data, request.length);

    // Retrieve any errors associated with the transmission
    event.errors = serial_get_tx_errors();

    // Return the transmission result to Core 0
    queue_add_blocking(&event_queue, &event);
}

/**
 * @brief Forward available received bytes to Core 0.
 * @param port Serial interface.
 * @note Receive events do not necessarily represent complete messages.
 */
static void serial_process_rx(IDM2040_21R_SERIAL_PORT port)
{
    // Retain buffered data if the event queue is full; RX may still overflow
    if (queue_is_full(&event_queue))
        return;

    // Identify the interface associated with the received data
    SERIAL_EVENT event = {0};

    event.type = SERIAL_EVENT_RX_DATA;
    event.port = port;

    // Read up to one event payload without waiting for additional data
    event.length = serial_read(port, event.data, sizeof(event.data));

    // Forward an event only when received bytes are available
    if (event.length)
        queue_add_blocking(&event_queue, &event);
}

/**
 * @brief Forward accumulated receive error flags to Core 0.
 * @param port Serial interface.
 */
static void serial_process_errors(IDM2040_21R_SERIAL_PORT port)
{
    // Ensure errors can be reported before reading and clearing the flags
    if (queue_is_full(&event_queue))
        return;

    SERIAL_EVENT event = {0};

    event.type = SERIAL_EVENT_RX_ERROR;
    event.port = port;
    // Retrieve and clear the accumulated error flags for this interface
    event.errors = serial_get_rx_errors(port);

    // Forward an event only when errors have occurred
    if (event.errors)
        queue_add_blocking(&event_queue, &event);
}

/**
 * @brief Core 1 entry point for serial communication processing.
 * @note Initialises the serial driver and runs continuously without returning.
 */
static void serial_core1_entry(void)
{
    SERIAL_EVENT event = {0};

    // Initialise both UARTs and enable their receive interrupts on Core 1
    event.type = SERIAL_EVENT_INIT;
    event.success = idm2040_21r_serial_init(serial_uart_baud, serial_rs485_baud);

    // Report the result before entering the service loop or becoming inactive
    queue_add_blocking(&event_queue, &event);

    // On failure, park Core 1; Core 0 has been notified via the event queue
    if (!event.success)
    {
        // Wait for interrupts without entering the serial service loop
        while (true)
            __wfi();
    }

    while (true)
    {
        // Process at most one queued transmission per iteration
        serial_process_tx();

        // Forward available received data from both interfaces
        serial_process_rx(IDM2040_21R_UART);
        serial_process_rx(IDM2040_21R_RS485);

        // Forward accumulated errors from both interfaces
        serial_process_errors(IDM2040_21R_UART);
        serial_process_errors(IDM2040_21R_RS485);

        // Avoid alarm-based delays while allowing UART receive interrupts
        busy_wait_us_32(SERIAL_SERVICE_US);
    }
}

/* Core 0 application interface */

/**
 * @brief Launch Core 1 and initialise both serial interfaces.
 * @param uart_baud UART baud rate.
 * @param rs485_baud RS485 baud rate (maximum 500000).
 * @return true on successful initialisation, otherwise false.
 * @note The initialisation timeout applies after the blocking core launch.
 */
bool idm2040_21r_serial_async_init(uint32_t uart_baud, uint32_t rs485_baud)
{
    // Reject invalid baud rates and repeated Core 1 launches
    if (serial_core_started || !uart_baud || !rs485_baud || rs485_baud > 500000u)
    {
        return false;
    }

    // Store configuration before launching Core 1
    serial_uart_baud = uart_baud;
    serial_rs485_baud = rs485_baud;

    // Initialise both queues before Core 1 can access them
    if (!queue_init(&tx_queue, sizeof(SERIAL_TX_REQUEST), SERIAL_TX_QUEUE_SIZE))
    {
        return false;
    }

    // Allocate the queue used to return communication events to Core 0
    if (!queue_init(&event_queue, sizeof(SERIAL_EVENT), SERIAL_EVENT_QUEUE_SIZE))
    {
        // Release the TX queue if event queue allocation fails
        queue_free(&tx_queue);
        return false;
    }

    // UART interrupts must only be enabled on the serial communication core
    irq_set_enabled(UART0_IRQ, false);
    irq_set_enabled(UART1_IRQ, false);

    // Start the serial worker on Core 1
    serial_core_started = true;
    multicore_launch_core1(serial_core1_entry);

    // Wait for the initialisation event with a timeout
    const absolute_time_t timeout = make_timeout_time_ms(SERIAL_INIT_TIMEOUT_MS);

    SERIAL_EVENT event;

    // Poll for the initialisation result instead of waiting indefinitely
    while (!queue_try_remove(&event_queue, &event))
    {
        // On timeout, retain the queues and launch state as Core 1 may still be running
        if (time_reached(timeout))
            return false;

        tight_loop_contents();
    }

    // Enable the public interface only on successful initialisation
    serial_async_initialised = (event.type == SERIAL_EVENT_INIT && event.success);

    return serial_async_initialised;
}

/**
 * @brief Queue a transmission request without waiting for transmission.
 * @param port Serial interface.
 * @param data Source buffer, copied before return.
 * @param length Number of bytes to transmit (1 to SERIAL_ASYNC_DATA_SIZE).
 * @return true if queued; false for invalid requests or a full queue.
 * @note The transmission result is returned separately as an event.
 */
bool serial_async_write(IDM2040_21R_SERIAL_PORT port,
                        const uint8_t *data, size_t length)
{
    // Validate the transmission request
    if (!serial_async_initialised || !data ||
        !length || length > SERIAL_ASYNC_DATA_SIZE)
    {
        return false;
    }

    // Reject unsupported serial interface identifiers
    if (port != IDM2040_21R_UART && port != IDM2040_21R_RS485)
        return false;

    // Prepare a self-contained transmission request for Core 1
    SERIAL_TX_REQUEST request = {0};

    request.port = port;
    request.length = length;

    // Copy the payload so Core 1 does not depend on the caller's buffer
    memcpy(request.data, data, length);

    // Copy the request into the queue; return false rather than wait for space
    return queue_try_add(&tx_queue, &request);
}

/**
 * @brief Retrieve an available communication event without blocking.
 * @param[out] event Destination event structure.
 * @return true if retrieved, otherwise false.
 */
bool serial_async_get_event(SERIAL_EVENT *event)
{
    // Validate the initialisation state and destination event pointer
    if (!serial_async_initialised || !event)
        return false;

    // Return false immediately if no communication event is available
    return queue_try_remove(&event_queue, event);
}
