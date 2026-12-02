/*
 *
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 */

#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>
#include "util.h"

struct zmk_widget_status
{
    sys_snode_t node;
    lv_obj_t *obj;
    lv_obj_t *output_icon;
    lv_obj_t *bat_label;
    lv_obj_t *bat_bolt;
    lv_obj_t *wpm_label;
    lv_obj_t *wpm_line;
    lv_point_precise_t wpm_points[WPM_SAMPLES];
    lv_obj_t *mod_icons[4];
    lv_obj_t *profile_icons[5];
    lv_obj_t *layer_label;
    lv_obj_t *wizard;
    struct status_state state;
};

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget);
