#ifndef RG26C_VIEWS_RG_VIEWS_H
#define RG26C_VIEWS_RG_VIEWS_H

#include "ui/products/rg26c/views/frame_bar_view.h"
#include "ui/products/rg26c/views/menu_view.h"
#include "ui/products/rg26c/views/osd_view.h"
#include "ui/products/rg26c/views/playback_view.h"
#include "ui/products/rg26c/views/self_test_view.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    rg_frame_bar_view_t frame_bar;
    rg_osd_view_t       osd;
    rg_self_test_view_t self_test;
    rg_menu_view_t      menu;
    rg_playback_view_t  playback;
} rg_views_t;

void rg_views_init(rg_views_t * views, rg_state_t * st);
void rg_views_deinit(rg_views_t * views);
void rg_views_relocalize(rg_views_t * views, const rg_state_t * st);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_VIEWS_RG_VIEWS_H */
