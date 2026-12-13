/*
Copyright 2019 @foostan
Copyright 2020 Drashna Jaelre <@drashna>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include <stdint.h>
#include "action.h"
#include "action_layer.h"
#include "action_util.h"
#include "keycodes.h"
#include "modifiers.h"
#include "os_detection.h"
#include "quantum.h"
#include "quantum_keycodes.h"
#include QMK_KEYBOARD_H

#ifdef CONSOLE_ENABLE
#    define debug(str) uprintf(str)
#else
#    define debug(str)
#endif

// Layers enum
enum { BASE = 0, GAMING, NUM_MOUSE, G_NUMS, SIMBOLS, HYPR, FNK_NPAD, CONTROL, WIN };

typedef enum {
    TD_NONE,
    TD_UNKNOWN,
    TD_SINGLE_TAP,
    TD_SINGLE_HOLD,
    TD_DOUBLE_TAP,
    TD_DOUBLE_HOLD,
    TD_DOUBLE_SINGLE_TAP, // Send two single taps
    TD_TRIPLE_TAP,
    TD_TRIPLE_HOLD
} td_state_t;

typedef struct {
    bool       is_press_action;
    td_state_t state;
} td_tap_t;

typedef struct {
    td_state_t state;
    uint8_t    triple_hold_layer;
} gui_td_t;

// Tap dance enums
enum {
    G_MO_L,
    G_MO_R,
};

td_state_t cur_dance(tap_dance_state_t *state);

void gui_finished(tap_dance_state_t *state, void *user_data);
void gui_reset(tap_dance_state_t *state, void *user_data);

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

    [BASE] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        KC_ESC, KC_Q, KC_W, KC_E, KC_R, KC_T, XXXXXXX, KC_VOLU, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_BSPC,
        //-----------------------------------------------------------------------------------------------------------------||
        KC_LSFT, KC_A, KC_S, KC_D, KC_F, KC_G, KC_MPLY, KC_VOLD, KC_H, KC_J, KC_K, KC_L, KC_SCLN, MT(MOD_RSFT, KC_QUOT),
        //-----------------------------------------------------------------------------------------------------------------||
        KC_LCTL, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, MT(MOD_RCTL, KC_TAB),
        //-----------------------------------------------------------------------------------------------------------------||
        KC_LALT, LT(NUM_MOUSE, KC_SPC), TD(G_MO_L), TD(G_MO_R), LT(SIMBOLS, KC_ENT), MO(FNK_NPAD)
        //-----------------------------------------------------------------------------------------------------------------||
        ),
    // [GAMING] = LAYOUT_split_3x6_3_ex2(
    //     //-----------------------------------------------------------------------------------------------------------------||
    //     KC_ESC, KC_Q, KC_W, KC_E, KC_R, KC_T, KC_F3, KC_VOLU, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_BSPC,
    //     //-----------------------------------------------------------------------------------------------------------------||
    //     KC_LSFT, KC_A, KC_S, KC_D, KC_F, KC_G, KC_F5, KC_VOLD, KC_H, KC_J, KC_K, KC_L, KC_SCLN, MT(MOD_RSFT, KC_QUOT),
    //     //-----------------------------------------------------------------------------------------------------------------||
    //     KC_LCTL, KC_Z, KC_X, KC_C, KC_V, KC_B, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_TAB,
    //     //-----------------------------------------------------------------------------------------------------------------||
    //     KC_LALT, KC_SPC, MO(G_NUMS), TD(G_MO), LT(SIMBOLS, KC_ENT), MO(FNK_NPAD)
    //     //-----------------------------------------------------------------------------------------------------------------||
    //     ),
    [GAMING] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        KC_ESC, KC_T, KC_Q, KC_W, KC_E, KC_R, KC_F3, KC_VOLU, KC_Y, KC_U, KC_I, KC_O, KC_P, KC_BSPC,
        //-----------------------------------------------------------------------------------------------------------------||
        KC_LSFT, KC_G, KC_A, KC_S, KC_D, KC_F, KC_F5, KC_VOLD, KC_H, KC_J, KC_K, KC_L, KC_SCLN, MT(MOD_RSFT, KC_QUOT),
        //-----------------------------------------------------------------------------------------------------------------||
        KC_LCTL, KC_B, KC_Z, KC_X, KC_C, KC_V, KC_N, KC_M, KC_COMM, KC_DOT, KC_SLSH, KC_TAB,
        //-----------------------------------------------------------------------------------------------------------------||
        KC_LALT, KC_SPC, MO(G_NUMS), TD(G_MO_R), LT(SIMBOLS, KC_ENT), MO(FNK_NPAD)
        //-----------------------------------------------------------------------------------------------------------------||
        ),
    [NUM_MOUSE] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        _______, KC_1, KC_2, KC_3, KC_4, KC_5, MS_WHLL, MS_WHLU, KC_6, KC_7, KC_8, KC_9, KC_0, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, MS_BTN2, MS_BTN4, MS_UP, MS_BTN5, MS_WHLU, MS_WHLR, MS_BTN3, KC_LEFT, KC_DOWN, KC_UP, KC_RGHT, KC_CAPS, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, MS_BTN1, MS_LEFT, MS_DOWN, MS_RGHT, MS_WHLD, KC_HOME, KC_PGDN, KC_PGUP, KC_END, KC_APP, KC_LALT,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, _______, _______, MS_BTN1, MO(SIMBOLS), MS_BTN2
        //-----------------------------------------------------------------------------------------------------------------||
        ),
    [G_NUMS] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        _______, KC_1, KC_2, KC_3, KC_4, KC_5, XXXXXXX, MS_WHLU, KC_6, KC_7, KC_8, KC_9, KC_0, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, KC_6, KC_7, KC_8, KC_9, KC_0, XXXXXXX, MS_WHLD, KC_LEFT, KC_DOWN, KC_UP, KC_RGHT, KC_CAPS, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, KC_HOME, KC_PGDN, KC_PGUP, KC_END, KC_DEL, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, _______, _______, XXXXXXX, XXXXXXX, XXXXXXX
        //-----------------------------------------------------------------------------------------------------------------||
        ),

    [SIMBOLS] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        S(KC_GRV), S(KC_1), S(KC_2), S(KC_3), S(KC_4), S(KC_5), _______, _______, S(KC_6), S(KC_7), S(KC_8), S(KC_9), S(KC_0), _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, KC_MPRV, KC_MPLY, KC_MNXT, KC_MSTP, KC_MUTE, _______, _______, KC_EQL, KC_MINS, S(KC_BSLS), KC_LBRC, KC_RBRC, KC_GRV,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, XXXXXXX, XXXXXXX, ALGR(KC_COMM), KC_F20, XXXXXXX, S(KC_EQL), S(KC_MINS), S(KC_COMM), S(KC_DOT), KC_BSLS, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, MO(NUM_MOUSE), MO(CONTROL), _______, _______, _______
        //-----------------------------------------------------------------------------------------------------------------||
        ),

    [HYPR] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        _______, G(KC_1), G(KC_2), G(KC_3), G(KC_4), G(KC_5), _______, _______, G(KC_6), G(KC_7), G(KC_8), G(KC_9), G(KC_0), _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, G(KC_Q), G(KC_W), G(KC_D), G(KC_G), G(KC_E), _______, _______, G(KC_H), G(KC_J), G(KC_K), G(KC_L), G(KC_SCLN), _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, G(KC_Z), G(KC_S), G(KC_C), G(KC_V), G(KC_B), G(KC_N), G(KC_M), G(KC_COMM), G(KC_DOT), G(KC_SLSH), _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, G(KC_SPC), _______, _______, G(KC_ENT), KC_LALT
        //-----------------------------------------------------------------------------------------------------------------||
        ),
    [WIN] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        _______, XXXXXXX, XXXXXXX, XXXXXXX, LCG(KC_F4), LCG(KC_T), XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, XXXXXXX, XXXXXXX, LCG(KC_D), XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, LCG(KC_LEFT), G(KC_TAB), G(KC_TAB), LCG(KC_RGHT), XXXXXXX, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, XXXXXXX, LSG(KC_S), XXXXXXX, G(KC_V), XXXXXXX, LCG(KC_EQL), LCG(KC_MINS), XXXXXXX, XXXXXXX, XXXXXXX, A(KC_TAB),
        //-----------------------------------------------------------------------------------------------------------------||
        _______, G(KC_SPC), _______, _______, LCG(KC_TAB), KC_LALT
        //-----------------------------------------------------------------------------------------------------------------||
        ),

    [FNK_NPAD] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        _______, KC_F1, KC_F2, KC_F3, KC_F4, KC_INS, XXXXXXX, KC_NUM, KC_PPLS, KC_P7, KC_P8, KC_P9, KC_P0, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, KC_F5, KC_F6, KC_F7, KC_F8, KC_DEL, XXXXXXX, XXXXXXX, KC_PMNS, KC_P4, KC_P5, KC_P6, KC_PDOT, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, KC_F9, KC_F10, KC_F11, KC_F12, XXXXXXX, KC_PEQL, KC_P1, KC_P2, KC_P3, KC_PSLS, _______,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, _______, _______, _______, _______, _______
        //-----------------------------------------------------------------------------------------------------------------||
        ),

    [CONTROL] = LAYOUT_split_3x6_3_ex2(
        //-----------------------------------------------------------------------------------------------------------------||
        XXXXXXX, RM_TOGG, XXXXXXX, XXXXXXX, XXXXXXX, DB_TOGG, XXXXXXX, XXXXXXX, TG(GAMING), XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
        //-----------------------------------------------------------------------------------------------------------------||
        XXXXXXX, RM_NEXT, RM_HUEU, RM_SATU, RM_VALU, RM_SPDU, XXXXXXX, XXXXXXX, XXXXXXX, KC_BRID, KC_BRIU, XXXXXXX, XXXXXXX, XXXXXXX,
        //-----------------------------------------------------------------------------------------------------------------||
        XXXXXXX, RM_PREV, RM_HUED, RM_SATD, RM_VALD, RM_SPDD, XXXXXXX, KC_WAKE, KC_SLEP, XXXXXXX, XXXXXXX, XXXXXXX,
        //-----------------------------------------------------------------------------------------------------------------||
        _______, _______, _______, _______, _______, _______
        //-----------------------------------------------------------------------------------------------------------------||
        )};

// ================================= State indicator
bool is_a_valid_led(uint8_t led_index, uint8_t led_min, uint8_t led_max) {
    return led_index >= led_min && led_index < led_max && led_index != NO_LED;
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    uint8_t layer     = get_highest_layer(layer_state);
    bool    isSwapped = is_swap_hands_on();
    hsv_t   hsv;

    switch (layer) {
        case NUM_MOUSE:
            hsv = (hsv_t){178, 128, 255};
            break;
        case SIMBOLS:
            hsv = (hsv_t){143, 147, 255};
            break;
        case HYPR:
            hsv = (hsv_t){103, 144, 255};
            break;
        case FNK_NPAD:
            hsv = (hsv_t){26, 187, 255};
            break;
        case CONTROL:
            hsv = (hsv_t){252, 217, 255};
            break;
        case GAMING:
            hsv = (hsv_t){186, 213, 255};
            break;
        default:
            hsv = (hsv_t){252, 217, 255};
            break;
    };

    hsv.v     = rgb_matrix_get_val();
    rgb_t rgb = hsv_to_rgb(hsv);

    // layer
    if (get_highest_layer(layer_state) > 0) {
        uint8_t layer = get_highest_layer(layer_state);

        for (uint8_t row = 0; row < MATRIX_ROWS; ++row) {
            for (uint8_t col = 0; col < MATRIX_COLS; ++col) {
                uint8_t index = g_led_config.matrix_co[row][col];

                if (is_a_valid_led(index, led_min, led_max) && keymap_key_to_keycode(layer, (keypos_t){col, row}) > KC_TRNS) {
                    rgb_matrix_set_color(index, rgb.r, rgb.g, rgb.b);
                }
            }
        }
    }

    // capslock indicator
    if (host_keyboard_led_state().caps_lock) {
        uint8_t index_r = g_led_config.matrix_co[7][4];
        RGB_MATRIX_INDICATOR_SET_COLOR(index_r, rgb.r, rgb.g, rgb.b);
        uint8_t index_l = g_led_config.matrix_co[3][4];
        RGB_MATRIX_INDICATOR_SET_COLOR(index_l, rgb.r, rgb.g, rgb.b);
    }

    if (isSwapped) {
        uint8_t index_r = g_led_config.matrix_co[7][5];
        RGB_MATRIX_INDICATOR_SET_COLOR(index_r, rgb.r, rgb.g, rgb.b);
        uint8_t index_l = g_led_config.matrix_co[3][5];
        RGB_MATRIX_INDICATOR_SET_COLOR(index_l, rgb.r, rgb.g, rgb.b);
    }

    return false;
}
// ================================= Keys overrides
const key_override_t delete_key_override = ko_make_basic(MOD_MASK_ALT, KC_BSPC, KC_DEL);

const key_override_t *key_overrides[] = {
    &delete_key_override,
};

// ================================= Custom process record user
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    static bool alt_as_shift_active = false;
    static bool alt_as_ctrl_active  = false;

#ifdef CONSOLE_ENABLE
    uprintf("KL: kc: 0x%04X, col: %2u, row: %2u, pressed: %u, time: %5u, int: %u, count: %u\n", keycode, record->event.key.col, record->event.key.row, record->event.pressed, record->event.time, record->tap.interrupted, record->tap.count);
#endif
    switch (keycode) {
        case KC_LALT:
            if (record->event.pressed) {
                uint8_t mods = get_mods();

                if ((mods & MOD_BIT(KC_LCTL)) || (mods & MOD_BIT(KC_RCTL))) {
                    alt_as_shift_active = true;
                    register_code(KC_LSFT);
                    return false;
                }

                if ((mods & MOD_BIT(KC_LSFT)) || (mods & MOD_BIT(KC_RSFT))) {
                    alt_as_ctrl_active = true;
                    register_code(KC_LCTL);
                    return false;
                }
            } else {
                if (alt_as_shift_active) {
                    alt_as_shift_active = false;
                    unregister_code(KC_LSFT);
                    return false;
                }
                if (alt_as_ctrl_active) {
                    alt_as_ctrl_active = false;
                    unregister_code(KC_LCTL);
                    return false;
                }
            }
            break;
    }
    return true;
}
// OS_DETECTION
// enum {
//     OS_UNSURE,
//     OS_LINUX,
//     OS_WINDOWS,
//     OS_MACOS,
//     OS_IOS,
// } os_variant_t;

// ================================= Tap dance

/* Return an integer that corresponds to what kind of tap dance should be executed.
 *
 * How to figure out tap dance state: interrupted and pressed.
 *
 * Interrupted: If the state of a dance is "interrupted", that means that another key has been hit
 *  under the tapping term. This is typically indicative that you are trying to "tap" the key.
 *
 * Pressed: Whether or not the key is still being pressed. If this value is true, that means the tapping term
 *  has ended, but the key is still being pressed down. This generally means the key is being "held".
 *
 * One thing that is currently not possible with qmk software in regards to tap dance is to mimic the "permissive hold"
 *  feature. In general, advanced tap dances do not work well if they are used with commonly typed letters.
 *  For example "A". Tap dances are best used on non-letter keys that are not hit while typing letters.
 *
 * Good places to put an advanced tap dance:
 *  z,q,x,j,k,v,b, any function key, home/end, comma, semi-colon
 *
 * Criteria for "good placement" of a tap dance key:
 *  Not a key that is hit frequently in a sentence
 *  Not a key that is used frequently to double tap, for example 'tab' is often double tapped in a terminal, or
 *    in a web form. So 'tab' would be a poor choice for a tap dance.
 *  Letters used in common words as a double. For example 'p' in 'pepper'. If a tap dance function existed on the
 *    letter 'p', the word 'pepper' would be quite frustrating to type.
 *
 * For the third point, there does exist the 'TD_DOUBLE_SINGLE_TAP', however this is not fully tested
 *
 */
td_state_t cur_dance(tap_dance_state_t *state) {
    if (state->count == 1) {
        if (!state->pressed) return TD_SINGLE_TAP;
        // Key has not been interrupted, but the key is still held. Means you want to send a 'HOLD'.
        else
            return TD_SINGLE_HOLD;
    } else if (state->count == 2) {
        // TD_DOUBLE_SINGLE_TAP is to distinguish between typing "pepper", and actually wanting a double tap
        // action when hitting 'pp'. Suggested use case for this return value is when you want to send two
        // keystrokes of the key, and not the 'double tap' action/macro.
        if (state->interrupted)
            return TD_DOUBLE_SINGLE_TAP;
        else if (state->pressed)
            return TD_DOUBLE_HOLD;
        else
            return TD_DOUBLE_TAP;
    }

    // Assumes no one is trying to type the same letter three times (at least not quickly).
    // If your tap dance key is 'KC_W', and you want to type "www." quickly - then you will need to add
    // an exception here to return a 'TD_TRIPLE_SINGLE_TAP', and define that enum just like 'TD_DOUBLE_SINGLE_TAP'
    if (state->count == 3) {
        if (!state->pressed)
            return TD_TRIPLE_TAP;
        else
            return TD_TRIPLE_HOLD;
    } else
        return TD_UNKNOWN;
}

static gui_td_t gui_td_left  = {.state = TD_NONE, .triple_hold_layer = SIMBOLS};
static gui_td_t gui_td_right = {.state = TD_NONE, .triple_hold_layer = NUM_MOUSE};

// Tapdance send key
void gui_finished(tap_dance_state_t *state, void *user_data) {
    gui_td_t *td = (gui_td_t *)user_data;
    td->state    = cur_dance(state);

    switch (td->state) {
        case TD_SINGLE_TAP:
            switch (detected_host_os()) {
                case OS_WINDOWS:
                    tap_code16(A(KC_SPACE));
                    break;
                default:
                    tap_code(KC_LGUI);
                    break;
            }
            break;
        case TD_SINGLE_HOLD:
            switch (detected_host_os()) {
                case OS_WINDOWS:
                    debug("Enable WIN");
                    layer_on(WIN);
                    break;
                default:
                    debug("Enable HYPR");
                    layer_on(HYPR);
                    break;
            }
            break;
        case TD_DOUBLE_TAP:
            swap_hands_toggle();
            break;
        case TD_DOUBLE_HOLD:
            register_mods(MOD_LGUI);
            break;
        case TD_TRIPLE_HOLD:
            layer_on(td->triple_hold_layer);
            break;
        default:
            break;
    }
}

// Tapdance reset key
void gui_reset(tap_dance_state_t *state, void *user_data) {
    gui_td_t *td = (gui_td_t *)user_data;

    switch (td->state) {
        case TD_SINGLE_TAP:
            break;
        case TD_SINGLE_HOLD:
            switch (detected_host_os()) {
                case OS_WINDOWS:
                    debug("Reset WIN");
                    layer_off(WIN);
                    break;
                default:
                    debug("Reset HYPR");
                    layer_off(HYPR);
                    break;
            }
            break;
        case TD_DOUBLE_TAP:
            break;
        case TD_DOUBLE_HOLD:
            unregister_mods(MOD_LGUI);
            break;
        case TD_TRIPLE_HOLD:
            layer_off(td->triple_hold_layer);
            break;
        default:
            break;
    }
    td->state = TD_NONE;
}

tap_dance_action_t tap_dance_actions[] = {
    [G_MO_L] = {.fn = {NULL, gui_finished, gui_reset, NULL}, .user_data = (void *)&gui_td_left},
    [G_MO_R] = {.fn = {NULL, gui_finished, gui_reset, NULL}, .user_data = (void *)&gui_td_right},
};

// Set a long-ish tapping term for tap-dance keys
uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case TD(G_MO_L) | TD(G_MO_R):
            return TAPPING_TERM - 90;
        case LT(SIMBOLS, KC_ENT):
            return TAPPING_TERM - 90;
        default:
            return TAPPING_TERM;
    }
}

bool get_hold_on_other_key_press(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case LT(SIMBOLS, KC_ENT):
            // Immediately select the hold action when another key is pressed.
            return true;
        default:
            // Do not select the hold action when another key is pressed.
            return false;
    }
}
