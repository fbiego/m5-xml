list(
  APPEND
  LV_EDITOR_PROJECT_SOURCES
  ${CMAKE_CURRENT_LIST_DIR}/components/theme_item/theme_item_gen.c
  ${CMAKE_CURRENT_LIST_DIR}/screens/screen_default/screen_default_gen.c
  ${CMAKE_CURRENT_LIST_DIR}/screens/screen_selector/screen_selector_gen.c
  ${CMAKE_CURRENT_LIST_DIR}/xml_thermostat_gen.c
  ${CMAKE_CURRENT_LIST_DIR}/xml_thermostat.c)