/**
 * @file xml_thermostat_gen.h
 */

#ifndef LVGL_PRO_XML_THERMOSTAT_GEN_H
#define LVGL_PRO_XML_THERMOSTAT_GEN_H

#ifndef UI_SUBJECT_STRING_LENGTH
#define UI_SUBJECT_STRING_LENGTH 256
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
    #include "lvgl.h"
#else
    #include "lvgl/lvgl.h"
#endif

#if defined(LV_USE_XML) && LV_USE_XML
    #include "lv_xml/lv_xml.h"
#endif



/* Prototypes for target functions, needed by responsive const definitions */

void xml_thermostat_set_target(uint32_t target);
uint32_t xml_thermostat_get_target(void);
bool xml_thermostat_check_target(uint32_t target);

/*********************
 *      DEFINES
 *********************/

#define XML_THERMOSTAT_TARGET_UNDEFINED  (0 << 1)
#define XML_THERMOSTAT_TARGET_TARGET1    (1 << 1)
#define XML_THERMOSTAT_TARGET_ALL        0x0FFFFFFF

/* By default compile for all targets, allowing to switch to any targets at runtime */
#ifndef XML_THERMOSTAT_COMPILE_TARGET
#define XML_THERMOSTAT_COMPILE_TARGET XML_THERMOSTAT_TARGET_ALL
#endif

#define XML_THERMOSTAT_CHECK_COMPILE_TARGET(target) (XML_THERMOSTAT_COMPILE_TARGET & (target) ? 1 : 0)

#ifndef LV_XML_EVAL_STRING_BUF_SIZE
    #define LV_XML_EVAL_STRING_BUF_SIZE 256
#endif

/**
 * Animation path of a style transition with a `bezier(…)` easing. The control
 * points come from the transition descriptor's `user_data`, as a transition
 * descriptor cannot store animation parameters itself.
 */
static inline int32_t xml_thermostat_style_transition_bezier_path_helper(const lv_anim_t * a)
{
    const lv_anim_bezier3_para_t * para = (const lv_anim_bezier3_para_t *)lv_anim_get_user_data(a);
    if(para == NULL) return lv_anim_path_linear(a);

    lv_anim_t a_tmp = *a;
    lv_anim_set_bezier3_param(&a_tmp, para->x1, para->y1, para->x2, para->y2);
    return lv_anim_path_custom_bezier3(&a_tmp);
}

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL VARIABLES
 **********************/

/*-------------------
 * Permanent screens
 *------------------*/

/*----------------
 * Global styles
 *----------------*/

/*----------------
 * Fonts
 *----------------*/

/* Targets: any */
extern lv_font_t * font_sony_24;


/*----------------
 * Images
 *----------------*/

/* Targets: any */
extern const void * img_lvgl;
extern const void * img_xmas_wallpaper;

/*----------------
 * Subjects
 *----------------*/

extern lv_subject_t * subject_brightness;
extern lv_subject_t * subject_room;
extern lv_subject_t * subject_temp;
extern lv_subject_t * subject_bg_color;
extern lv_subject_t * subject_text_color;
extern lv_subject_t * subject_accent_color;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

/*----------------
 * Event Callbacks
 *----------------*/

/*----------------
 * Easing Callbacks
 *----------------*/

/**
 * Initialize the component library
 */

void xml_thermostat_init_gen(const char * asset_path);

/**********************
 *      MACROS
 **********************/

/**********************
 *   POST INCLUDES
 **********************/

/*Include all the widgets, components and screens of this library*/
#include "components/theme_item/theme_item_gen.h"
#include "screens/screen_default/screen_default_gen.h"
#include "screens/screen_selector/screen_selector_gen.h"

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LVGL_PRO_XML_THERMOSTAT_GEN_H*/