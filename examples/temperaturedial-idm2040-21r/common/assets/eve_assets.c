/**
 * @file eve_assets.c
 * @brief Configure asset properties, allocate EVE RAM_G memory and bitmap
 *        handles, and load image and font assets into RAM_G.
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

#include "eve_assets.h"

/* Include EVE-MCU-Dev library API layer */
#include <EVE.h>
/* Include the EVE debug-output macros */
#include <EVE_debug.h>

/* Include platform time functions */
#include <platform/platform_time.h> // Used in debug prints

/* MACROS **************************************************************************/

// Legacy font metrics block size in bytes
#define FONT_METRICS_SIZE          148u

// Bitmap source address offset within the legacy font metrics block
#define FONT_METRICS_SOURCE_OFFSET 144u

// Obtain the platform time in milliseconds for timestamped debug output
#define GET_TIME() ((unsigned long)platform_get_time())

/* CONSTANTS ***********************************************************************/

// Converted RGB565 gradient bitmap data
extern const uint8_t arc_gradient_RGB565[];
extern const uint32_t arc_gradient_RGB565_size;

// Converted L8 font data
extern const uint8_t custom_font_100_L8[];
extern const uint32_t custom_font_100_L8_size;

/* GLOBAL VARIABLES ****************************************************************/

EVE_ASSET_PROPS gradient_bitmap_asset;
EVE_ASSET_PROPS custom_font_asset;

/* FUNCTIONS ***********************************************************************/

/**
 * @brief Initialise the properties of the example font and image assets.
 */
static void eve_asset_properties(void)
{
    // Images
    gradient_bitmap_asset.Name = "arc_gradient_RGB565";
    gradient_bitmap_asset.Array_Ptr = arc_gradient_RGB565;
    gradient_bitmap_asset.Size = arc_gradient_RGB565_size;
    gradient_bitmap_asset.Format = EVE_FORMAT_RGB565;
    gradient_bitmap_asset.Width = 256;
    gradient_bitmap_asset.Height = 256;
    gradient_bitmap_asset.Stride = gradient_bitmap_asset.Width * 2;

    // Fonts
    custom_font_asset.Name = "custom_font_100_L8";
    custom_font_asset.Array_Ptr = custom_font_100_L8;
    custom_font_asset.Size = custom_font_100_L8_size;
    custom_font_asset.Format = EVE_FORMAT_L8;
    custom_font_asset.Width = 48;
    custom_font_asset.Height = 77;
    custom_font_asset.Stride = 48;
    custom_font_asset.FirstChar = 48; // '0'
}

/**
 * @brief Transfer asset data from flash memory to EVE RAM_G and
 *        update its end address.
 *
 * @param asset Pointer to the asset properties structure.
 */
static void asset_load(EVE_ASSET_PROPS *asset)
{
    // Write asset into RAM_G
    EVE_LIB_WriteDataToRAMG(asset->Array_Ptr, asset->Size, asset->RAM_G_Start);

    // Set RAM_G end address
    asset->RAM_G_End = asset->RAM_G_Start + asset->Size;

    // Print asset name and RAM_G allocation
    EVE_DEBUG_PRINTF("[%lu ms] %s -> RAM_G: %lu -> %lu (%lu bytes)\n",
                    GET_TIME(),
                    asset->Name,
                    (unsigned long)asset->RAM_G_Start,
                    (unsigned long)asset->RAM_G_End,
                    (unsigned long)asset->Size);
}

/**
 * @brief Initialise asset properties, allocate bitmap handles,
 *        load assets into RAM_G and adjust the font metrics.
 *
 * @param start_addr Starting RAM_G address for asset allocation.
 * 
 * @return Next available RAM_G address, aligned to a 4-byte boundary.
 */
uint32_t eve_load_assets(uint32_t start_addr)
{
    // Set asset properties
    eve_asset_properties(); 

    // Local vararible for assigning asset handles
    static uint8_t AssetHandle = 0;
    
    /* Arc gradient bitmap */

    // Align the initial RAM_G address to 4 bytes
    gradient_bitmap_asset.RAM_G_Start = (start_addr + 3u) & ~3u;
    // Allocate the bitmap handle
    gradient_bitmap_asset.Handle = AssetHandle;
    // Load the bitmap data
    asset_load(&gradient_bitmap_asset);

    /* Increment asset handle */
    AssetHandle ++; // 1

    /* Daytona font */

    // Allocate the next available RAM_G address, aligned to 4 bytes
    custom_font_asset.RAM_G_Start = (gradient_bitmap_asset.RAM_G_End + 3u) & ~3u;;
    // Allocate the next bitmap handle
    custom_font_asset.Handle = AssetHandle;
    // Calculate the adjusted bitmap source address for the first character
    // FONT_FILE_ADDRESS + 148 - STRIDE * FONT_HEIGHT * FIRST_CHARACTER
    custom_font_asset.Source = ((int32_t)custom_font_asset.RAM_G_Start + FONT_METRICS_SIZE) -
                                ((int32_t)custom_font_asset.Stride * custom_font_asset.Height *
                                custom_font_asset.FirstChar);

    // Load the font metrics and bitmap data
    asset_load(&custom_font_asset);

    // Update the font metrics to reflect the relocated bitmap source address
    EVE_LIB_MemWrite32(custom_font_asset.RAM_G_Start + FONT_METRICS_SOURCE_OFFSET,
                       (uint32_t)custom_font_asset.Source);

    EVE_DEBUG_PRINTF("[%lu ms] Done.\n", GET_TIME());

    /* Return the next available aligned RAM_G address */
    return (custom_font_asset.RAM_G_End + 3u) & ~3u;
}
