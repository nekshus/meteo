#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _objects_t {
    lv_obj_t *main;
    lv_obj_t *clock_text;
    lv_obj_t *status_text;
    lv_obj_t *date_text;
    lv_obj_t *summary_text;
    lv_obj_t *obj0;
    lv_obj_t *obj1;
    lv_obj_t *out_age_text;
    lv_obj_t *obj2;
    lv_obj_t *out_temp_text;
    lv_obj_t *obj3;
    lv_obj_t *out_hum_text;
    lv_obj_t *obj4;
    lv_obj_t *out_press_text;
    lv_obj_t *out_trend_text;
    lv_obj_t *obj5;
    lv_obj_t *obj6;
    lv_obj_t *obj7;
    lv_obj_t *obj8;
    lv_obj_t *obj9;
    lv_obj_t *fc_header_text;
    lv_obj_t *fc_row1_label;
    lv_obj_t *fc_wind_text;
    lv_obj_t *fc_wind_side_text;
    lv_obj_t *fc_row2_label;
    lv_obj_t *fc_precip_text;
    lv_obj_t *fc_precip_side_text;
    lv_obj_t *fc_tomorrow_label;
    lv_obj_t *fc_tomorrow_text;
    lv_obj_t *obj12;
    lv_obj_t *obj13;
    lv_obj_t *obj14;
} objects_t;

extern objects_t objects;

void create_screen_main();
void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/
