/**
 * @file EVE_libmpsse.c
 * @details Platform-specific code for controlling EVE on MPSSE devices.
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

// Guard against being used for incorrect platform or architecture.
// USE_MPSSE holds the MPSSE channel to open.
// In gcc compilers this is in the Makefile. -DUSE_MPSSE=0
// In VisualStudio this is in Project Properties -> Configuration Properties -> 
//     C/C++ -> Preprocessor -> Preprocessor Definitions.
#if defined(USE_MPSSE)

#pragma message ("Compiling " __FILE__ " for libMPSSE")

/* EVE MCU HEADER */

#include <string.h>
#include <stdio.h>
#include <stdint.h> // for Uint8/16/32 and Int8/16/32 data types
#include <stdlib.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>

#if defined(__linux__) || defined(__CYGWIN__)
// Linux endianness (not BSD variants)
#include <endian.h>
#include <unistd.h>
#elif defined(_WIN32)
// Windows endianness is little endian
#else
// Other endianness (check naming conventions)
#include <sys/endian.h>
#endif // _WIN32

// From issue #25
#if defined(BYTE_ORDER) && BYTE_ORDER == ORDER_LITTLE_ENDIAN
#define HOST_IS_LITTLE_ENDIAN 1
#elif defined(BYTE_ORDER) && BYTE_ORDER == ORDER_BIG_ENDIAN
#define HOST_IS_LITTLE_ENDIAN 0
#endif

#include <ftd2xx.h>
#include <libmpsse_spi.h>

/* Include functions for EVE-MCU-Dev library MCU layer */
#include <MCU.h>
/* Include EVE-MCU-Dev library debug macros */
#include "EVE_debug.h"


/* EVE MCU HEADER END */

/* EVE MCU */

// This is the MPSSE Platform specific section and contains the functions which
// enable the GPIO and SPI interfaces.

// ----------------------- MCU Transmit Buffering  -----------------------------

/*
 * Size of the local buffered-write staging area.
 *
 * Writes larger than this buffer are automatically split into multiple
 * SPI transfers by the port implementation. This value therefore does not
 * represent the maximum transfer size accepted from the HAL.
 */
#define MCU_BUFFER_SIZE 512
uint8_t *MCU_buffer;
uint16_t MCU_bufferLen;

/*
 * MPSSE pin connections:
 *
 * BD0 - SCK
 * BD1 - MOSI
 * BD2 - MISO
 * BD3 - SS#   (SPI_CONFIG_OPTION_CS_DBUS3)
 * BD5 - INT#  (GPIO input)
 * BD7 - PD#   (controlled using SPI_ChangeCS / SPI_ToggleCS)
 *
 * DBUS5 remains an input so that the EVE INT# signal can be read.
 * DBUS7 is configured as an output when selected by SPI_ChangeCS().
 */

 // ------------------ Platform specific initialisation -------------------------

FT_HANDLE ftHandle;
DWORD openChannel = -1;

static void cmd_open_channel(DWORD channel, uint32_t speed)
{
    FT_STATUS ftStatus;
    ChannelConfig channelConf;

    /* Configure the MPSSE SPI interface. */
    memset(&channelConf, 0, sizeof(ChannelConfig));

    channelConf.ClockRate = speed;
    channelConf.LatencyTimer = 10;
    channelConf.configOptions = SPI_CONFIG_OPTION_MODE0 | SPI_CONFIG_OPTION_CS_DBUS3 | SPI_CONFIG_OPTION_CS_ACTIVELOW;


    /*
     * Leave the additional low-byte pins as inputs initially.
     * DBUS5 is used for EVE INT#.
     * DBUS7 will be configured as an output when used for EVE PD#.
     */
    channelConf.Pin = 0;

    /* Open the MPSSE channel selected by USE_MPSSE. */
    channel = USE_MPSSE;

    ftStatus = SPI_OpenChannel(channel, &ftHandle);
    if (ftStatus != FT_OK)
    {
        EVE_DEBUG_ERROR("Channel %d failed to open status %d\n", (int)channel, (int)ftStatus);
        exit(-2);
    }

    ftStatus = SPI_InitChannel(ftHandle, &channelConf);
    if (ftStatus != FT_OK)
    {
        EVE_DEBUG_ERROR("Channel %d failed to initialise SPI status %d\n", (int)channel, (int)ftStatus);
        exit(-3);
    }

    openChannel = channel;
}

int MCU_Init(void)
{
    FT_DEVICE_LIST_INFO_NODE devList;
    DWORD channel;
    DWORD channels;
    FT_STATUS ftStatus;

    /* Initialise libMPSSE */
    Init_libMPSSE();

    ftStatus = SPI_GetNumChannels(&channels);
    if (ftStatus != FT_OK)
    {
        EVE_DEBUG_ERROR("SPI_GetNumChannels failed with status %u. \nCheck that the D2XX driver and ftd2xx.dll are available.\n", (unsigned int)ftStatus);
        
        Cleanup_libMPSSE();
        return -1;
    }

    for (channel = 0; channel < channels; channel++)
    {
        ftStatus = SPI_GetChannelInfo(channel, &devList);
        if (ftStatus != FT_OK)
        {
            EVE_DEBUG_PRINTF("SPI_GetChannelInfo returned %u for channel %d\n", (int)ftStatus, (uint32_t)channel);
            continue;
        }

        EVE_DEBUG_PRINTF("SPI channel %u: ", (uint32_t)channel);
        if (channel == USE_MPSSE)
        {
            EVE_DEBUG_PRINTF("selected\n");
            /*print the dev info*/
            EVE_DEBUG_PRINTF("\t\tVID/PID: 0x%04x/0x%04x\n", (uint16_t)(devList.ID >> 16), (uint16_t)(devList.ID & 0xffff));
            EVE_DEBUG_PRINTF("\t\tSerialNumber: %s\n", devList.SerialNumber);
            EVE_DEBUG_PRINTF("\t\tDescription: %s\n", devList.Description);

            openChannel = channel;
        }
        else
        {
            EVE_DEBUG_PRINTF("ignored\n");
        }
    }

    if (openChannel != -1)
    {
        // Set SPI clock speed to 1 MHz
        // 1 MHz allows all EVE devices to initialise correctly
        // After initialisation the SPI speed can be increased in the MCU_Setup()
        cmd_open_channel(openChannel, 1000000);
    }
    else
    {
        EVE_DEBUG_ERROR("No SPI channels found\n");
        return -1;
    }

    MCU_buffer = malloc(MCU_BUFFER_SIZE);
    if (MCU_buffer == NULL)
    {
        EVE_DEBUG_ERROR("Setup malloc failed\n");
        return -1;
    }
    MCU_bufferLen = 0;

    return 0;
}

int MCU_Deinit(void)
{
    SPI_CloseChannel(ftHandle);
    Cleanup_libMPSSE();

    ftHandle = NULL;
    openChannel = -1;
    if (MCU_buffer)
    {
        free(MCU_buffer);
        MCU_buffer = NULL;
    }

    return 0;
}

int MCU_Setup(void)
{
    /* Additional SPI Configuration */
    SPI_CloseChannel(ftHandle);

    /* Set SPI clock speed to 15 MHz - See the notes for EVE_SPI_TIMEOUT in the MCU.h file. */
    cmd_open_channel(openChannel, 15000000);

    return 0;
}

#if defined(EVE_QSPI_ENABLE)
int MCU_SetSPIMode(uint8_t mode)
{
    /* QSPI Configuration */
#error EVE_QSPI_ENABLE (QSPI interfaces to EVE) is currently not supported on libmpsse
    /* Initialize IO2 and IO3 pad/pin for quad settings */
    return -1;
}
#endif // defined(EVE_QSPI_ENABLE)

// ------------------------- Output buffering ----------------------------------

void MCU_transmit_buffer(void)
{
    FT_STATUS ftStatus;
    DWORD transferred;

    ftStatus = SPI_Write(ftHandle, (uint8_t *)MCU_buffer, MCU_bufferLen, &transferred, 0);
     if (FT_OK != ftStatus)
    {
        // spi master write failed
        EVE_DEBUG_ERROR("MCU_transmit_buffer failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }
    MCU_bufferLen = 0;
}

int MCU_append_buffer(const uint8_t *buffer, uint16_t length)
{
    int i = MCU_bufferLen;
    int j = 0;
    int plength;

    while (j < length)
    {
        plength = length - j;
        
        if (plength + MCU_bufferLen >= MCU_BUFFER_SIZE)
            plength = MCU_BUFFER_SIZE - MCU_bufferLen;
        
        /* NOTE: memcpy is used here as the libft4222 is not generally 
         * used for embedded systems.
         */
        memcpy(&MCU_buffer[i], &buffer[j], plength);
        j += plength;
        i += plength;
        MCU_bufferLen += plength;
        if (MCU_bufferLen >= MCU_BUFFER_SIZE)
        {
            MCU_transmit_buffer();
            i = 0;
        }
    }

    return i;
}

// --------------------- Chip Select line low ----------------------------------
void MCU_CSlow(void)
{
    SPI_ToggleCS(ftHandle, TRUE);
}

// --------------------- Chip Select line high ---------------------------------
void MCU_CShigh(void)
{
    MCU_transmit_buffer();
    SPI_ToggleCS(ftHandle, FALSE);
}

// -------------------------- PD line low --------------------------------------
void MCU_PDlow(void)
{
    // PD# set to 0, connect BLUE wire of MPSSE to PD# of FT8xx/BT8xx board
    SPI_ToggleCS(ftHandle, FALSE);
    SPI_ChangeCS(ftHandle, SPI_CONFIG_OPTION_MODE0 | SPI_CONFIG_OPTION_CS_DBUS7 | SPI_CONFIG_OPTION_CS_ACTIVELOW);
    SPI_ToggleCS(ftHandle, TRUE);
}

// ------------------------- PD line high --------------------------------------
void MCU_PDhigh(void)
{
    // PD# set to 1, connect BLUE wire of MPSSE to PD# of FT8xx/BT8xx board
    SPI_ChangeCS(ftHandle, SPI_CONFIG_OPTION_MODE0 | SPI_CONFIG_OPTION_CS_DBUS7 | SPI_CONFIG_OPTION_CS_ACTIVELOW);
    SPI_ToggleCS(ftHandle, FALSE);
    SPI_ChangeCS(ftHandle, SPI_CONFIG_OPTION_MODE0 | SPI_CONFIG_OPTION_CS_DBUS3 | SPI_CONFIG_OPTION_CS_ACTIVELOW);
    SPI_ToggleCS(ftHandle, FALSE);
}

// ------------------------ interrupt input ------------------------------------
int MCU_Int(void)
{
    uint8_t gpioState = 0;
    FT_STATUS ftStatus;

    ftStatus = FT_ReadGPIO(ftHandle, 1, &gpioState);
    if (ftStatus != FT_OK)
    {
        EVE_DEBUG_ERROR("MCU_Int failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    /* Check bit 5, which corresponds to EVE INT# on ADBUS5 or BDBUS5. */
    return (gpioState & (1U << 5)) ? 1 : 0;
}

// ------------------------- Delay functions -----------------------------------

void MCU_Delay_20ms(void)
{
#ifdef _WIN32
    Sleep(20);
#else
    usleep(20 * 1000);
#endif
}

void MCU_Delay_500ms(void)
{
#ifdef _WIN32
    Sleep(500);
#else
    usleep(500 * 1000);
#endif
}

uint32_t MCU_Time_ms(void)
{
#ifdef _WIN32
    // The resolution of this Windows API call may be as large as 15 to 16 ms.
    return GetTickCount();
#else
    // Obtain a millisecond counter from the monotonic clock.
    struct timespec spec;
    
    clock_gettime(CLOCK_MONOTONIC, &spec);
    return (uint32_t)((spec.tv_sec * 1000ULL) +
                      (spec.tv_nsec / 1000000ULL));
#endif
}

// --------------------- SPI Send and Receive ----------------------------------

uint8_t MCU_SPIRead8(void)
{
    FT_STATUS ftStatus;
    uint8_t DataRead = 0;
    DWORD transferred;

    MCU_transmit_buffer();
    ftStatus = SPI_Read(ftHandle, &DataRead, 1, &transferred, 0);
    if (FT_OK != ftStatus)
    {
        // spi master read failed
        EVE_DEBUG_ERROR("MCU_SPIRead8 failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    return DataRead;
}

void MCU_SPIWrite8(uint8_t DataToWrite)
{
    MCU_append_buffer(&DataToWrite, 1);
}

uint16_t MCU_SPIRead16(void)
{
    FT_STATUS ftStatus;
    uint16_t DataRead = 0;
    DWORD transferred;

    MCU_transmit_buffer();
    ftStatus = SPI_Read(ftHandle, (UCHAR *)&DataRead, 2, &transferred, 0);
     if (FT_OK != ftStatus)
     {
        // spi master read failed
        EVE_DEBUG_ERROR("MCU_SPIRead16 failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    return DataRead;
}

void MCU_SPIWrite16(uint16_t DataToWrite)
{
    MCU_append_buffer((const uint8_t *)&DataToWrite, 2);
}

void MCU_SPIWrite24(uint32_t DataToWrite)
{
    MCU_append_buffer((const uint8_t *)&DataToWrite, 3);
}

uint32_t MCU_SPIRead32(void)
{
    FT_STATUS ftStatus;
    uint32_t DataRead = 0;
    DWORD transferred;

    MCU_transmit_buffer();
    ftStatus = SPI_Read(ftHandle, (UCHAR *)&DataRead, 4, &transferred, 0);
     if (FT_OK != ftStatus)
     {
         // spi master read failed
        EVE_DEBUG_ERROR("MCU_SPIRead32 failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    return DataRead;
}

void MCU_SPIWrite32(uint32_t DataToWrite)
{
    MCU_append_buffer((const uint8_t *)&DataToWrite, 4);
}

void MCU_SPIRead(uint8_t *DataToRead, uint32_t length)
{
    FT_STATUS ftStatus;
    DWORD transferred;

    MCU_transmit_buffer();
    ftStatus = SPI_Read(ftHandle, (UCHAR *)DataToRead, length, &transferred, 0);
     if (FT_OK != ftStatus)
     {
        // spi master read failed
        EVE_DEBUG_ERROR("MCU_SPIRead failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }
}

void MCU_SPIWrite(const uint8_t *DataToWrite, uint32_t length)
{
    MCU_append_buffer(DataToWrite, length);
}

uint16_t MCU_htobe16(uint16_t h)
{
#ifdef _WIN32
    return _byteswap_ushort(h);
#else // _WIN32
    return htobe16(h);
#endif // _WIN32
    }

uint32_t MCU_htobe32(uint32_t h)
{
#ifdef _WIN32
    return _byteswap_ulong(h);
#else // _WIN32
    return htobe32(h);
#endif // _WIN32
}

uint16_t MCU_htole16(uint16_t h)
{
#ifdef _WIN32
    return (h);
#else // _WIN32
    return htole16(h);
#endif // _WIN32
}

uint32_t MCU_htole32(uint32_t h)
{
#ifdef _WIN32
    return (h);
#else // _WIN32
    return htole32(h);
#endif // _WIN32
}

uint16_t MCU_be16toh(uint16_t h)
{
#ifdef _WIN32
    return _byteswap_ushort(h);
#else // _WIN32
    return be16toh(h);
#endif // _WIN32
}

uint32_t MCU_be32toh(uint32_t h)
{
#ifdef _WIN32
    return _byteswap_ulong(h);
#else // _WIN32
    return be32toh(h);
#endif // _WIN32
}

uint16_t MCU_le16toh(uint16_t h)
{
#ifdef _WIN32
    return (h);
#else // _WIN32
    return le16toh(h);
#endif // _WIN32
}

uint32_t MCU_le32toh(uint32_t h)
{
#ifdef _WIN32
    return (h);
#else // _WIN32
    return le32toh(h);
#endif // _WIN32
}

/* EVE MCU END */

#endif /* defined(USE_MPSSE) */
