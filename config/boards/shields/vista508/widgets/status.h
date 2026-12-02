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
    lv_obj_t *wizard;
    uint8_t cbuf[LV_CANVAS_BUF_SIZE(VISTA508_DISPLAY_WIDTH, VISTA508_DISPLAY_HEIGHT, 1, 1)];
    struct status_state state;
};

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget);
