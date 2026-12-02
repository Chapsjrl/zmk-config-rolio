/*
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include "util.h"

LV_IMAGE_DECLARE(bolt);

void rotate_canvas(lv_obj_t *canvas, lv_color_t cbuf[])
{
    static lv_color_t cbuf_tmp[CANVAS_SIZE * CANVAS_SIZE];
    memcpy(cbuf_tmp, cbuf, sizeof(cbuf_tmp));

    lv_image_dsc_t img = {
        .header.magic = LV_IMAGE_HEADER_MAGIC,
        .header.cf = LV_COLOR_FORMAT_NATIVE,
        .header.w = CANVAS_SIZE,
        .header.h = CANVAS_SIZE,
        .header.stride = CANVAS_SIZE * sizeof(lv_color_t),
        .data_size = sizeof(cbuf_tmp),
        .data = (const uint8_t *)cbuf_tmp,
    };

    lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_COVER);

    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);

    lv_draw_image_dsc_t img_dsc;
    lv_draw_image_dsc_init(&img_dsc);
    img_dsc.src = &img;
    img_dsc.rotation = 900;
    img_dsc.pivot.x = CANVAS_SIZE / 2;
    img_dsc.pivot.y = CANVAS_SIZE / 2;

    lv_area_t coords = {0, 0, CANVAS_SIZE - 1, CANVAS_SIZE - 1};
    lv_draw_image(&layer, &img_dsc, &coords);

    lv_canvas_finish_layer(canvas, &layer);
}

void draw_battery(lv_obj_t *canvas, const struct status_state *state)
{
    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);

    lv_draw_label_dsc_t label_dsc;
    init_label_dsc(&label_dsc, LVGL_FOREGROUND, &lv_font_montserrat_16, LV_TEXT_ALIGN_LEFT);

    lv_draw_rect_dsc_t rect_black_dsc;
    init_rect_dsc(&rect_black_dsc, LVGL_BACKGROUND);
    lv_draw_rect_dsc_t rect_white_dsc;
    init_rect_dsc(&rect_white_dsc, LVGL_FOREGROUND);

    lv_area_t r1 = {0, 2, 28, 13};
    lv_draw_rect(&layer, &rect_white_dsc, &r1);

    lv_area_t r2 = {1, 3, 27, 12};
    lv_draw_rect(&layer, &rect_black_dsc, &r2);

    int fill_w = (state->battery + 2) / 4;
    if (fill_w > 0)
    {
        lv_area_t r3 = {2, 4, 2 + fill_w - 1, 11};
        lv_draw_rect(&layer, &rect_white_dsc, &r3);
    }

    lv_area_t r4 = {30, 5, 32, 10};
    lv_draw_rect(&layer, &rect_white_dsc, &r4);

    lv_area_t r5 = {31, 6, 31, 9};
    lv_draw_rect(&layer, &rect_black_dsc, &r5);

    if (state->charging)
    {
        lv_draw_image_dsc_t img_dsc;
        lv_draw_image_dsc_init(&img_dsc);
        img_dsc.src = &bolt;
        lv_area_t bolt_coords = {9, -1, 9 + bolt.header.w - 1, -1 + bolt.header.h - 1};
        lv_draw_image(&layer, &img_dsc, &bolt_coords);
    }

    char charge_text[6] = {};
    snprintf(charge_text, sizeof(charge_text), "%d%%", state->battery);
    label_dsc.text = charge_text;
    lv_area_t text_coords = {37, 0, 96, 20};
    lv_draw_label(&layer, &label_dsc, &text_coords);

    lv_canvas_finish_layer(canvas, &layer);
}

void init_label_dsc(lv_draw_label_dsc_t *label_dsc, lv_color_t color, const lv_font_t *font,
                    lv_text_align_t align)
{
    lv_draw_label_dsc_init(label_dsc);
    label_dsc->color = color;
    label_dsc->font = font;
    label_dsc->align = align;
}

void init_rect_dsc(lv_draw_rect_dsc_t *rect_dsc, lv_color_t bg_color)
{
    lv_draw_rect_dsc_init(rect_dsc);
    rect_dsc->bg_color = bg_color;
}

void init_line_dsc(lv_draw_line_dsc_t *line_dsc, lv_color_t color, uint8_t width)
{
    lv_draw_line_dsc_init(line_dsc);
    line_dsc->color = color;
    line_dsc->width = width;
}

void init_arc_dsc(lv_draw_arc_dsc_t *arc_dsc, lv_color_t color, uint8_t width)
{
    lv_draw_arc_dsc_init(arc_dsc);
    arc_dsc->color = color;
    arc_dsc->width = width;
}
