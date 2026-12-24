/**
 * @file EVE_Linux_RPi.c
 * @details Platform-specific code for controlling EVE on Raspberry Pi devices.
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

// NOTE: libgpiod-dev must be installed!

// Guard against being used for incorrect CPU type.
#if defined(PLATFORM_RASPBERRYPI)

#pragma message "Compiling " __FILE__ " for Raspberry Pi"

/* EVE MCU HEADER */

#include <string.h>
#include <stdio.h>
#include <stdint.h> // for Uint8/16/32 and Int8/16/32 data types
#include <stdlib.h>
#include <unistd.h>
#include <endian.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>
#include <linux/types.h>
#include <linux/spi/spidev.h>
#include <gpiod.h>

// Pin definitions
/*
    J8 Pin 19 - MOSI (SPI0_D1)
    J8 Pin 21 - MISO (SPI0_D0)
    J8 Pin 23 - SCLK (SPI0_SCLK)
    J8 Pin 22 - CS (GPIO25) - Note this is not the SPI0_CS0 pin
    J8 Pin 18 - PD# (GPIO24) - Powerdown pin
    J8 Pin 16 - INT# (GPIO23) - Interrupt pin
*/
/* Chip select pin */
#ifndef EVE_PIN_CS
#define EVE_PIN_CS   25
#endif  // EVE_PIN_CS
/* Powerdown pin */
#ifndef EVE_PIN_PD
#define EVE_PIN_PD   24
#endif  // EVE_PIN_PD
/* Interrupt pin */
#ifndef EVE_PIN_INT
#define EVE_PIN_INT  23
#endif  // EVE_PIN_INT

#define str(s) xstr(s)
#define xstr(s) #s

/* EVE MCU HEADER END */

/* EVE MCU */

// This is the Linux Platform specific section and and contains the functions which
// enable the GPIO and SPI interfaces.

// ------------------ Platform specific initialisation  ------------------------

static int spiHandle = 0;

const char *SPI_device = "/dev/spidev0.0";
const char *GPIO_chip = "gpiochip0";
struct gpiod_chip *gpio_chip = NULL;
unsigned int GPIO_pd_line_num = EVE_PIN_PD;  // GPIO pin number
struct gpiod_line *gpio_pd_line = NULL;
unsigned int GPIO_cs_line_num = EVE_PIN_CS;  // GPIO pin number
struct gpiod_line *gpio_cs_line = NULL;
unsigned int GPIO_int_line_num = EVE_PIN_INT;  // GPIO pin number
struct gpiod_line *gpio_int_line = NULL;

int Platform_Init(void)
{
    spiHandle = open(SPI_device, O_RDWR);
    if (spiHandle == -1)
    {
        printf("Please make sure /dev/spidev1.0 is enabled. The raspi-config\n");
        printf("configuration tool can enable \"SPI\" under the section\n");
        printf("\"Interfacing Options\". \n");

        return -1;
    }

    // Set SPI clock speed to 1 MHz - See the notes for EVE_SPI_TIMEOUT in the MCU.h file. */
    uint32_t speed = 1000000;
    ioctl(spiHandle, SPI_IOC_WR_MAX_SPEED_HZ, &speed );
    // Initialize SPIM HW
    uint8_t lsb = 0;
    ioctl(spiHandle, SPI_IOC_WR_LSB_FIRST, &lsb );
    uint32_t mode = SPI_MODE_0;
    ioctl(spiHandle, SPI_IOC_WR_MODE, &mode );

    // Open GPIO chip
    gpio_chip = gpiod_chip_open_by_name(GPIO_chip);
    if (!gpio_chip)
    {
        fprintf(stderr, "Failed: gpiod_chip_open_by_name\n");
        exit(-1);
    }
    
    // Get line
    gpio_pd_line = gpiod_chip_get_line(gpio_chip, GPIO_pd_line_num);
    if (!gpio_pd_line) 
    {
        fprintf(stderr, "Failed: gpiod_chip_get_line GPIO_pd_line_num\n");
        gpiod_chip_close(gpio_chip);
        exit(-1);
    }
    // Request line as output
    if (gpiod_line_request_output(gpio_pd_line, "eve", 0) < 0) 
    {
        fprintf(stderr, "Failed: gpiod_line_request_output\n");
        gpiod_chip_close(gpio_chip);
        exit(-1);
    }
    // Set high
    if (gpiod_line_set_value(gpio_pd_line, 1) < 0) 
    {
        fprintf(stderr, "Failed: gpiod_line_set_value\n");
        gpiod_chip_close(gpio_chip);
        exit(-1);
    }
    gpio_cs_line = gpiod_chip_get_line(gpio_chip, GPIO_cs_line_num);
    if (!gpio_cs_line) 
    {
        fprintf(stderr, "Failed: gpiod_chip_get_line GPIO_cs_line_num\n");
        gpiod_chip_close(gpio_chip);
        exit(-1);
    }
    // Request line as output
    if (gpiod_line_request_output(gpio_cs_line, "eve", 0) < 0) 
    {
        fprintf(stderr, "Failed: gpiod_line_request_output\n");
        gpiod_chip_close(gpio_chip);
        exit(-1);
    }
    // Set high
    if (gpiod_line_set_value(gpio_cs_line, 1) < 0) {
        fprintf(stderr, "Failed: gpiod_line_set_value\n");
        gpiod_chip_close(gpio_chip);
        exit(-1);
    }
    gpio_int_line = gpiod_chip_get_line(gpio_chip, GPIO_int_line_num);
    if (!gpio_int_line) 
    {
        fprintf(stderr, "Failed: gpiod_chip_get_line GPIO_int_line_num\n");
        gpiod_chip_close(gpio_chip);
        exit(-1);
    }
    // Request line as input
    if (gpiod_line_request_input(gpio_int_line, "eve") < 0) 
    {
        fprintf(stderr, "Failed: gpiod_line_request_output\n");
        gpiod_chip_close(gpio_chip);
        exit(-1);
    }

    return 0;
}

int Platform_Deinit(void)
{
    close(spiHandle);
    gpiod_chip_close(gpio_chip);

    return 0;
}

int Platform_Setup(void)
{
    /* Additional SPI Configuration */
    return 0;
}

#if defined(EVE_QSPI_ENABLE)
int Platform_SetSPIMode(uint8_t mode)
{
    /* QSPI Configuration */
#error EVE_QSPI_ENABLE (QSPI interfaces to EVE) is currently not supported on Raspberry Pi
    /* Initialize IO2 and IO3 pad/pin for quad settings */
    return -1;
}
#endif // defined(EVE_QSPI_ENABLE)

int Platform_SPITransfer(struct spi_ioc_transfer *xfer, int count)
{
    return (ioctl(spiHandle, SPI_IOC_MESSAGE(count), xfer));
}

// ########################### GPIO CONTROL ####################################

// --------------------- Chip Select line low ----------------------------------
void Platform_CSlow(void)
{
    if (gpiod_line_set_value(gpio_cs_line, 0) < 0)
    {
        perror("gpiod_line_set_value");
        gpiod_chip_close(gpio_chip);
        return;
    }
}

// --------------------- Chip Select line high ---------------------------------
void Platform_CShigh(void)
{
    if (gpiod_line_set_value(gpio_cs_line, 1) < 0)
    {
        perror("gpiod_line_set_value");
        gpiod_chip_close(gpio_chip);
        return;
    }
}

// -------------------------- PD line low --------------------------------------
void Platform_PDlow(void)
{
    if (gpiod_line_set_value(gpio_pd_line, 0) < 0)
    {
        perror("gpiod_line_set_value");
        gpiod_chip_close(gpio_chip);
        return;
    }
}

// ------------------------- PD line high --------------------------------------
void Platform_PDhigh(void)
{
    if (gpiod_line_set_value(gpio_pd_line, 1) < 0)
    {
        perror("gpiod_line_set_value");
        gpiod_chip_close(gpio_chip);
        return;
    }
}

// ------------------------ interrupt input ------------------------------------
int Platform_Int(void)
{
    int val = gpiod_line_get_value(gpio_int_line);
    if (val < 0)
    {
        perror("gpiod_line_set_value");
        gpiod_chip_close(gpio_chip);
        return -1;
    }
    return val;
}

// ------------------------- Delay functions -----------------------------------

void Platform_Delay_20ms(void)
{
    usleep(20 * 1000);
}

void Platform_Delay_500ms(void)
{
    usleep(500 * 1000);
}

uint32_t Platform_Time_ms(void)
{
    struct timespec spec;

    clock_gettime(CLOCK_MONOTONIC, &spec);
    return (uint32_t)((spec.tv_sec * 1000) + (spec.tv_nsec / 1000000));
}

// Use toolchain defined functions.
uint16_t Platform_htobe16(uint16_t h)
{
    return htobe16(h);
}

uint32_t Platform_htobe32(uint32_t h)
{
    return htobe32(h);
}

uint16_t Platform_htole16(uint16_t h)
{
    return htole16(h);
}

uint32_t Platform_htole32(uint32_t h)
{
    return htole32(h);
}

uint16_t Platform_be16toh(uint16_t h)
{
    return be16toh(h);
}

uint32_t Platform_be32toh(uint32_t h)
{
    return be32toh(h);
}

uint16_t Platform_le16toh(uint16_t h)
{
    return le16toh(h);
}

uint32_t Platform_le32toh(uint32_t h)
{
    return le32toh(h);
}

/* EVE MCU */

#endif /* (PLATFORM_RASPBERRYPI) */

