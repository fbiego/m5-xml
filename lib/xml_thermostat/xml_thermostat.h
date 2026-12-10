/**
 * @file xml_thermostat.h
 */

#ifndef LVGL_PRO_XML_THERMOSTAT_H
#define LVGL_PRO_XML_THERMOSTAT_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      DEFINES
 *********************/

/* Target(s) selected at startup: one or more XML_THERMOSTAT_TARGET_* values OR-ed together. */
#ifndef XML_THERMOSTAT_COMPILE_TARGET
#define XML_THERMOSTAT_COMPILE_TARGET XML_THERMOSTAT_TARGET_ALL
#endif

/*********************
 *      INCLUDES
 *********************/

#include "xml_thermostat_gen.h"

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL VARIABLES
 **********************/

/**********************
 * GLOBAL PROTOTYPES
 **********************/

/**
 * Initialize the component library
 */
void xml_thermostat_init(const char * asset_path);

/**********************
 *      MACROS
 **********************/

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_XML_THERMOSTAT_H*/