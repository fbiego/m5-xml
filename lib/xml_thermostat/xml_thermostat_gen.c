/**
 * @file xml_thermostat_gen.c
 */

/*********************
 *      INCLUDES
 *********************/

#include "xml_thermostat.h"

#if defined(LV_USE_XML) && LV_USE_XML
#endif /* LV_USE_XML */

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void check_font(lv_font_t ** font, const char * name);

/**********************
 *  STATIC VARIABLES
 **********************/

static uint32_t xml_thermostat_target = XML_THERMOSTAT_COMPILE_TARGET;

/*----------------
 * Translations
 *----------------*/

#ifndef LV_EDITOR_PREVIEW
    static const char * translation_languages[] = {"en", "de", NULL};
    static const char * translation_tags[] = {"dog", "cat", "house", NULL};
    static const char * translation_texts[] = {
        "This is a dog", "Das ist ein Hund", /* dog */
        "A curious little cat", "Eine neugierige kleine Katze", /* cat */
        "The house is cozy and warm", "Das Haus ist gemütlich und warm", /* house */
    };
#endif

/**********************
 *  GLOBAL VARIABLES
 **********************/

/*--------------------
 *  Permanent screens
 *-------------------*/

/*----------------
 * Fonts
 *----------------*/



/*----------------
 * Images
 *----------------*/



/*----------------
 * Global styles
 *----------------*/

/*----------------
 * Subjects
 *----------------*/

lv_subject_t * subject_room;
lv_subject_t * subject_temp;
lv_subject_t * subject_bg_color;
lv_subject_t * subject_text_color;
lv_subject_t * subject_accent_color;

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void xml_thermostat_init_gen(const char * asset_path)
{

    /*----------------
     * Fonts
     *----------------*/




    /*----------------
     * Images
     *----------------*/



    /*----------------
     * Global styles
     *----------------*/

    /*----------------
     * Subjects
     *----------------*/
    subject_room = lv_subject_create(LV_SUBJECT_TYPE_INT);
    lv_subject_set_int(subject_room, 21);
    subject_temp = lv_subject_create(LV_SUBJECT_TYPE_INT);
    lv_subject_set_int(subject_temp, 22);
    subject_bg_color = lv_subject_create(LV_SUBJECT_TYPE_COLOR);
    lv_subject_set_color(subject_bg_color, lv_color_hex(0x1b2733));
    subject_text_color = lv_subject_create(LV_SUBJECT_TYPE_COLOR);
    lv_subject_set_color(subject_text_color, lv_color_hex(0xffffff));
    subject_accent_color = lv_subject_create(LV_SUBJECT_TYPE_COLOR);
    lv_subject_set_color(subject_accent_color, lv_color_hex(0x26a69a));

    /*----------------
     * Translations
     *----------------*/

    #ifndef LV_EDITOR_PREVIEW
        lv_translation_add_static(translation_languages, translation_tags, translation_texts);
        lv_translation_set_language(translation_languages[0]);
    #endif

#if defined(LV_USE_XML) && LV_USE_XML
    /* Register widgets */


    /* Register fonts */

    /* Register subjects */
    lv_xml_register_subject(NULL, "subject_room", subject_room);
    lv_xml_register_subject(NULL, "subject_temp", subject_temp);
    lv_xml_register_subject(NULL, "subject_bg_color", subject_bg_color);
    lv_xml_register_subject(NULL, "subject_text_color", subject_text_color);
    lv_xml_register_subject(NULL, "subject_accent_color", subject_accent_color);

    /* Register callbacks */

    /* Register easing callbacks */

    /* Register images */
#endif

#if !defined(LV_USE_XML) || LV_USE_XML == 0
    /*--------------------
     *  Permanent screens
     *-------------------*/
    /* If XML is enabled it's assumed that the permanent screens are created
     * manually from XML using lv_xml_create() */
#endif
}

void xml_thermostat_set_target(uint32_t target)
{
    xml_thermostat_target = target;
}

uint32_t xml_thermostat_get_target(void)
{
    return xml_thermostat_target;
}

bool xml_thermostat_check_target(uint32_t target)
{
    return (xml_thermostat_target & target) ? true : false;
}

/* Callbacks */

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void check_font(lv_font_t ** font, const char * name)
{
    if (!(*font)) {
        *font = (lv_font_t *)LV_FONT_DEFAULT;
        LV_LOG_WARN("font `%s` was not set. Using `LV_FONT_DEFAULT` instead", name);
    }
}