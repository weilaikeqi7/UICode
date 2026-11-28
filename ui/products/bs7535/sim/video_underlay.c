/*
 * video_underlay.c —— BS7535 Figma A01/A02/A05/A18 共用的模拟视频底层。
 *
 * 使用少量 LVGL 对象而不是全屏像素画布，避免 1280x1024 的高频纹理上传。
 * 底层只挂在 lv_layer_bottom()，不参与输入，也不改变真机透明硬件视频层。
 */
#include "ui/products/bs7535/sim/video_underlay.h"
#include "ui/products/bs7535/views/components.h"
#include "ui/products/bs7535/views/layout_metrics.h"

#include "lvgl/lvgl.h"

#include <string.h>

#if defined(_WIN32) || defined(_WIN64)

#define BS_VIDEO_BASE_COLOR       0x141E1BU
#define BS_VIDEO_SKY_COLOR        0x1C2A25U
#define BS_VIDEO_RIDGE_COLOR      0x273A33U
#define BS_VIDEO_CONTRAST_COLOR   0x355247U
#define BS_VIDEO_THERMAL_COLOR    0x3E6154U
#define BS_VIDEO_GROUND_COLOR     0x1A2521U
#define BS_VIDEO_SCAN_COLOR       0x426B5CU
#define BS_VIDEO_TOP_GLOW_COLOR   0x2E4A40U
#define BS_VIDEO_TERRAIN_COLOR    0x294238U

#define BS_VIDEO_RIDGE_OPA        230U /* 90% */
#define BS_VIDEO_CONTRAST_OPA     166U /* 65% */
#define BS_VIDEO_THERMAL_OPA      140U /* 55% */
#define BS_VIDEO_SCAN_OPA         56U  /* 22% */
#define BS_VIDEO_TOP_GLOW_OPA     128U /* 50% */
#define BS_VIDEO_TERRAIN_OPA      115U /* 45% */

#define BS_VIDEO_ANIM_PERIOD_MS   100U

typedef struct {
    lv_obj_t * root;
    lv_obj_t * thermal_glow;
    lv_obj_t * horizon_scan;
    lv_obj_t * top_glow;
} bs_video_underlay_t;

static bs_video_underlay_t s_underlay;
static lv_timer_t * s_anim_timer;
static bool s_animated;
static uint32_t s_anim_tick;

static lv_obj_t * create_rect(lv_obj_t * parent, int32_t x, int32_t y,
                              int32_t w, int32_t h, uint32_t color, lv_opa_t opa)
{
    lv_obj_t * rect = bs_panel_create(parent);
    lv_obj_set_pos(rect, x, y);
    lv_obj_set_size(rect, w, h);
    lv_obj_set_style_bg_color(rect, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(rect, opa, LV_PART_MAIN);
    return rect;
}

static void update_animation_frame(void)
{
    if(s_underlay.root == NULL) return;

    /*
     * 4 秒周期的缓慢三角漂移。周期起点保持在 Figma 基准坐标，
     * 因此确定性 host 模式的第 0 帧不会带一个初始偏移。
     */
    int32_t phase = (int32_t)(s_anim_tick % 40U);
    int32_t offset = phase <= 10 ? phase : (phase <= 30 ? 20 - phase : phase - 40);
    int32_t glow_phase = (int32_t)(s_anim_tick % 20U);
    int32_t glow_offset = glow_phase <= 5 ? glow_phase :
                          (glow_phase <= 15 ? 10 - glow_phase : glow_phase - 20);

    lv_obj_set_pos(s_underlay.thermal_glow, 230 + offset * 2, 480 + glow_offset);
    lv_obj_set_pos(s_underlay.top_glow, 190 + offset, 24);
    int32_t scan_opa = (int32_t)BS_VIDEO_SCAN_OPA + glow_offset;
    lv_obj_set_style_bg_opa(s_underlay.horizon_scan, (lv_opa_t)scan_opa, LV_PART_MAIN);
}

static void animation_timer_cb(lv_timer_t * timer)
{
    (void)timer;
    s_anim_tick++;
    update_animation_frame();
}

static void sync_animation_timer(void)
{
    if(s_underlay.root == NULL) return;

    if(s_animated && s_anim_timer == NULL) {
        s_anim_timer = lv_timer_create(animation_timer_cb, BS_VIDEO_ANIM_PERIOD_MS, NULL);
    } else if(!s_animated && s_anim_timer != NULL) {
        lv_timer_delete(s_anim_timer);
        s_anim_timer = NULL;
    }

    if(!s_animated) {
        s_anim_tick = 0U;
        update_animation_frame();
    }
}

void bs_video_underlay_set_animated(bool animated)
{
    s_animated = animated;
    sync_animation_timer();
}

void bs_video_underlay_init(void)
{
    if(s_underlay.root != NULL) return;

    lv_obj_t * bottom = lv_layer_bottom();
    if(bottom == NULL) return;

    lv_obj_set_style_bg_opa(bottom, LV_OPA_TRANSP, LV_PART_MAIN);
    s_underlay.root = create_rect(bottom, 0, 0, BS_SCREEN_W, BS_SCREEN_H,
                                  BS_VIDEO_BASE_COLOR, LV_OPA_COVER);

    create_rect(s_underlay.root, 0, 0, BS_SCREEN_W, 460,
                BS_VIDEO_SKY_COLOR, LV_OPA_COVER);
    create_rect(s_underlay.root, 0, 420, BS_SCREEN_W, 220,
                BS_VIDEO_RIDGE_COLOR, BS_VIDEO_RIDGE_OPA);
    create_rect(s_underlay.root, 40, 260, 520, 420,
                BS_VIDEO_CONTRAST_COLOR, BS_VIDEO_CONTRAST_OPA);
    s_underlay.thermal_glow = create_rect(s_underlay.root, 230, 480, 820, 190,
                                          BS_VIDEO_THERMAL_COLOR, BS_VIDEO_THERMAL_OPA);
    create_rect(s_underlay.root, 0, 640, BS_SCREEN_W, 384,
                BS_VIDEO_GROUND_COLOR, LV_OPA_COVER);
    s_underlay.horizon_scan = create_rect(s_underlay.root, 0, 512, BS_SCREEN_W, 2,
                                          BS_VIDEO_SCAN_COLOR, BS_VIDEO_SCAN_OPA);
    s_underlay.top_glow = create_rect(s_underlay.root, 190, 24, 900, 80,
                                      BS_VIDEO_TOP_GLOW_COLOR, BS_VIDEO_TOP_GLOW_OPA);
    create_rect(s_underlay.root, 150, 935, 980, 70,
                BS_VIDEO_TERRAIN_COLOR, BS_VIDEO_TERRAIN_OPA);

    s_anim_tick = 0U;
    update_animation_frame();
    sync_animation_timer();
}

void bs_video_underlay_deinit(void)
{
    if(s_anim_timer != NULL) {
        lv_timer_delete(s_anim_timer);
        s_anim_timer = NULL;
    }
    if(s_underlay.root != NULL) {
        lv_obj_delete(s_underlay.root);
    }
    memset(&s_underlay, 0, sizeof(s_underlay));
    s_anim_tick = 0U;
}

#endif /* _WIN32 || _WIN64 */
