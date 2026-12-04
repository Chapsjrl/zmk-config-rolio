/*
 * Copyright (c) 2023 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/hid.h>
#include <zmk/usb.h>
#include <zmk/wpm.h>

#include <dt-bindings/zmk/hid_usage.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <dt-bindings/zmk/modifiers.h>

#include "status.h"

LV_IMAGE_DECLARE(bolt);
LV_IMAGE_DECLARE(bt);
LV_IMAGE_DECLARE(bt_no_signal);
LV_IMAGE_DECLARE(bt_unbonded);
LV_IMAGE_DECLARE(usb);
LV_IMAGE_DECLARE(profile);
LV_IMAGE_DECLARE(profile_active);
LV_IMAGE_DECLARE(control_0);
LV_IMAGE_DECLARE(control_white_0);
LV_IMAGE_DECLARE(shift_0);
LV_IMAGE_DECLARE(shift_white_0);
LV_IMAGE_DECLARE(opt_0);
LV_IMAGE_DECLARE(opt_white_0);
LV_IMAGE_DECLARE(cmd_0);
LV_IMAGE_DECLARE(cmd_white_0);
LV_IMAGE_DECLARE(wizard_charging_0);
LV_IMAGE_DECLARE(wizard_charging_1);
LV_IMAGE_DECLARE(wizard_charging_2);
LV_IMAGE_DECLARE(wizard_charging_3);

#define WPM_CHART_X 8
#define WPM_CHART_Y 82
#define WPM_CHART_WIDTH 80
#define WPM_CHART_HEIGHT 40
#define WPM_CHART_PADDING 3
#define WPM_CHART_MAX 100
#define WPM_SAMPLE_INTERVAL_MS 1000
#define WIZARD_X 104
#define WIZARD_Y 4
#define WIZARD_ANIMATION_DURATION_MS 800

static const lv_image_dsc_t *wizard_charging_frames[] = {
    &wizard_charging_0,
    &wizard_charging_1,
    &wizard_charging_2,
    &wizard_charging_3,
};

struct output_status_state
{
    struct zmk_endpoint_instance selected_endpoint;
    int active_profile_index;
    bool active_profile_connected;
    bool active_profile_bonded;
};

struct layer_status_state
{
    uint8_t index;
    const char *label;
};

struct wpm_status_state
{
    uint8_t wpm;
};

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);
static bool wpm_status_started;
static uint8_t modifier_counts[8];

static void wpm_status_work_cb(struct k_work *work);
K_WORK_DELAYABLE_DEFINE(wpm_status_work, wpm_status_work_cb);

static void draw_wpm_graph(lv_event_t *event)
{
    const struct zmk_widget_status *widget = lv_event_get_user_data(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t coords;
    lv_obj_get_coords(widget->obj, &coords);
    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_color = LVGL_FOREGROUND;

    for (int i = 0; i <= 4; i++)
    {
        lv_area_t vertical = {
            .x1 = coords.x1 + WPM_CHART_X + i * 20,
            .y1 = coords.y1 + WPM_CHART_Y,
            .x2 = coords.x1 + WPM_CHART_X + i * 20,
            .y2 = coords.y1 + WPM_CHART_Y + WPM_CHART_HEIGHT - 1,
        };
        lv_area_t horizontal = {
            .x1 = coords.x1 + WPM_CHART_X,
            .y1 = coords.y1 + WPM_CHART_Y + i * 10,
            .x2 = coords.x1 + WPM_CHART_X + WPM_CHART_WIDTH - 1,
            .y2 = coords.y1 + WPM_CHART_Y + i * 10,
        };
        lv_draw_rect(layer, &rect, &vertical);
        lv_draw_rect(layer, &rect, &horizontal);
    }

    const int graph_width = WPM_CHART_WIDTH - (WPM_CHART_PADDING * 2);
    const int graph_height = WPM_CHART_HEIGHT - (WPM_CHART_PADDING * 2);
    const int baseline = WPM_CHART_Y + WPM_CHART_HEIGHT - WPM_CHART_PADDING - 2;
    lv_draw_line_dsc_t line;
    init_line_dsc(&line, LVGL_FOREGROUND, 2);
    line.round_start = true;
    line.round_end = true;

    for (int i = 0; i < WPM_SAMPLES; i++)
    {
        int value = widget->state.wpm[i];
        if (value > WPM_CHART_MAX)
        {
            value = WPM_CHART_MAX;
        }
        int32_t x = coords.x1 + WPM_CHART_X + WPM_CHART_PADDING +
                    (graph_width * i / (WPM_SAMPLES - 1));
        int32_t y = coords.y1 + baseline - (value * graph_height / WPM_CHART_MAX);
        line.p2.x = x;
        line.p2.y = y;
        if (i > 0)
        {
            lv_draw_line(layer, &line);
        }
        line.p1 = line.p2;
    }
}

static void refresh_output_status(struct zmk_widget_status *widget)
{
    const struct status_state *state = &widget->state;
    switch (state->selected_endpoint.transport)
    {
    case ZMK_TRANSPORT_USB:
        lv_image_set_src(widget->output_icon, &usb);
        lv_obj_set_pos(widget->output_icon, 56, 8);
        break;
#if IS_ENABLED(CONFIG_ZMK_BLE)
    // ZMK reports NONE when neither transport is connected; show the BLE profile state.
    case ZMK_TRANSPORT_NONE:
    case ZMK_TRANSPORT_BLE:
        if (!state->active_profile_bonded)
        {
            lv_image_set_src(widget->output_icon, &bt_unbonded);
            lv_obj_set_pos(widget->output_icon, 55, 6);
        }
        else if (state->active_profile_connected)
        {
            lv_image_set_src(widget->output_icon, &bt);
            lv_obj_set_pos(widget->output_icon, 59, 6);
        }
        else
        {
            lv_image_set_src(widget->output_icon, &bt_no_signal);
            lv_obj_set_pos(widget->output_icon, 59, 6);
        }
        break;
#else
    case ZMK_TRANSPORT_NONE:
    case ZMK_TRANSPORT_BLE:
        lv_image_set_src(widget->output_icon, NULL);
        break;
#endif
    }
}

static void refresh_ui(struct zmk_widget_status *widget)
{
    const struct status_state *state = &widget->state;
    char text[16] = {};

    // 1. Output (USB / BLE)
    refresh_output_status(widget);

    // 2. Batería
    if (state->charging)
    {
        snprintf(text, sizeof(text), "%d", state->battery);
        lv_obj_clear_flag(widget->bat_bolt, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        snprintf(text, sizeof(text), "%d%%", state->battery);
        lv_obj_add_flag(widget->bat_bolt, LV_OBJ_FLAG_HIDDEN);
    }
    lv_label_set_text(widget->bat_label, text);

    // 3. WPM y gráfica histórica
    snprintf(text, sizeof(text), "%d", state->current_wpm);
    lv_label_set_text(widget->wpm_label, text);

    // 4. Modificadores (2x2 a la derecha de la cuadrícula)
    lv_image_set_src(widget->mod_icons[0],
                     state->modifiers & (MOD_LCTL | MOD_RCTL) ? &control_white_0 : &control_0);
    lv_image_set_src(widget->mod_icons[1],
                     state->modifiers & (MOD_LSFT | MOD_RSFT) ? &shift_white_0 : &shift_0);
    lv_image_set_src(widget->mod_icons[2],
                     state->modifiers & (MOD_LALT | MOD_RALT) ? &opt_white_0 : &opt_0);
    lv_image_set_src(widget->mod_icons[3],
                     state->modifiers & (MOD_LGUI | MOD_RGUI) ? &cmd_white_0 : &cmd_0);

    // 5. Perfiles BLE
    for (int i = 0; i < 5; i++)
    {
        lv_image_set_src(widget->profile_icons[i],
                         i == state->active_profile_index ? &profile_active : &profile);
    }

    // 6. Capa activa
    if (state->layer_label == NULL)
    {
        snprintf(text, sizeof(text), "LAYER %d", state->layer_index);
    }
    else
    {
        snprintf(text, sizeof(text), "%s", state->layer_label);
    }
    lv_label_set_text(widget->layer_label, text);

    // Forzar refresco inmediato de la pantalla LS0XX
    lv_obj_invalidate(widget->obj);
}

static lv_obj_t *create_label(lv_obj_t *parent, int32_t x, int32_t y, const char *txt)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_obj_set_style_text_color(lbl, LVGL_FOREGROUND, 0);
    lv_obj_set_style_text_opa(lbl, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(lbl, x, y);
    lv_label_set_text(lbl, txt);
    return lbl;
}

static void create_rect_line(lv_obj_t *parent, int32_t x, int32_t y, int32_t w, int32_t h)
{
    lv_obj_t *line = lv_obj_create(parent);
    lv_obj_remove_style_all(line);
    lv_obj_set_pos(line, x, y);
    lv_obj_set_size(line, w, h);
    lv_obj_set_style_radius(line, 0, 0);
    lv_obj_set_style_bg_color(line, LVGL_FOREGROUND, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
}

static void set_battery_status(struct zmk_widget_status *widget, struct battery_status_state state)
{
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif
    widget->state.battery = state.level;
    refresh_ui(widget);
}

static void battery_status_update_cb(struct battery_status_state state)
{
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh)
{
    ARG_UNUSED(eh);
    return (struct battery_status_state){
        .level = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif

static void set_output_status(struct zmk_widget_status *widget, const struct output_status_state *state)
{
    widget->state.selected_endpoint = state->selected_endpoint;
    widget->state.active_profile_index = state->active_profile_index;
    widget->state.active_profile_connected = state->active_profile_connected;
    widget->state.active_profile_bonded = state->active_profile_bonded;
    refresh_ui(widget);
}

static void output_status_update_cb(struct output_status_state state)
{
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_output_status(widget, &state); }
}

static struct output_status_state output_status_get_state(const zmk_event_t *_eh)
{
    ARG_UNUSED(_eh);
    return (struct output_status_state){
        .selected_endpoint = zmk_endpoint_get_selected(),
        .active_profile_index = zmk_ble_active_profile_index(),
        .active_profile_connected = zmk_ble_active_profile_is_connected(),
        .active_profile_bonded = !zmk_ble_active_profile_is_open(),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
                            output_status_update_cb, output_status_get_state)
ZMK_SUBSCRIPTION(widget_output_status, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(widget_output_status, zmk_ble_active_profile_changed);
#endif

static void set_layer_status(struct zmk_widget_status *widget, struct layer_status_state state)
{
    widget->state.layer_index = state.index;
    widget->state.layer_label = state.label;
    refresh_ui(widget);
}

static void layer_status_update_cb(struct layer_status_state state)
{
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_layer_status(widget, state); }
}

static struct layer_status_state layer_status_get_state(const zmk_event_t *eh)
{
    ARG_UNUSED(eh);
    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    return (struct layer_status_state){
        .index = index,
        .label = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index)),
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer_status, struct layer_status_state,
                            layer_status_update_cb, layer_status_get_state)
ZMK_SUBSCRIPTION(widget_layer_status, zmk_layer_state_changed);

static void set_wpm_status(struct zmk_widget_status *widget, struct wpm_status_state state)
{
    widget->state.current_wpm = state.wpm;
    refresh_ui(widget);
}
static void wpm_status_update_cb(struct wpm_status_state state)
{
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_wpm_status(widget, state); }
}
static struct wpm_status_state wpm_status_get_state(const zmk_event_t *eh)
{
    ARG_UNUSED(eh);
    return (struct wpm_status_state){.wpm = zmk_wpm_get_state()};
}
static void wpm_status_work_cb(struct k_work *work)
{
    ARG_UNUSED(work);
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node)
    {
        for (int i = 0; i < WPM_SAMPLES - 1; i++)
        {
            widget->state.wpm[i] = widget->state.wpm[i + 1];
        }
        widget->state.wpm[WPM_SAMPLES - 1] = widget->state.current_wpm;
        lv_obj_invalidate(widget->obj);
    }
    k_work_schedule_for_queue(zmk_display_work_q(), &wpm_status_work, K_MSEC(WPM_SAMPLE_INTERVAL_MS));
}
ZMK_DISPLAY_WIDGET_LISTENER(widget_wpm_status, struct wpm_status_state,
                            wpm_status_update_cb, wpm_status_get_state)
ZMK_SUBSCRIPTION(widget_wpm_status, zmk_wpm_state_changed);
static uint8_t get_active_modifiers(void)
{
    uint8_t mods = 0;
    for (int i = 0; i < 8; i++)
    {
        if (modifier_counts[i] > 0)
        {
            mods |= BIT(i);
        }
    }
    return mods;
}
static uint8_t modifier_status_get_state(const zmk_event_t *eh)
{
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev == NULL)
    {
        return get_active_modifiers();
    }
    if (ev->usage_page == HID_USAGE_KEY && ev->keycode >= HID_USAGE_KEY_KEYBOARD_LEFTCONTROL &&
        ev->keycode <= HID_USAGE_KEY_KEYBOARD_RIGHT_GUI)
    {
        uint8_t idx = ev->keycode - HID_USAGE_KEY_KEYBOARD_LEFTCONTROL;
        if (ev->state)
        {
            modifier_counts[idx]++;
        }
        else if (modifier_counts[idx] > 0)
        {
            modifier_counts[idx]--;
        }
    }
    return get_active_modifiers();
}

static void modifier_status_update_cb(uint8_t modifiers)
{
    struct zmk_widget_status *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node)
    {
        widget->state.modifiers = modifiers;
        refresh_ui(widget);
    }
}
ZMK_DISPLAY_WIDGET_LISTENER(widget_modifier_status, uint8_t, modifier_status_update_cb,
                            modifier_status_get_state)
ZMK_SUBSCRIPTION(widget_modifier_status, zmk_keycode_state_changed);
int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent)
{
    lv_obj_set_style_bg_color(parent, LVGL_BACKGROUND, 0);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, VISTA508_DISPLAY_WIDTH, VISTA508_DISPLAY_HEIGHT);
    lv_obj_set_style_bg_color(widget->obj, LVGL_BACKGROUND, 0);
    lv_obj_set_style_bg_opa(widget->obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(widget->obj, 0, 0);
    lv_obj_set_style_pad_all(widget->obj, 0, 0);
    // Líneas divisorias originales (rectángulos de 1px)
    create_rect_line(widget->obj, 8, 74, 80, 1);
    create_rect_line(widget->obj, 8, 144, 128, 1);
    lv_obj_add_event_cb(widget->obj, draw_wpm_graph, LV_EVENT_DRAW_MAIN_END, widget);
    // SIG, BAT, WPM
    create_label(widget->obj, 8, 6, "SIG");
    widget->output_icon = lv_image_create(widget->obj);
    lv_obj_set_pos(widget->output_icon, 56, 8);
    create_label(widget->obj, 8, 28, "BAT");
    widget->bat_label = create_label(widget->obj, 50, 28, "100%");
    widget->bat_bolt = lv_image_create(widget->obj);
    lv_image_set_src(widget->bat_bolt, &bolt);
    lv_obj_set_pos(widget->bat_bolt, 79, 32);
    lv_obj_add_flag(widget->bat_bolt, LV_OBJ_FLAG_HIDDEN);
    create_label(widget->obj, 8, 50, "WPM");
    widget->wpm_label = create_label(widget->obj, 62, 50, "0");
    // Modificadores en cuadrícula 2x2 original (x=98 y 114, y=88 y 104)
    widget->mod_icons[0] = lv_image_create(widget->obj);
    lv_obj_set_pos(widget->mod_icons[0], 98, 88);
    widget->mod_icons[1] = lv_image_create(widget->obj);
    lv_obj_set_pos(widget->mod_icons[1], 114, 88);
    widget->mod_icons[2] = lv_image_create(widget->obj);
    lv_obj_set_pos(widget->mod_icons[2], 98, 104);
    widget->mod_icons[3] = lv_image_create(widget->obj);
    lv_obj_set_pos(widget->mod_icons[3], 114, 104);
    // Perfiles BLE en y=128
    for (int i = 0; i < 5; i++)
    {
        widget->profile_icons[i] = lv_image_create(widget->obj);
        lv_obj_set_pos(widget->profile_icons[i], 36 + i * 14, 128);
    }
    // Capa activa en y=148
    widget->layer_label = lv_label_create(widget->obj);
    lv_obj_set_style_text_color(widget->layer_label, LVGL_FOREGROUND, 0);
    lv_obj_set_style_text_opa(widget->layer_label, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(widget->layer_label, &lv_font_montserrat_14, 0);
    lv_obj_set_width(widget->layer_label, VISTA508_DISPLAY_WIDTH);
    lv_obj_set_style_text_align(widget->layer_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(widget->layer_label, 0, 148);
    lv_label_set_text(widget->layer_label, "DEFAULT");
    // Mago animado
    widget->wizard = lv_animimg_create(widget->obj);
    lv_obj_set_pos(widget->wizard, WIZARD_X, WIZARD_Y);
    lv_animimg_set_src(widget->wizard, (const void **)wizard_charging_frames,
                       ARRAY_SIZE(wizard_charging_frames));
    lv_animimg_set_duration(widget->wizard, WIZARD_ANIMATION_DURATION_MS);
    lv_animimg_set_repeat_count(widget->wizard, LV_ANIM_REPEAT_INFINITE);
    lv_animimg_start(widget->wizard);
    sys_slist_append(&widgets, &widget->node);
    widget_modifier_status_init();
    widget_battery_status_init();
    widget_output_status_init();
    widget_layer_status_init();
    widget_wpm_status_init();
    if (!wpm_status_started)
    {
        wpm_status_started = true;
        k_work_schedule_for_queue(zmk_display_work_q(), &wpm_status_work,
                                  K_MSEC(WPM_SAMPLE_INTERVAL_MS));
    }
    refresh_ui(widget);
    return 0;
}
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }