/**
 * @file theme_item_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "theme_item_gen.h"
#include "../../xml_thermostat.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/***********************
 *  STATIC VARIABLES
 **********************/

/***********************
 *  STATIC PROTOTYPES
 **********************/

static void theme_item_lv_button_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void theme_item_lv_button_0_style_text_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * theme_item_create(lv_obj_t * parent, const char * theme, const char * status)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_base;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&style_base);

        lv_style_set_width(&style_base, lv_pct(100));
        lv_style_set_height(&style_base, 40);
        lv_style_set_border_width(&style_base, 0);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if XML_THERMOSTAT_CHECK_COMPILE_TARGET(XML_THERMOSTAT_TARGET_ALL)
    if (xml_thermostat_check_target(XML_THERMOSTAT_TARGET_ALL)) {
        lv_obj_t * lv_button_0 = lv_button_create(parent);
        lv_obj_set_name_static(lv_button_0, "theme_item_#");
        lv_subject_add_observer_obj(subject_accent_color, theme_item_lv_button_0_style_bg_color_binding_cb, lv_button_0, NULL);
        lv_obj_set_style_bg_color(lv_button_0, lv_color_hex(0xee591d), LV_STATE_USER_1);
        lv_subject_add_observer_obj(subject_text_color, theme_item_lv_button_0_style_text_color_binding_cb, lv_button_0, NULL);

        lv_obj_add_style(lv_button_0, &style_base, 0);
        lv_obj_t * lv_label_0 = lv_label_create(lv_button_0);
        lv_label_set_text(lv_label_0, theme);
        lv_obj_set_align(lv_label_0, LV_ALIGN_LEFT_MID);

        lv_obj_t * lv_label_1 = lv_label_create(lv_button_0);
        lv_label_set_text(lv_label_1, status);
        lv_obj_set_align(lv_label_1, LV_ALIGN_RIGHT_MID);

        the_root = lv_button_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void theme_item_lv_button_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_accent_color), 0);
}

static void theme_item_lv_button_0_style_text_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_text_color(obj, lv_subject_get_color(subject_text_color), 0);
}

