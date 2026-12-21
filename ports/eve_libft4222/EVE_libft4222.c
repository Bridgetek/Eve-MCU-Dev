/**
 * @file EVE_libft4222.c
 * @details Platform-specific code for controlling EVE on FT4222 devices.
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
// USE_FT4222 holds the FT4222H channel to open.
// In gcc compilers this is in the Makefile. -DUSE_FT4222=0
// In VisualStudio this is in Project Properties -> Configuration Properties -> 
//     C/C++ -> Preprocessor -> Preprocessor Definitions.
#if defined(USE_FT4222)

#pragma message ("Compiling " __FILE__ " for libFT4222")

/* EVE MCU HEADER */

#include <string.h>
#include <stdio.h>
#include <stdint.h> // for Uint8/16/32 and Int8/16/32 data types
#include <stdlib.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>

#include <ftd2xx.h>
#include <LibFT4222.h>

/* Include functions for EVE-MCU-Dev library MCU layer */
#include <MCU.h>
/* Include EVE-MCU-Dev library debug macros */
#include "EVE_debug.h"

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

#if defined(EVE_QSPI_ENABLE)
#if IS_EVE_API(1)
#error Quad SPI is not supported on EVE API 1 (FT80x)
#endif
#pragma message ("libFT4222 Quad SPI enabled")
#else
#pragma message ("libFT4222 Single SPI enabled")
#endif

/* EVE MCU HEADER END */

/* EVE MCU */

// This is the FT4222 platform specific section, and contains the functions which
// enable the GPIO and SPI interfaces.

// GPIO is not utilized in Libft4222 as it is directly managed by firmware.
#define FT8XX_CS_N_PIN   1    
#define FT8XX_PD_N_PIN   GPIO_PORT0
#define FT8XX_INT_N_PIN  GPIO_PORT2
// GPIO0         , GPIO1      , GPIO2       , GPIO3         }
static GPIO_Dir gpio_dir[4] = { GPIO_OUTPUT , GPIO_INPUT, GPIO_INPUT, GPIO_INPUT };

// ----------------------- MCU Transmit Buffering  -----------------------------

/*
 * Size of the local SPI transfer buffer.
 *
 * EVE data transfers are chunked by the HAL. This buffer is sized to hold
 * a complete HAL transfer chunk so that it can be sent to EVE in a single
 * SPI transaction. Splitting a chunk across multiple transactions may
 * invalidate the write address used by subsequent transfers.
 */
#define MCU_BUFFER_SIZE (64 * 1024)
static uint8_t *MCU_buffer;
static uint16_t MCU_bufferLen;

// ------------------ Platform specific initialisation  ------------------------

static FT_HANDLE ftHandleSPI;
static FT_HANDLE ftHandleGPIO;

/* Default QuadSPI off. */
static int ftIsQuad = FALSE;

static void mcu_setup_spi(FT4222_SPIClock div, FT4222_SPIMode mode)
{
    FT_STATUS ftStatus;

    //Set default Read timeout 5s and Write timeout 5sec
    ftStatus = FT_SetTimeouts(ftHandleSPI, 5000, 5000);
    if (FT_OK != ftStatus)
    {
        EVE_DEBUG_ERROR("FT4222 Setup FT_SetTimeouts failed: %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    // no latency to usb
    ftStatus = FT_SetLatencyTimer(ftHandleSPI, 2);
    if (FT_OK != ftStatus)
    {
        EVE_DEBUG_ERROR("FT4222 Setup FT_SetLatencyTimer failed: %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    /* Set SPI clock speed to 20 MHz - See the notes for EVE_SPI_TIMEOUT in the MCU.h file. */
    ftStatus = FT4222_SPIMaster_Init(ftHandleSPI, SPI_IO_SINGLE, div, CLK_IDLE_LOW, CLK_LEADING, FT8XX_CS_N_PIN);
    if (FT_OK != ftStatus)
    {
        EVE_DEBUG_ERROR("FT4222 Setup SPIMaster Init failed: %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    ftStatus = FT4222_SPIMaster_SetCS(ftHandleSPI, CS_ACTIVE_LOW);
    if (FT_OK != ftStatus)
    {
        EVE_DEBUG_ERROR("FT4222 Setup SPIMaster SetCS set failed: %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    if (mode != SPI_IO_NONE)
    {
        ftStatus = FT4222_SPIMaster_SetLines(ftHandleSPI, mode);
        if (FT_OK != ftStatus)
        {
            EVE_DEBUG_ERROR("FT4222 Setup SPIMaster SetLines failed: %d\n", (int)ftStatus);
            exit(ftStatus);
        }
    }
}

int MCU_Init(void)
{
    FT_STATUS ftStatus;

    DWORD numOfDevices = 0;
    DWORD countSPI = USE_FT4222;
    DWORD countGPIO = USE_FT4222;

    ftStatus = FT_CreateDeviceInfoList(&numOfDevices);

    DWORD devNumSPI = (unsigned)-1;
    DWORD devNumGPIO = (unsigned)-1;

    for (DWORD iDev = 0; iDev < numOfDevices; ++iDev)
    {
        FT_DEVICE_LIST_INFO_NODE devInfo;
        memset(&devInfo, 0, sizeof(devInfo));

        ftStatus = FT_GetDeviceInfoDetail(iDev, &devInfo.Flags, &devInfo.Type, &devInfo.ID, &devInfo.LocId,
                                        devInfo.SerialNumber,
                                        devInfo.Description,
                                        &devInfo.ftHandle);
        if (ftStatus != FT_OK)
        {
            EVE_DEBUG_PRINTF("FT4222 Init FT_GetDeviceInfoDetail returned %d for interface %u\n", (int)ftStatus, (uint32_t)iDev);
            continue;
        }

        // Proceed only with FT4222H devices configured in mode 0 (single SPI + GPIO)
        if (devInfo.Type != FT_DEVICE_4222H_0)
        {
            continue;
        }

        EVE_DEBUG_PRINTF("FT4222 device %u: ", (uint32_t)iDev);

        if( ! strcmp( devInfo.Description, "FT4222 A"))
        {
            if (countSPI == 0)
            {
                devNumSPI = devInfo.LocId;
                EVE_DEBUG_PRINTF("selected for SPI\n");
                EVE_DEBUG_PRINTF("\t\tVID/PID: 0x%04x/0x%04x\n", (uint16_t)(devInfo.ID >> 16), (uint16_t)(devInfo.ID & 0xffff));
                EVE_DEBUG_PRINTF("\t\tSerialNumber: %s\n", devInfo.SerialNumber);
                EVE_DEBUG_PRINTF("\t\tDescription: %s\n", devInfo.Description);
            }
            else
            {
                EVE_DEBUG_PRINTF("ignored\n");
            }
            countSPI--;
        }

        if( ! strcmp( devInfo.Description, "FT4222 B"))
        {
            if (countGPIO == 0)
            {
                devNumGPIO = devInfo.LocId;
                EVE_DEBUG_PRINTF("selected for GPIO\n");
                EVE_DEBUG_PRINTF("\t\tVID/PID: 0x%04x/0x%04x\n", (uint16_t)(devInfo.ID >> 16), (uint16_t)(devInfo.ID & 0xffff));
                EVE_DEBUG_PRINTF("\t\tSerialNumber: %s\n", devInfo.SerialNumber);
                EVE_DEBUG_PRINTF("\t\tDescription: %s\n", devInfo.Description);
            }
            else
            {
                EVE_DEBUG_PRINTF("ignored\n");
            }
            countGPIO--;
        }
    }

    if ((devNumSPI != -1) && (devNumGPIO != -1))
    {
        ftStatus = FT_OpenEx((PVOID)(uintptr_t)devNumSPI, FT_OPEN_BY_LOCATION, &ftHandleSPI);
        if (FT_OK != ftStatus)
        {
            EVE_DEBUG_ERROR("FT4222 Init Open FT4222 SPI device failed: %d\n", (int)ftStatus);
            return -1;
        }

        ftStatus = FT_OpenEx((PVOID)(uintptr_t)devNumGPIO, FT_OPEN_BY_LOCATION, &ftHandleGPIO);
        if (FT_OK != ftStatus)
        {
            EVE_DEBUG_ERROR("FT4222 Init Open FT4222 GPIO device failed: %d\n", (int)ftStatus);
            return -1;
        }

        // Set SPI clock speed to 1.25 MHz
        // 1.25 MHz allows all EVE devices to initialise correctly
        // After initialisation the SPI speed can be increased in the MCU_Setup()
        // Clock is 80 MHz / 64 = 1.25 MHz
        mcu_setup_spi(CLK_DIV_64, SPI_IO_SINGLE);

        ftStatus = FT4222_SetClock(ftHandleGPIO, SYS_CLK_80);
        if (FT_OK != ftStatus)
        {
            EVE_DEBUG_ERROR("FT4222 Init SetClock failed: %d\n", (int)ftStatus);
            return -1;
        }

        ftStatus = FT4222_SetSuspendOut(ftHandleGPIO, FALSE);
        if (FT_OK != ftStatus)
        {
            EVE_DEBUG_ERROR("FT4222 Init Disable Suspend Out function on GPIO2 failed: %d\n", (int)ftStatus);
            return -1;
        }

        ftStatus = FT4222_SetWakeUpInterrupt(ftHandleGPIO, FALSE);
        if (FT_OK != ftStatus)
        {
            EVE_DEBUG_ERROR("FT4222 Init Disable Wakeup/Interrupt feature on GPIO3 failed: %d\n", (int)ftStatus);
            return -1;
        }

        /* Interface 2 is GPIO */
        ftStatus = FT4222_GPIO_Init(ftHandleGPIO, gpio_dir);
        if (FT_OK != ftStatus)
        {
            EVE_DEBUG_ERROR("FT4222 Init FT4222 as GPIO interface failed: %d\n", (int)ftStatus);
            return -1;
        }
    }
    else
    {
        EVE_DEBUG_ERROR("No FT4222 channels found\n");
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
    FT_Close(ftHandleSPI);
    FT_Close(ftHandleGPIO);

    ftHandleSPI = ftHandleGPIO = NULL;
    if (MCU_buffer)
    {
        free(MCU_buffer);
        MCU_buffer = NULL;
    }

    return 0;
}

int MCU_Setup(void)
{
    // Increase SPI speed to 20 MHz after initialisation is complete
    // See the notes for EVE_SPI_TIMEOUT in the MCU.h file.
    // Clock is 80 MHz / 4 = 20 MHz
    mcu_setup_spi(CLK_DIV_4, SPI_IO_SINGLE);
    
    return 0;
}

#if defined(EVE_QSPI_ENABLE)
int MCU_SetSPIMode(uint8_t mode)
{
    if (mode == EVE_SPI_SINGLE_CHANNEL)
    {
        /* SPI Configuration */
        mcu_setup_spi(CLK_DIV_4, SPI_IO_SINGLE);
        ftIsQuad = FALSE;
    }
    else if (mode == EVE_SPI_QUAD_CHANNEL)
    {
        /* QSPI Configuration */
        mcu_setup_spi(CLK_DIV_4, SPI_IO_QUAD);
        ftIsQuad = TRUE;
    }
    else
    {
        return -1;
    }

    return 0;
}
#endif /* defined(EVE_QSPI_ENABLE) */

// ------------------------- Output buffering ----------------------------------

static int MCU_multi_transfer(uint8_t *DataToRead, uint16_t len)
{
    FT_STATUS ftStatus = FT_OK;
    uint32_t transferred;

    /* Read or write transfer to the EVE device. */
    /* For writes the address is in big-endian format in the first 4 bytes for
     * EVE API 5 and the first 3 for previous generations.
     * For reads the address is in big-endian format in the first 4 bytes for
     * all generations.
     */
    if (MCU_bufferLen)
    {
        /* Transfer data in the write buffer (including the address).
         * Followed by any further write data. 
         * Finally, if there is data to read then read this. 
         * There will be only read OR write operations to perform. */
        ftStatus = FT4222_SPIMaster_MultiReadWrite(ftHandleSPI, (uint8_t *)DataToRead, (uint8_t *)MCU_buffer, 0, MCU_bufferLen, len, &transferred);

        // Data is now sent.
        MCU_bufferLen = 0;
    }

    // Calling function will handle ftStatus errors
    return ftStatus;
}

static int MCU_transmit_buffer(int end)
{
    FT_STATUS ftStatus;
    uint16_t transferred;
    int toWrite = MCU_bufferLen;

    if (toWrite)
    {
        ftStatus = FT4222_SPIMaster_SingleWrite(ftHandleSPI, (uint8_t *)MCU_buffer, MCU_bufferLen, &transferred, end);
        if (FT4222_OK != ftStatus)
        {
            // spi master read failed
            EVE_DEBUG_ERROR("FT4222 SPIMaster Write failed %d\n", (int)ftStatus);
            exit(ftStatus);
        }
        else
        {
            toWrite = 0;
        }
    }
    MCU_bufferLen = 0;

    return toWrite;
}

static int MCU_receive_buffer(uint8_t *DataToRead, uint16_t len, int end)
{
    FT_STATUS ftStatus = FT_OK;

    if (ftIsQuad)
    {
        ftStatus = MCU_multi_transfer(DataToRead, len);
    }
    else
    {
        uint16_t transferred;

        MCU_transmit_buffer(0);
        ftStatus = FT4222_SPIMaster_SingleRead(ftHandleSPI, (uint8_t *)DataToRead, len, &transferred, end);
    }

    // Calling function will handle ftStatus errors
    return ftStatus;
}

static int MCU_append_buffer(const uint8_t *buffer, uint16_t length, int end)
{
    FT_STATUS ftStatus = FT4222_OK;
    uint16_t i = MCU_bufferLen;
    uint16_t j = 0;
    uint16_t plength;

    while (j < length)
    {
        plength = length - j;
        
        if (plength + MCU_bufferLen >= (unsigned)MCU_BUFFER_SIZE)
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
            if (ftIsQuad)
            {
                ftStatus = MCU_multi_transfer(NULL, 0);
                if (FT4222_OK != ftStatus)
                {
                    // spi master transfer failed
                    EVE_DEBUG_ERROR("FT4222 MCU_append_buffer failed %d\n", (int)ftStatus);
                    exit(ftStatus);
                }
                /* Keep the previous write address in the transmit buffer if we are not
                 * ending this transfer. */
                if (end == 0)
                {
                    /* Refill transmit buffer after address. */
#if IS_EVE_API(1, 2, 3, 4) /* Different write addressing method on BT82x */
                    /* 24 bit write address followed by data */
                    i = 3;
                    MCU_bufferLen = 3;
#else
                    /* 32 bit write address followed by data */
                    i = 4;
                    MCU_bufferLen = 4;
#endif
                }
            }
            else
            {
                if (j < length)
                    MCU_transmit_buffer(0);
                else
                    MCU_transmit_buffer(end);
                /* Refill buffer from start. No need to resend address. */
                i = 0;
            }
        }
    }

    return i;
}

// --------------------- Chip Select line low ----------------------------------
void MCU_CSlow(void)
{
    // No action. CS is under control of the FT4222H.
}

// --------------------- Chip Select line high ---------------------------------
void MCU_CShigh(void)
{
    FT_STATUS ftStatus = FT_OK;
    
    if (ftIsQuad)
    {
        ftStatus = MCU_multi_transfer(NULL, 0);
        if (FT4222_OK != ftStatus)
        {
            // spi master read failed
            EVE_DEBUG_ERROR("FT4222 MCU_CShigh failed %d\n", (int)ftStatus);
            exit(ftStatus);
        }
    }
    else
    {
        if (MCU_transmit_buffer(1) == 0)
        {
            // Pull CS high with a dummy read to address zero.
            // This is only required after an unaddressed read.

            MCU_bufferLen = 4;
            memset(MCU_buffer, 0, 4);
            MCU_transmit_buffer(1);
        }
    }
}

// -------------------------- PD line low --------------------------------------
void MCU_PDlow(void)
{
    // PD# set to 0, connect GPIO0 of FT4222 PD# of FT8xx/BT8xx board
    if (FT4222_OK != (FT4222_GPIO_Write(ftHandleGPIO, FT8XX_PD_N_PIN, 0)))
    {
        EVE_DEBUG_ERROR("FT4222 MCU_PDlow change failed!\n");
        exit(-100);
    }
}

// ------------------------- PD line high --------------------------------------
void MCU_PDhigh(void)
{
    // PD# set to 1, connect GPIO0 of FT4222 to PD# of FT8xx/BT8xx board
    if (FT4222_OK != (FT4222_GPIO_Write(ftHandleGPIO, FT8XX_PD_N_PIN, 1)))
    {
        EVE_DEBUG_ERROR("FT4222 MCU_PDhigh change failed!\n");
        exit(-100);
    }
}

// ------------------------ interrupt input ------------------------------------
int MCU_Int(void) 
{
    unsigned int val;

    // INT# read, connect GPIO2 of FT4222 to INT# of FT8xx/BT8xx board
    if (FT4222_OK != (FT4222_GPIO_Read(ftHandleGPIO, (GPIO_Port)FT8XX_INT_N_PIN, &val)))
    {
        EVE_DEBUG_ERROR("FT4222 MCU_Int read failed!\n");
        exit(-100);
    }

    return (int)val;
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

    ftStatus = MCU_receive_buffer((uint8_t *)&DataRead, 1, 0);
    if (FT4222_OK != ftStatus)
    {
         // spi master read failed
        EVE_DEBUG_ERROR("FT4222 MCU_SPIRead8 failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }
 
    return DataRead;
}

void MCU_SPIWrite8(uint8_t DataToWrite)
{
    MCU_append_buffer((uint8_t *)&DataToWrite, 1, 0);
}

uint16_t MCU_SPIRead16(void)
{
    FT_STATUS ftStatus;
    uint16_t DataRead;

    ftStatus = MCU_receive_buffer((uint8_t *)&DataRead, 2, 0);
    if (FT4222_OK != ftStatus)
    {
         // spi master read failed
        EVE_DEBUG_ERROR("MCU_SPIRead16 failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    return DataRead;
}

void MCU_SPIWrite16(uint16_t DataToWrite)
{
    MCU_append_buffer((uint8_t *)&DataToWrite, 2, 0);
}

void MCU_SPIWrite24(uint32_t DataToWrite)
{
    MCU_append_buffer((uint8_t *)&DataToWrite, 3, 0);
}

uint32_t MCU_SPIRead32(void)
{
    FT_STATUS ftStatus;
    uint32_t DataRead = 0;

    ftStatus = MCU_receive_buffer((uint8_t *)&DataRead, 4, 0);
    if (FT4222_OK != ftStatus)
    {
         // spi master read failed
        EVE_DEBUG_ERROR("MCU_SPIRead32 failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }

    return DataRead;
}

void MCU_SPIWrite32(uint32_t DataToWrite)
{
    MCU_append_buffer((uint8_t *)&DataToWrite, 4, 0);
}

void MCU_SPIRead(uint8_t *DataToRead, uint32_t length)
{
    FT_STATUS ftStatus;

    // Note maximum transfer is 65535 bytes on libFT4222
    ftStatus = MCU_receive_buffer((uint8_t *)DataToRead, length & 0xffff, 0);
    if (FT4222_OK != ftStatus)
    {
         // spi master read failed
        EVE_DEBUG_ERROR("MCU_SPIRead failed %d\n", (int)ftStatus);
        exit(ftStatus);
    }
}

void MCU_SPIWrite(const uint8_t *DataToWrite, uint32_t length)
{
    // Note maximum transfer is 65535 bytes on libFT4222
    MCU_append_buffer(DataToWrite, length & 0xffff, 0);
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

#endif /* defined(USE_FT4222) */
