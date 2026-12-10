/**
 * @file screen_default_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_default_gen.h"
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

static void screen_default_lv_obj_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void screen_default_lv_obj_0_style_text_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void screen_default_lv_slider_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void screen_default_lv_slider_0_style_bg_color_binding_cb_2(lv_observer_t * observer, lv_subject_t * subject);
static void screen_default_lv_slider_0_style_bg_color_binding_cb_3(lv_observer_t * observer, lv_subject_t * subject);
static void screen_default_lv_button_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * screen_default_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_main;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&style_main);

        lv_style_set_pad_row(&style_main, 16);
        lv_style_set_layout(&style_main, LV_LAYOUT_FLEX);
        lv_style_set_flex_flow(&style_main, LV_FLEX_FLOW_COLUMN);
        lv_style_set_flex_main_place(&style_main, LV_FLEX_ALIGN_CENTER);
        lv_style_set_flex_cross_place(&style_main, LV_FLEX_ALIGN_CENTER);
        lv_style_set_flex_track_place(&style_main, LV_FLEX_ALIGN_CENTER);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if XML_THERMOSTAT_CHECK_COMPILE_TARGET(XML_THERMOSTAT_TARGET_ALL)
    if (xml_thermostat_check_target(XML_THERMOSTAT_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "screen_default_#");
        lv_subject_add_observer_obj(subject_bg_color, screen_default_lv_obj_0_style_bg_color_binding_cb, lv_obj_0, NULL);
        lv_subject_add_observer_obj(subject_text_color, screen_default_lv_obj_0_style_text_color_binding_cb, lv_obj_0, NULL);

        lv_obj_add_style(lv_obj_0, &style_main, 0);
        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_label_bind_text(lv_label_0, subject_room, "Room: %d °C");

        lv_obj_t * lv_slider_0 = lv_slider_create(lv_obj_0);
        lv_obj_set_width(lv_slider_0, 200);
        lv_slider_set_min_value(lv_slider_0, 18);
        lv_slider_set_max_value(lv_slider_0, 28);
        lv_slider_bind_value(lv_slider_0, subject_temp);
        lv_subject_add_observer_obj(subject_accent_color, screen_default_lv_slider_0_style_bg_color_binding_cb, lv_slider_0, NULL);
        lv_subject_add_observer_obj(subject_accent_color, screen_default_lv_slider_0_style_bg_color_binding_cb_2, lv_slider_0, NULL);
        lv_subject_add_observer_obj(subject_accent_color, screen_default_lv_slider_0_style_bg_color_binding_cb_3, lv_slider_0, NULL);
        lv_obj_set_ext_click_area(lv_slider_0, 20);
        lv_obj_set_gesture_bubble(lv_slider_0, false);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_label_bind_text(lv_label_1, subject_temp, "Target: %d °C");

        lv_obj_t * lv_button_0 = lv_button_create(lv_obj_0);
        lv_obj_set_width(lv_button_0, 100);
        lv_obj_set_height(lv_button_0, 40);
        lv_subject_add_observer_obj(subject_accent_color, screen_default_lv_button_0_style_bg_color_binding_cb, lv_button_0, NULL);
        lv_obj_t * lv_label_2 = lv_label_create(lv_button_0);
        lv_label_set_text(lv_label_2, "Boost");
        lv_obj_set_align(lv_label_2, LV_ALIGN_CENTER);

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void screen_default_lv_obj_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_bg_color), 0);
}

static void screen_default_lv_obj_0_style_text_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_text_color(obj, lv_subject_get_color(subject_text_color), 0);
}

static void screen_default_lv_slider_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_accent_color), 0);
}

static void screen_default_lv_slider_0_style_bg_color_binding_cb_2(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_accent_color), LV_PART_INDICATOR);
}

static void screen_default_lv_slider_0_style_bg_color_binding_cb_3(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_accent_color), LV_PART_KNOB);
}

static void screen_default_lv_button_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_accent_color), 0);
}

