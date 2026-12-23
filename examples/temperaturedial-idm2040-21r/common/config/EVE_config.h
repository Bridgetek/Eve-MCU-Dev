/**
 * @file EVE_config.h
 * @brief Custom EVE configuration for the IDM2040-21R temperature dial example.
 *
 * @details Derived from the EVE-MCU-Dev library's EVE_config.h, with
 *          configuration settings restricted to those relevant to this
 *          example.
 *
 * @note This header overrides the default library implementation and
 *       is intended for use with the accompanying custom EVE_defs.h.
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

#ifndef _EVE_CONFIG_H
#define _EVE_CONFIG_H

/*
 * Include the EVE configuration definitions from the include search path.
 * A custom EVE_config.h therefore requires a compatible EVE_defs.h.
 */
#include <EVE_defs.h>

/* EVE CONFIG */

/**
 * @brief EVE device and screen configuration file.
 * @details The macro EVE_DEVICE and the panel display settings (EVE_DISP_*) 
 *      must be configured in this file. 
 *      For BT82x the EVE_RAM_G_CONFIG_SIZE macro must also be configured.
 *      Values from the macros defined in this file can be used in code 
 *      based on this library. 
 * 
 *      To make a custom configuration file, edit this file as required as 
 *      long as the macros listed above are correctly defined.
 *
 *      This file is included with angle brackets in EVE_settings.h and can
 *      therefore be provided from anywhere in the include search path to
 *      override the library copy. A compatible EVE_defs.h must also be
 *      available in the include search path.
 *
 * @note This header is included by EVE_settings.h and may also be included
 *      directly where access to the configured values is required.
 */

/** 
 * @brief Module selection.
 * @details  If this is set to a valid module type then the EVE_DEVICE and 
 *      EVE_DISPLAY_RES values will be set accordingly.
 *      This selection will override any EVE_PANEL, EVE_DEVICE and EVE_DISPLAY_RES
 *      settings.
 * 
 * @note The MODULE_TYPE macro has been deprecated in favour of EVE_MODULE.
 *      Please update references accordingly.
 */
//@{
#ifndef EVE_MODULE
#define EVE_MODULE EVE_IDM204021R
#endif
//@}

/**
 * @brief Select the EVE controller type.
 * @details In EVE.h the EVE controller type will lead to the selection of 
 *      the EVE Programming support methods via macros "EVE_API" where the 
 *      value depends on the level of the EVE device support. 
 *      Alternatively, to override this directly set the EVE_API and 
 *      EVE_SUB_API macro as required.
 * 
 * @note The FT8XX_TYPE macro has been deprecated in favour of EVE_DEVICE.
 *      Please update references accordingly.
 */
//@{
#ifndef EVE_DEVICE
#define EVE_DEVICE EVE_FT800
#endif
//@}

/**
 * @brief Select the EVE panel type.
 * @details Setting the EVE panel type to a valid value will lead to the 
 *      selection of the EVE panel which in turn will select a valid 
 *      EVE_DISPLAY_RES setting.
 *      This setting will override the EVE_DISPLAY_RES setting.
 * 
 * @note The PANEL_TYPE macro has been deprecated in favour of EVE_PANEL.
 *      Please update references accordingly.
 */
//@{
#ifndef EVE_PANEL
#define EVE_PANEL EVE_DP_IDM21R
#endif
//@}

/**
 * @brief Match display resolution to panel type.
 * @details The distribution default is WVGA (800x480).
 * 
 * @note The DISPLAY_RES macro has been deprecated in favour of EVE_DISPLAY_RES.
 *      Please update references accordingly.
 */
//@{
#ifndef EVE_DISPLAY_RES
#define EVE_DISPLAY_RES EVE_WQVGAR
#endif
//@} 

/**
 * @brief Specify method to write to the co-processor circular buffer.
 * @details If the macro is set then the appropriate method of writing to
 *      the co-processor is used.
 * 
 *      If this is undefined then EVE_COPRO_CMD_WRITE is used for EVE1
 *      and EVE_COPRO_CMDB_WRITE is used for EVE2 onwards.
 *      If EVE_COPRO_CMDB_WRITE is selected on EVE1, the setting
 *      will be changed to EVE_COPRO_CMD_WRITE.
 *      EVE_COPRO_INT can be used to modify the EVE_COPRO_CMD_WRITE
 *      method to use the hardware INT# line as well. This requires support
 *      from the port in the MCU layer.
 */
//@{
#ifndef EVE_COPRO_METHOD
#define EVE_COPRO_METHOD EVE_COPRO_CMD_WRITE
#endif
//@}


/**
 * @brief Enable EVE interrupt flag management for touchscreen input
 *        independently of the library supported EVE_COPRO_INT
 *        co-processor method.
 */
#define EVE_MANAGE_INTERRUPTS

#endif /* _EVE_CONFIG_H */
