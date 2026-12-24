/**
 * @file calib_file.c
 * @brief Standard file system storage for calibration data.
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
#include <stdio.h>

#include "calib.h"

/* Only compile this code if the file system option is valid. */
#if CALIBRATION_STORAGE == CALIBRATION_STORAGE_FILE

/* CONSTANTS ***********************************************************************/

/**
 * @brief Filename to store touchscreen configuration.
 */
const char *config_file = "config.bin";

/* LOCAL FUNCTIONS *****************************************************************/

/* FUNCTIONS ***********************************************************************/

/** @brief Portable version of fopen/fopen_s
 */
//@{
static FILE *port_fopen(char const * _FileName, char const * _Mode)
{
#if defined(_MSC_VER)
    FILE *h1;
    errno_t err;
    err = fopen_s(&h1, _FileName, _Mode);
    if (err)
    {
        return NULL;
    }
    return h1;
#else
    return fopen(_FileName, _Mode);
#endif
}
//@}

/**
 * @brief Functions used to store calibration data in file.
 */
//@{
int8_t platform_calib_init(void)
{
    return 0;
}

int8_t platform_calib_write(void *calib, uint32_t len)
{
    FILE *h1 = port_fopen( config_file, "w");
    size_t wlen;
    if( !h1 )
    {
        return -1;
    }
    wlen = fwrite(calib, len, 1, h1);
    fclose(h1);
    if (wlen == 0)
    {
        return -1;
    }
    return 0;
}

int8_t platform_calib_read(void *calib, uint32_t len)
{
    FILE *h1 = port_fopen( config_file, "r");
    size_t rlen;
    if( !h1 )
    {
        return -1;
    }
    rlen = fread(calib, len, 1, h1);
    fclose(h1);
    if (rlen == 0)
    {
        return -1;
    }
    return 0;
}
//@}

#endif // CALIBRATION_STORAGE == CALIBRATION_STORAGE_FILE
