#ifndef LANGUAGE_MANAGER_TEST_APP_STATE_H
#define LANGUAGE_MANAGER_TEST_APP_STATE_H

#define APP_ITEM_MAX_LABELS 16

typedef struct {
    const char * labels[APP_ITEM_MAX_LABELS];
    int count;
    int index;
} app_item_t;

typedef struct {
    struct { app_item_t language_item; } ui;
    struct { char translate[256]; } resources;
} test_app_state_t;

extern test_app_state_t g_app;

#endif
