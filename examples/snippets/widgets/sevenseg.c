/**
 * @file sevenseg.c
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

/* Include EVE-MCU-Dev library API layer */
#include <EVE.h>

#include "sevenseg.h"

/* FUNCTIONS ***********************************************************************/

/*
 * x,y - top left of seven segment graphic in pixels
 * size - width/height of each segment in pixels
 * digit - numeral to display in segment (0-9)
 * fgcolor - colour of on/highlighted segment
 * bgcolor - colour of off segment
*/
void sevensegment(int16_t x, int16_t y, uint16_t size, uint16_t digit, uint32_t fgcolour, uint32_t bgcolour)
{
#if IS_EVE_API(2, 3, 4, 5)
    const int32_t vertex = 4;
#else
    const int32_t vertex = 16;
#endif

    const uint8_t map[][7] = {{1,1,1,0,1,1,1}, // 0
            {0,0,1,0,0,1,0}, // 1
            {1,0,1,1,1,0,1}, // 2
            {1,0,1,1,0,1,1}, // 3
            {0,1,1,1,0,1,0}, // 4
            {1,1,0,1,0,1,1}, // 5
            {1,1,0,1,1,1,1}, // 6
            {1,1,1,0,0,1,0}, // 7
            {1,1,1,1,1,1,1}, // 8
            {1,1,1,1,0,1,1}, // 9
            {1,1,1,1,1,1,0}, // 10 - A
            {0,1,0,1,1,1,1}, // 11 - b
            {1,1,0,1,1,0,1}, // 12 - C
            {0,0,1,1,1,1,1}, // 13 - d
            {1,1,0,1,1,0,1}, // 14 - E
            {1,1,0,1,1,0,0}, // 15 - F
            {0,0,0,1,0,0,0}, // 16 - dash
            };

    int32_t top = (int32_t)y * vertex;
    int32_t centre = (y + (int32_t)size) * vertex;
    int32_t bottom = (y + ((int32_t)size * 2)) * vertex;
    int32_t left = (int32_t)x * vertex;
    int32_t right = (x + (int32_t)size) * vertex;

    // Calculate half size in vertex units to retain subpixel precision
    int32_t half_size = ((int32_t)size * vertex) / 2;

    int32_t pt0lx = left - half_size;
    int32_t pt0ly = top - half_size;

    int32_t pt1lx = left + half_size;
    int32_t pt1ly = top + half_size;

    int32_t pt2lx = right + half_size;
    int32_t pt2ly = centre + half_size;

    int32_t pt3ly = bottom + half_size;

    // Calculate segment width in 1/16-pixel units
    int32_t width = ((int32_t)size * 16) / 12;

    // Calculate segment endpoint inset in vertex units to reduce overlap between adjoining segments
    int32_t inset = ((width * vertex) + 15) / 16;

    EVE_SAVE_CONTEXT();
#if IS_EVE_API(2, 3, 4, 5)
    EVE_VERTEX_FORMAT(2);
#endif
    EVE_COLOR_MASK(0, 0, 0, 1);
    EVE_BLEND_FUNC(EVE_BLEND_ONE, EVE_BLEND_ZERO);
    EVE_BEGIN(EVE_BEGIN_LINES);
    EVE_LINE_WIDTH(width);
    // Top segment
    EVE_VERTEX2F(left + inset, top);
    EVE_VERTEX2F(right - inset, top);
    // Top left segment
    EVE_VERTEX2F(left, top + inset);
    EVE_VERTEX2F(left, centre - inset);
    // Top right segment
    EVE_VERTEX2F(right, top + inset);
    EVE_VERTEX2F(right, centre - inset);
    // Centre segment
    EVE_VERTEX2F(left + inset, centre);
    EVE_VERTEX2F(right - inset, centre);
    // Bottom left segment
    EVE_VERTEX2F(left, centre + inset);
    EVE_VERTEX2F(left, bottom - inset);
    // Bottom right segment
    EVE_VERTEX2F(right, centre + inset);
    EVE_VERTEX2F(right, bottom - inset);
    // Bottom segment
    EVE_VERTEX2F(left + inset, bottom);
    EVE_VERTEX2F(right - inset, bottom);

    // Draw mesh frame for segments
    EVE_BLEND_FUNC(EVE_BLEND_ZERO, EVE_BLEND_ONE_MINUS_SRC_ALPHA);
    EVE_LINE_WIDTH(((width * 3) / 4) + 8);
    EVE_BEGIN(EVE_BEGIN_LINE_STRIP);
    EVE_VERTEX2F(pt0lx, pt0ly);
    EVE_VERTEX2F(pt2lx, pt2ly);
    EVE_VERTEX2F(pt1lx, pt3ly);
    EVE_VERTEX2F(pt0lx, pt2ly);
    EVE_VERTEX2F(pt2lx, pt0ly);
    EVE_BEGIN(EVE_BEGIN_LINE_STRIP);
    EVE_VERTEX2F(pt0lx, pt3ly);
    EVE_VERTEX2F(pt2lx, pt1ly);
    EVE_VERTEX2F(pt1lx, pt0ly);
    EVE_VERTEX2F(pt0lx, pt1ly);
    EVE_VERTEX2F(pt2lx, pt3ly);

    EVE_COLOR_MASK(1, 1, 1, 0);
    EVE_BLEND_FUNC(EVE_BLEND_DST_ALPHA, EVE_BLEND_ONE_MINUS_DST_ALPHA);
    EVE_BEGIN(EVE_BEGIN_LINES);
    EVE_LINE_WIDTH(width);
    // Top segment
    EVE_COLOR(map[(int)digit & EVE_OPT_NUMBER][0] ? fgcolour : bgcolour);
    EVE_VERTEX2F(left + inset, top);
    EVE_VERTEX2F(right - inset, top);
    // Top left segment
    EVE_COLOR(map[(int)digit & EVE_OPT_NUMBER][1] ? fgcolour : bgcolour);
    EVE_VERTEX2F(left, top + inset);
    EVE_VERTEX2F(left, centre - inset);
    // Top right segment
    EVE_COLOR(map[(int)digit & EVE_OPT_NUMBER][2] ? fgcolour : bgcolour);
    EVE_VERTEX2F(right, top + inset);
    EVE_VERTEX2F(right, centre - inset);
    // Centre segment
    EVE_COLOR(map[(int)digit & EVE_OPT_NUMBER][3] ? fgcolour : bgcolour);
    EVE_VERTEX2F(left + inset, centre);
    EVE_VERTEX2F(right - inset, centre);
    // Bottom left segment
    EVE_COLOR(map[(int)digit & EVE_OPT_NUMBER][4] ? fgcolour : bgcolour);
    EVE_VERTEX2F(left, centre + inset);
    EVE_VERTEX2F(left, bottom - inset);
    // Bottom right segment
    EVE_COLOR(map[(int)digit & EVE_OPT_NUMBER][5] ? fgcolour : bgcolour);
    EVE_VERTEX2F(right, centre + inset);
    EVE_VERTEX2F(right, bottom - inset);
    // Bottom segment
    EVE_COLOR(map[(int)digit & EVE_OPT_NUMBER][6] ? fgcolour : bgcolour);
    EVE_VERTEX2F(left + inset, bottom);
    EVE_VERTEX2F(right - inset, bottom);
    EVE_RESTORE_CONTEXT();

    EVE_SAVE_CONTEXT();
#if IS_EVE_API(2, 3, 4, 5)
    EVE_VERTEX_FORMAT(2);
#endif
    EVE_COLOR((digit & EVE_OPT_FILL)?fgcolour:bgcolour);
    EVE_BEGIN(EVE_BEGIN_POINTS);
    EVE_POINT_SIZE(width);
    if (digit & EVE_OPT_DECIMAL)
    {
        EVE_VERTEX2F(right + ((width * vertex) / 8), bottom);
    }
    else if (digit & EVE_OPT_TIMECOLON)
    {
        EVE_VERTEX2F(right + ((width * vertex) / 4), (top + centre) / 2);
        EVE_VERTEX2F(right + ((width * vertex) / 4), (bottom + centre) / 2);
    }
    EVE_RESTORE_CONTEXT();
}
