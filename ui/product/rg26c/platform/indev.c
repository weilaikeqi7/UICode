/**
 * @file lv_port_indev_templ.c
 *
 */

/*Copy this file as "lv_port_indev.c" and set this value to "1" to enable content*/
#if 1

/*********************
 *      INCLUDES
 *********************/
#include "platform/indev.h"
#include "ui.h"
/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

static void keypad_init(void);
static void keypad_read(lv_indev_t* indev, lv_indev_data_t* data);
static uint32_t keypad_get_key(void);

/**********************
 *  STATIC VARIABLES
 **********************/
lv_indev_t* indev_keypad;
lv_group_t* keypad_group;

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void
lv_port_indev_init(void) {
    /*Initialize your keypad or keyboard if you have*/
    keypad_init();

    keypad_group = lv_group_create();
    /*Register a keypad input device*/
    indev_keypad = lv_indev_create();
    lv_indev_set_type(indev_keypad, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(indev_keypad, keypad_read);
    lv_indev_set_group(indev_keypad, keypad_group);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/
/*------------------
 * Keypad
 * -----------------*/

/*Initialize your keypad*/
static void
keypad_init(void) {
    /*Your code comes here*/
}

/*Will be called by the library to read the mouse*/
static void
keypad_read(lv_indev_t* indev_drv, lv_indev_data_t* data) {
    static uint32_t last_key = 0;

    /*Get whether the a key is pressed and save the pressed key*/
    uint32_t act_key = keypad_get_key();
    if (act_key != 0) {
        data->state = LV_INDEV_STATE_PRESSED;

        /*Translate the keys to LVGL control characters according to your key definitions*/
        switch (act_key) {
            case 1: act_key = LV_KEY_ENTER; break;
            case 2: act_key = LV_KEY_UP; break;
            case 3: act_key = LV_KEY_DOWN; break;
            default: break;
        }

        last_key = act_key;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }

    data->key = last_key;
}

/*Get the currently being pressed key.  0 if no key is pressed*/
static uint32_t
keypad_get_key(void) {
    /*Your code comes here*/

    for (uint8_t i = 0; i < 3; i++) {
        if (g_my_keypad_btn_points[i]) {
            g_my_keypad_btn_points[i] = 0;
            return i + 1;
        }
    }

    return 0;
}

#else /*Enable this file at the top*/

/*This dummy typedef exists purely to silence -Wpedantic.*/
typedef int keep_pedantic_happy;
#endif

/* ------------------------------------------------------------------ *
 * Simulator key injection: the desktop build has no real keypad, so the on-screen
 * buttons call in here to synthesise the same key events the driver would report.
 * ------------------------------------------------------------------ */

void
lv_port_indev_deinit(void) {
    if (indev_keypad != NULL) {
        lv_indev_set_group(indev_keypad, NULL);
        lv_indev_delete(indev_keypad);
        indev_keypad = NULL;
    }
    if (keypad_group != NULL) {
        lv_group_delete(keypad_group);
        keypad_group = NULL;
    }
    for (uint8_t i = 0; i < 3; i++) {
        g_my_keypad_btn_points[i] = 0;
    }
}

/* Key index mapping used by the simulator: 0=ENTER 1=UP 2=DOWN. */
void
lv_port_indev_simulate_key(uint8_t key_index) {
    if (key_index >= 3) {
        return;
    }
    g_my_keypad_btn_points[key_index] = 1U;

    /* Feed the synthetic key into the registered indev and swallow the return value. */
    if (indev_keypad != NULL) {
        lv_timer_t* read_timer = lv_indev_get_read_timer(indev_keypad);
        if (read_timer != NULL) {
            lv_timer_ready(read_timer);
        }
    }
}