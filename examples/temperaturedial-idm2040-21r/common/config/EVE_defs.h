/**
 * @file EVE_defs.h
 * @brief Custom EVE configuration definitions for the IDM2040-21R temperature dial example.
 *
 * @details Derived from the EVE-MCU-Dev library's EVE_defs.h, with
 *          definitions and configuration options not relevant to this
 *          example removed.
 *
 * @note This header overrides the default library implementation and
 *       is intended for use with the accompanying custom EVE_config.h.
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

#ifndef _EVE_DEFS_H
#define _EVE_DEFS_H

/* EVE DEFS */

/**
 * @brief Definitions used for target device selection.
 * @details The following options are defined for the EVE_DEVICE macro.
 */
#define EVE_FT800 800


/**
 * @brief Select Bridgetek EVE Module or Development Kit Types.
 * @details The following options are defined for the EVE_MODULE macro:
 *
 *      IDM204021R       - IDM2040-21R (FT800 with 2.1-inch display)
 *
 * Setting EVE_MODULE will select the correct EVE_DEVICE, EVE_PANEL and EVE_DISPLAY_RES.
 */
//@{
#define EVE_IDM204021R      204021  // IDM2040-21R 
#define EVE_NO_MODULE       0
//@}

/**
 * @brief Define Bridgetek Panel Types
 * @details The following options are defined for the EVE_PANEL macro.
 */
//@{
#define EVE_DP_IDM21R   21      // IDM204021R (Capacitive)
#define EVE_NO_PANEL    0
//@}

/** 
 * @brief Select Display Resolutions for Common Panels
 * @details The following options are defined for the EVE_DISPLAY_RES macro:
 *      QVGA      - 320x240   e.g. DP-0351-11A
 *      WQVGA     - 480x272   e.g. DP-0431-11A, DP-0502-11A
 *      WQVGAR    - 480x480   e.g. IDM2040-21R with 2.1-inch round display
 *      WVGA      - 800x480   e.g. DP-0501-01A, DP-0501-11A, DP-0701-01A
 *      WSVGA     - 1024x600  e.g. BT817 with 7-inch display
 *      WXGA      - 1280x800  e.g. DP-1011-01A
 *      WXGA_NG   - 1280x800  e.g. DP-1011-02A
 *      FULLHD    - 1920x1080 e.g. DP-1561-01A, DP-1561-02A
 *      WUXGA     - 1920x1200 e.g. DP-1012-01A
 */
//@{
#define EVE_WQVGAR  480480     // 480x480   e.g. IDM2040-21R with 2.1-inch round display
//@}

/**
 * @brief Definitions for transfer methods for co-processor lists.
 * @details These can enable the use of REG_CMDB_WRITE on EVE2 onwards
 *      or enable the INT# line to be used when REG_CMD_WRITE method
 *      is being used. See the "Command FIFO" section in the Programming
 *      Guides for details of the differences. The "Interrupts" section
 *      in the Data Sheets explains the use of the INT# line.
 *      The EVE_COPRO_INT option is not permissible with the
 *      EVE_COPRO_CMDB_WRITE setting and will be ignored.
 */
//@{
// Use REG_CMDB_WRITE to add data to the co-processor command buffer.
// Supported on EVE2 onwards.
#define EVE_COPRO_CMDB_WRITE     0
// Write directly to the co-processor circular buffer and update REG_CMD_WRITE.
#define EVE_COPRO_CMD_WRITE      1
// Use the INT# line to detect completion of the co-processor command list.
// Uses the EVE_COPRO_CMD_WRITE method.
#define EVE_COPRO_INT            3
//@}

#endif /* _EVE_DEFS_H */
