/*
 * zk1756 应用状态初始化与纯函数工具（对应 state/zk_state.h）。
 * 只提供默认值装配和磁偏角/分划板模型的数据换算，不含 IPC 与 LVGL 逻辑；
 * IPC 桥收到真实配置后会覆盖这里的出厂默认值。
 */
#include "ui/products/zk1756/state/zk_state.h"
#include "ui/kit/clock_timer.h"

#include <string.h>

/* 自检页展示项在协议 7 项中的下标：红外/存储卡/WIFI/测距/罗盘 */
const uint8_t zk_self_test_visible_idx[ZK_SELF_TEST_VISIBLE_ITEMS] = { 1U, 2U, 3U, 4U, 5U };

/*
 * 角度 -> 六位逐位编辑表示（符号 + 百十个位 + 两位小数）。
 * update_committed=true 表示这是“已生效值”（初始化/保存成功），同时更新
 * committed_deg 基准；false 仅刷新编辑草稿位，供 ESC 还原用。
 */
void zk_declination_from_deg(zk_declination_state_t * dec, float deg, bool update_committed)
{
    if(dec == NULL) return;
    if(update_committed) dec->committed_deg = deg;
    dec->editing_deg = deg;

    float abs_v = deg < 0.0f ? -deg : deg;
    dec->sign = (deg < 0.0f) ? '-' : '+';
    dec->hundreds = ((int)(abs_v / 100.0f)) % 10;
    dec->tens = ((int)(abs_v / 10.0f)) % 10;
    dec->ones = ((int)abs_v) % 10;
    /* +0.0001f：补偿 float 乘 10/100 的截断误差，避免 0.29 被拆成 0.28 */
    dec->tenths = ((int)(abs_v * 10.0f + 0.0001f)) % 10;
    dec->hundredths = ((int)(abs_v * 100.0f + 0.0001f)) % 10;
}

/* 六位逐位表示 -> 角度；数值为 0 时统一返回 +0，避免 "-0.00" 显示 */
float zk_declination_to_deg(const zk_declination_state_t * dec)
{
    if(dec == NULL) return 0.0f;
    float mag = (float)(dec->hundreds * 100 + dec->tens * 10 + dec->ones) +
                (float)(dec->tenths * 10 + dec->hundredths) / 100.0f;
    if(mag == 0.0f) return 0.0f;
    return (dec->sign == '-') ? -mag : mag;
}

/* 出厂默认值装配：在 IPC 用户配置响应到达前，界面按这里的兜底值显示 */
void zk_state_init(zk_state_t * st, const ui_app_args_t * args)
{
    if(st == NULL) return;
    memset(st, 0, sizeof(*st));
    if(args != NULL) st->args = *args;

    if(!ui_clock_now(&st->now)) {
        st->now.year = 2026;
        st->now.month = 1;
        st->now.day = 1;
    }

    st->brightness = 4;
    st->contrast = 4;
    st->sharpness = 4;
    st->pseudo_color = 0U;
    st->pseudo_color_count = ZK_PSEUDO_COLOR_MAX;
    st->ir_scenario = 0U;
    st->ir_scenario_count = ZK_IMAGE_SCENE_MAX;
    st->tilt_on = true;
    st->compass_on = true;
    st->status_bar_on = true;
    st->osd_all_on = true;
    st->osd_datetime_on = true;
    st->zoom_value = 1.0f;
    st->zoom_precision = 0U;

    st->standby_on = false;
    st->standby_min = 5;
    st->distance_unit = 0U;

    st->bad_pixel_min = 0U;
    st->bad_pixel_threshold = 0U;
    st->bad_pixel_max = 100U;

    zk_declination_from_deg(&st->declination, 0.0f, true);

    /* 分划板默认模型：gun_count=1, style_count=1, color_count=1, 20 把枪各默认 100M */
    st->reticle.gun_count = 1U;
    st->reticle.style_count = 1U;
    st->reticle.color_count = 1U;
    /* 0xFF 是 pending_*_op 的“无在途操作”哨兵值（0/1/2/3 为合法操作码） */
    st->reticle.pending_mark_op = 0xFFU;
    st->reticle.pending_dist_op = 0xFFU;
    for(uint8_t g = 0; g < ZK_RETICLE_GUN_COUNT; g++) {
        zk_reticle_gun_t * gun = &st->reticle.guns[g];
        gun->style = 1U;
        gun->color = 1U;
        gun->default_idx = 0U;
        gun->count = 1U;
        gun->items[0].tag_idx = 0U;
        gun->items[0].dist = 100U;
    }

    /* 回放分页行数随视图形态而定：表格视图 10 行/页，缩略图网格 12 项/页 */
    uint32_t pb_rows = (st->args.playback_view == UI_PLAYBACK_VIEW_TABLE) ? 10U : 12U;
    ui_media_state_init(&st->playback, pb_rows);
}

zk_reticle_gun_t * zk_reticle_cur_gun(zk_reticle_state_t * r)
{
    if(r == NULL) return NULL;
    uint8_t idx = r->cur_gun < ZK_RETICLE_GUN_COUNT ? r->cur_gun : 0U;
    return &r->guns[idx];
}

const zk_reticle_gun_t * zk_reticle_cur_gun_const(const zk_reticle_state_t * r)
{
    if(r == NULL) return NULL;
    uint8_t idx = r->cur_gun < ZK_RETICLE_GUN_COUNT ? r->cur_gun : 0U;
    return &r->guns[idx];
}

zk_reticle_dist_t * zk_reticle_find_dist(zk_reticle_gun_t * gun, uint8_t tag_idx)
{
    if(gun == NULL) return NULL;
    for(uint8_t i = 0; i < gun->count && i < ZK_RETICLE_MAX_DIST_ITEMS; i++) {
        if(gun->items[i].tag_idx == tag_idx) return &gun->items[i];
    }
    return NULL;
}
