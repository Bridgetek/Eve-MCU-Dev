/**
 * @file EVE_config.h
 * @brief Overridable configuration file for target application.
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
#define EVE_MODULE EVE_NO_MODULE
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
#define EVE_DEVICE EVE_BT817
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
#define EVE_PANEL EVE_NO_PANEL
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
#define EVE_DISPLAY_RES EVE_WVGA
#endif
//@} 

/**
 * @brief Optional parallel RGB output colour depth.
 * @details Leave undefined to retain the device-specific reset value.
 *          Select a format supported by the EVE device and display.
 *
 * Examples:
 * #define EVE_DISP_OUTBITS EVE_OUTBITS_RGB666 // 18-bit RGB
 * #define EVE_DISP_OUTBITS EVE_OUTBITS_RGB888 // 24-bit RGB
 */
//@{
#ifndef EVE_DISP_OUTBITS
#undef EVE_DISP_OUTBITS
#endif
//@}

/**
 * @brief Enable or Disable QuadSPI.
 * @details When enabled, the HAL configures the EVE device for the requested SPI
 *      interface mode. The HAL then uses MCU_SetSPIMode() or Platform_SetSPIMode()
 *      to configure the host SPI interface accordingly.
 *      EVE_QSPI_ENABLE may be defined externally to enable QSPI, otherwise it
 *      remains undefined.
 * 
 * @note QSPI is only supported on devices from EVE API 2 onwards. It is not
 *      supported on FT80x devices. By defualt, this is disabled.
 * @note The QUADSPI_ENABLE macro has been deprecated in favour of EVE_QSPI_ENABLE.
 *      Please update references accordingly.
 */
//@{
#ifndef EVE_QSPI_ENABLE
#undef EVE_QSPI_ENABLE
#endif
//@}

/**
 * @brief Set RAM_G size for BT82X only
 */
//@{
#ifndef EVE_RAM_G_CONFIG_SIZE
#define EVE_RAM_G_CONFIG_SIZE EVE_RAM_G_1_GBIT
#endif
//@}

/**
 * @brief Select the touchscreen automatically for BT82X or use EVE_REG_TOUCH_CONFIG.
 *      The default for FT81X/BT88X/BT81X is undefined (#undef). Assign the desired 
 *      I2C address or type (BT82X) by defining the value (#define). 
 */
//@{
#ifndef EVE_TOUCH_ADDR
#undef EVE_TOUCH_ADDR
#endif

#ifndef EVE_TOUCH_TYPE
#undef EVE_TOUCH_TYPE
#endif
//@}

/**
 * @brief Enable or Disable custom touch FW load.
 * @details If the macro is set, then custom touch FW will be loaded during EVE
 *      initialisation from the binary data array in the "custom_touch_fw.c" file.
 *		Applicable to FT81X/BT88X/BT81X devices only.
 *
 *      EVE_CUSTOM_TOUCH may be defined externally to enable custom touch.
 *      It is also enabled automatically for panels which require it.
 *      Otherwise it remains undefined.
 *
 * @note EVE_TOUCH_ADDR settings will be overridden when using EVE_CUSTOM_TOUCH.
 * @note Custom touch for the BT82X series is implemented in extension patches.
 *
 */
//@{
#ifndef EVE_CUSTOM_TOUCH
#undef EVE_CUSTOM_TOUCH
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
#define EVE_COPRO_METHOD EVE_COPRO_CMDB_WRITE
#endif
//@}

/**
 * @brief Enable optional LCD panel driver initialisation.
 * @details If this macro is defined then lcd_driver_init() from the
 *      "lcd_panel_init.c" file is called before EVE is initialised in EVE_Hal.c.
 * 
 *      The LCD panel driver interface requires MCU-specific support
 *      and may use the SPI interface shared with EVE using a separate CS#
 *      signal, a separate SPI interface, or GPIO based bit-banging.
 *      If this macro is undefined then no LCD panel driver
 *      initialisation is performed.
 */
//@{
#ifndef EVE_LCD_INIT
#undef EVE_LCD_INIT
#endif
//@}

#endif /* _EVE_CONFIG_H */
