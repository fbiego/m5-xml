/**
 * @file screen_selector_gen.c
 * @brief Template source file for LVGL objects
 */

/*********************
 *      INCLUDES
 *********************/

#include "screen_selector_gen.h"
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

static void screen_selector_lv_obj_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void screen_selector_lv_obj_0_style_text_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void screen_selector_lv_slider_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject);
static void screen_selector_lv_slider_0_style_bg_color_binding_cb_2(lv_observer_t * observer, lv_subject_t * subject);
static void screen_selector_lv_slider_0_style_bg_color_binding_cb_3(lv_observer_t * observer, lv_subject_t * subject);

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_obj_t * screen_selector_create(void)
{
    LV_TRACE_OBJ_CREATE("begin");

    static lv_style_t style_main;
    static lv_style_t style_cont;

    static bool style_inited = false;

    if (!style_inited) {
        /*Init all styles*/
        lv_style_init(&style_main);
        lv_style_init(&style_cont);

        lv_style_set_pad_all(&style_main, 12);
        lv_style_set_pad_row(&style_main, 8);
        lv_style_set_layout(&style_main, LV_LAYOUT_FLEX);
        lv_style_set_flex_flow(&style_main, LV_FLEX_FLOW_COLUMN);
        lv_style_set_width(&style_cont, lv_pct(100));
        lv_style_set_height(&style_cont, LV_SIZE_CONTENT);
        lv_style_set_pad_row(&style_cont, 12);
        lv_style_set_pad_ver(&style_cont, 8);
        lv_style_set_layout(&style_cont, LV_LAYOUT_FLEX);
        lv_style_set_flex_flow(&style_cont, LV_FLEX_FLOW_COLUMN);

        style_inited = true;
    }


    lv_obj_t * the_root = NULL;

    #if XML_THERMOSTAT_CHECK_COMPILE_TARGET(XML_THERMOSTAT_TARGET_ALL)
    if (xml_thermostat_check_target(XML_THERMOSTAT_TARGET_ALL)) {
        lv_obj_t * lv_obj_0 = lv_obj_create(NULL);
        lv_obj_set_name_static(lv_obj_0, "screen_selector_#");
        lv_subject_add_observer_obj(subject_bg_color, screen_selector_lv_obj_0_style_bg_color_binding_cb, lv_obj_0, NULL);
        lv_subject_add_observer_obj(subject_text_color, screen_selector_lv_obj_0_style_text_color_binding_cb, lv_obj_0, NULL);

        lv_obj_add_style(lv_obj_0, &style_main, 0);
        lv_obj_t * wifi_state = lv_label_create(lv_obj_0);
        lv_obj_set_name(wifi_state, "wifi_state");
        lv_obj_set_width(wifi_state, lv_pct(100));
        lv_label_set_text(wifi_state, "Not Connected");

        lv_obj_t * lv_label_0 = lv_label_create(lv_obj_0);
        lv_obj_set_width(lv_label_0, lv_pct(100));
        lv_label_set_text(lv_label_0, "Display Brightness");

        lv_obj_t * lv_slider_0 = lv_slider_create(lv_obj_0);
        lv_obj_set_width(lv_slider_0, lv_pct(100));
        lv_slider_set_min_value(lv_slider_0, 1);
        lv_slider_set_max_value(lv_slider_0, 255);
        lv_slider_bind_value(lv_slider_0, subject_brightness);
        lv_subject_add_observer_obj(subject_accent_color, screen_selector_lv_slider_0_style_bg_color_binding_cb, lv_slider_0, NULL);
        lv_subject_add_observer_obj(subject_accent_color, screen_selector_lv_slider_0_style_bg_color_binding_cb_2, lv_slider_0, NULL);
        lv_subject_add_observer_obj(subject_accent_color, screen_selector_lv_slider_0_style_bg_color_binding_cb_3, lv_slider_0, NULL);
        lv_obj_set_ext_click_area(lv_slider_0, 20);
        lv_obj_set_gesture_bubble(lv_slider_0, false);

        lv_obj_t * lv_label_1 = lv_label_create(lv_obj_0);
        lv_obj_set_width(lv_label_1, lv_pct(100));
        lv_label_set_text(lv_label_1, "Choose your preferred theme");

        lv_obj_t * theme_list = lv_obj_create(lv_obj_0);
        lv_obj_set_name(theme_list, "theme_list");
        lv_obj_remove_style_all(theme_list);
        lv_obj_add_style(theme_list, &style_cont, 0);
        theme_item_create(theme_list, "Default", "Local");

        the_root = lv_obj_0;
    }
    #endif

    LV_TRACE_OBJ_CREATE("finished");

    return the_root;
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void screen_selector_lv_obj_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_bg_color), 0);
}

static void screen_selector_lv_obj_0_style_text_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_text_color(obj, lv_subject_get_color(subject_text_color), 0);
}

static void screen_selector_lv_slider_0_style_bg_color_binding_cb(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_accent_color), 0);
}

static void screen_selector_lv_slider_0_style_bg_color_binding_cb_2(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_accent_color), LV_PART_INDICATOR);
}

static void screen_selector_lv_slider_0_style_bg_color_binding_cb_3(lv_observer_t * observer, lv_subject_t * subject)
{
    LV_UNUSED(subject);
    lv_obj_t * obj = lv_observer_get_target_obj(observer);
    lv_obj_set_style_bg_color(obj, lv_subject_get_color(subject_accent_color), LV_PART_KNOB);
}

