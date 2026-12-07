/**
 * @file eve_assets.h
 * @brief Asset properties and loading functions.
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

#ifndef _EVE_ASSETS_H
#define _EVE_ASSETS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* TYPES ***************************************************************************/

// Asset storage information
typedef struct EVE_ASSET_PROPS_s
{
    const char *Name;         // Asset name
    uint8_t Handle;           // EVE bitmap handle
    const uint8_t *Array_Ptr; // Pointer to the source asset data
    uint32_t Size;            // Total asset size in bytes
    uint32_t RAM_G_Start;     // Start address in RAM_G
    uint32_t RAM_G_End;       // End address in RAM_G (exclusive)
    uint32_t Format;          // EVE bitmap format
    uint16_t Width;           // Bitmap width in pixels
    uint16_t Height;          // Bitmap height in pixels
    uint16_t Stride;          // Bitmap row stride in bytes
    uint8_t Cell;             // Bitmap cell index
    uint16_t CellHeight;      // Bitmap cell height in pixels

    // Font-specific properties
    int32_t Source;           // Adjusted bitmap source address
    uint8_t FirstChar;        // Character code of the first glyph
} EVE_ASSET_PROPS;


/* EXTERNAL VARIABLES **************************************************************/

extern EVE_ASSET_PROPS gradient_bitmap_asset;
extern EVE_ASSET_PROPS custom_font_asset;

/* FUNCTION PROTOTYPES *************************************************************/

/**
 * @brief Configure and load the example assets into RAM_G.
 * @param ram_g_start Starting RAM_G address for asset allocation.
 * @return Next available RAM_G address following the loaded assets.
 */
uint32_t eve_load_assets(uint32_t ram_g_start);

#ifdef __cplusplus
}
#endif

#endif // _EVE_ASSETS_H