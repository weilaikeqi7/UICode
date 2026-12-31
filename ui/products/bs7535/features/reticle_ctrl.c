/*
 * reticle_ctrl.c —— BS7535 方案A 分划板 (A03 / A11 / A12) 与 4 位距离编辑器实现。
 */
#include "ui/products/bs7535/features/reticle_ctrl.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/i18n.h"
#include "ui/products/bs7535/features/menu_nav.h"
#include "ui/products/bs7535/features/menu_schema.h"

#include <string.h>

/* 进分划页等待 5.1.6 查询响应（与 ZK1756 open_reticle_feature 一致）：
 * s_wait_open 表示查询已发、页面未打开；响应成功后置 s_open_confirmed
 * 并重新走 bs_menu_nav_open_page 打开页面。无超时：主控不回包则一直等待，
 * ESC 返回时由 bs_reticle_cancel_open 清除，下次进入重新查询。 */
static bool s_wait_open;
static bool s_open_confirmed;
/* 进距离页（三级）同样等 5.1.8 查询响应（与 ZK1756 三级一致） */
static bool s_wait_dist_open;

bool bs_reticle_begin_open(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return true;
    if(s_open_confirmed) {
        s_open_confirmed = false;
        return true;
    }
    if(!s_wait_open) {
        s_wait_open = true;
        ctx->state.reticle.pending_mark_op = 0U;
        UiRequestWeaponMarkConfigOperate req = {
            0U, (ROE_U8)(ctx->state.reticle.cur_gun + 1U), 0U
        };
        (void)ui_ipc_send_weapon_mark_config_operate(&req);
    }
    return false;
}

void bs_reticle_cancel_open(void)
{
    s_wait_open = false;
    s_open_confirmed = false;
    s_wait_dist_open = false;
}

static void reticle_ensure_gun_known(bs_reticle_state_t * r, uint8_t gidx)
{
    if(r == NULL || !r->baseline.valid || gidx >= BS_RETICLE_GUN_COUNT) return;
    uint32_t bit = (uint32_t)(1UL << gidx);
    if((r->baseline.gun_known_mask & bit) == 0U) {
        r->baseline.guns[gidx].style = r->guns[gidx].style;
        r->baseline.guns[gidx].color = r->guns[gidx].color;
        r->baseline.gun_known_mask |= bit;
    }
}

static void reticle_ensure_gun_dist_known(bs_reticle_state_t * r, uint8_t gidx)
{
    if(r == NULL || !r->baseline.valid || gidx >= BS_RETICLE_GUN_COUNT) return;
    uint32_t bit = (uint32_t)(1UL << gidx);
    if((r->baseline.gun_dist_known_mask & bit) == 0U) {
        r->baseline.guns[gidx].default_idx = r->guns[gidx].default_idx;
        r->baseline.guns[gidx].count = r->guns[gidx].count;
        memcpy(r->baseline.guns[gidx].items, r->guns[gidx].items, sizeof(r->guns[gidx].items));
        r->baseline.gun_dist_known_mask |= bit;
    }
}

void bs_reticle_enter_session(bs_reticle_state_t * r)
{
    if(r == NULL) return;
    bs_reticle_baseline_t * b = &r->baseline;
    memset(b, 0, sizeof(*b));
    b->valid = true;
    b->visible = r->visible;
    b->rotate = r->rotate;
    b->luma_adaptive = r->luma_adaptive;
    b->manual_luma = r->manual_luma;
    b->ballistic = r->ballistic;
    b->cur_gun = r->cur_gun;
    /* 只快照当前枪：其余枪数据在切枪后才由主控推送，须在首次访问时惰性建基线（见 reticle_ensure_gun_*），
     * 进入会话时一次性快照全部枪会把尚未下发的默认值当成基线，导致脏检测误判。 */
    if(r->cur_gun < BS_RETICLE_GUN_COUNT) {
        b->guns[r->cur_gun] = r->guns[r->cur_gun];
        b->gun_known_mask = (uint32_t)(1UL << r->cur_gun);
    }
    r->dirty = false;
}

void bs_reticle_clear_session(bs_reticle_state_t * r)
{
    if(r == NULL) return;
    r->dirty = false;
    r->baseline.valid = false;
    r->baseline.calib_dirty = false;
}

static void reticle_sync_baseline_after_save(bs_reticle_state_t * r)
{
    if(r == NULL) return;
    uint32_t prev_dist_known = r->baseline.valid ? r->baseline.gun_dist_known_mask : 0U;
    bs_reticle_enter_session(r);
    if(r->cur_gun < BS_RETICLE_GUN_COUNT && (prev_dist_known & (uint32_t)(1UL << r->cur_gun)) != 0U) {
        r->baseline.gun_dist_known_mask = (uint32_t)(1UL << r->cur_gun);
    }
}

void bs_reticle_recompute_dirty(bs_reticle_state_t * r)
{
    if(r == NULL) return;
    const bs_reticle_baseline_t * b = &r->baseline;
    if(!b->valid) {
        r->dirty = false;
        return;
    }
    if(b->calib_dirty ||
       r->visible != b->visible ||
       r->rotate != b->rotate ||
       r->luma_adaptive != b->luma_adaptive ||
       r->manual_luma != b->manual_luma ||
       r->ballistic != b->ballistic ||
       r->cur_gun != b->cur_gun) {
        r->dirty = true;
        return;
    }
    for(uint8_t g = 0U; g < BS_RETICLE_GUN_COUNT; g++) {
        uint32_t bit = (uint32_t)(1UL << g);
        if((b->gun_known_mask & bit) != 0U) {
            if(r->guns[g].style != b->guns[g].style ||
               r->guns[g].color != b->guns[g].color) {
                r->dirty = true;
                return;
            }
        }
        if((b->gun_dist_known_mask & bit) != 0U) {
            if(r->guns[g].default_idx != b->guns[g].default_idx ||
               r->guns[g].count != b->guns[g].count) {
                r->dirty = true;
                return;
            }
            for(uint8_t i = 0U; i < r->guns[g].count && i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
                if(r->guns[g].items[i].dist != b->guns[g].items[i].dist) {
                    r->dirty = true;
                    return;
                }
            }
        }
    }
    r->dirty = false;
}

static void send_common_reticle(const bs_reticle_state_t * r)
{
    UiRequestSetReticleCommonConfig req;
    req.saveFlag = 0U;
    req.showReticle = r->visible ? 1 : 0;
    req.rotateReticle = r->rotate ? 1 : 0;
    req.brightnessBall = r->luma_adaptive ? 1 : 0;
    req.ballisticSolve = r->ballistic ? 1 : 0;
    (void)ui_ipc_send_set_reticle_common_config(&req);
}

static void open_dist_editor(bs_app_ctx_t * ctx, bool is_modify, uint16_t init_dist)
{
    if(ctx == NULL) return;
    if(init_dist > 9999U) init_dist = 9999U;
    ctx->dist_editor_open = true;
    ctx->dist_editor_is_modify = is_modify;
    ctx->dist_editor_initial = init_dist;
    ctx->dist_active_digit = 0U;
    ctx->dist_digits[0] = (int)((init_dist / 1000U) % 10U);
    ctx->dist_digits[1] = (int)((init_dist / 100U) % 10U);
    ctx->dist_digits[2] = (int)((init_dist / 10U) % 10U);
    ctx->dist_digits[3] = (int)(init_dist % 10U);
    bs_menu_nav_focus_aux(ctx, BS_AUX_DIST_EDITOR);
}

static void on_dist_editor_key(lv_event_t * e)
{
    bs_app_ctx_t * ctx = (bs_app_ctx_t *)lv_event_get_user_data(e);
    if(ctx == NULL || lv_event_get_code(e) != LV_EVENT_KEY) return;
    if(!ctx->dist_editor_open || ctx->state.aux_card != BS_AUX_DIST_EDITOR) return;

    uint32_t key = lv_event_get_key(e);
    if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        int delta = (key == LV_KEY_UP) ? +1 : -1;
        uint8_t d = ctx->dist_active_digit;
        if(d < 4U) {
            ctx->dist_digits[d] = bs_state_step_int(ctx->dist_digits[d], delta, 0, 9, true);
        }
        bs_sync_ui(ctx);
    } else if(key == LV_KEY_ENTER) {
        if(ctx->dist_active_digit < 3U) {
            ctx->dist_active_digit++;
            bs_sync_ui(ctx);
        } else {
            uint16_t val = (uint16_t)(ctx->dist_digits[0] * 1000 +
                                      ctx->dist_digits[1] * 100 +
                                      ctx->dist_digits[2] * 10 +
                                      ctx->dist_digits[3]);
            ctx->dist_editor_open = false;
            ctx->state.aux_card = BS_AUX_NONE;

            bs_reticle_state_t * r = &ctx->state.reticle;
            uint8_t op = ctx->dist_editor_is_modify ? 3U : 1U;
            uint8_t didx = ctx->dist_editor_is_modify ? (uint8_t)(r->active_dist_tag + 1U) : 0U;
            r->pending_dist_op = op;
            UiRequestWeaponOperateShootDistance req = {
                0U, (ROE_U8)(r->cur_gun + 1U), didx, val, op, 0U
            };
            (void)ui_ipc_send_weapon_operate_shoot_distance(&req);
            bs_menu_nav_refresh(ctx);
        }
    } else if(key == LV_KEY_ESC) {
        uint16_t val = (uint16_t)(ctx->dist_digits[0] * 1000 +
                                  ctx->dist_digits[1] * 100 +
                                  ctx->dist_digits[2] * 10 +
                                  ctx->dist_digits[3]);
        if(val == ctx->dist_editor_initial) {
            ctx->dist_editor_open = false;
            ctx->state.aux_card = BS_AUX_NONE;
            bs_menu_nav_refresh(ctx);
        } else {
            bs_open_modal(ctx, BS_MODAL_DIST_EDITOR_DISCARD, "dlgDistDirty",
                          "discard", "continue", false);
        }
    }
}

static bool exec_reticle_l2(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta, bool entering_lock)
{
    bs_reticle_state_t * r = &ctx->state.reticle;
    bs_reticle_gun_t * gun = bs_reticle_cur_gun(r);
    if(gun == NULL) return false;

    if(cmd_id == 0U && !is_step) {
        r->visible = !r->visible;
        bs_reticle_recompute_dirty(r);
        send_common_reticle(r);
        return true;
    } else if(cmd_id == 1U && !is_step) {
        r->rotate = !r->rotate;
        bs_reticle_recompute_dirty(r);
        send_common_reticle(r);
        return true;
    } else if(cmd_id == 2U && is_step) {
        uint8_t max_g = (r->gun_count > 0U && r->gun_count <= BS_RETICLE_GUN_COUNT) ? r->gun_count : 1U;
        r->cur_gun = (uint8_t)bs_state_step_int((int)r->cur_gun, delta, 0, (int)max_g - 1, true);
        bs_reticle_recompute_dirty(r);
        r->pending_mark_op = 1U;
        UiRequestWeaponMarkConfigOperate req = { 0U, (ROE_U8)(r->cur_gun + 1U), 1U };
        (void)ui_ipc_send_weapon_mark_config_operate(&req);
        return true;
    } else if(cmd_id == 3U && is_step) {
        uint8_t max_s = (r->style_count > 0U) ? r->style_count : 1U;
        reticle_ensure_gun_known(r, r->cur_gun);
        if(r->baseline.valid && r->cur_gun < BS_RETICLE_GUN_COUNT) {
            r->baseline.gun_edited_mask |= (uint32_t)(1UL << r->cur_gun);
        }
        gun->style = (uint8_t)bs_state_step_int((int)gun->style, delta, 1, (int)max_s, true);
        bs_reticle_recompute_dirty(r);
        UiRequestWeaponSetReticleStyle req = { 0U, (ROE_U8)(r->cur_gun + 1U), gun->style };
        (void)ui_ipc_send_weapon_set_reticle_style(&req);
        return true;
    } else if(cmd_id == 4U && is_step) {
        uint8_t max_c = (r->color_count > 0U) ? r->color_count : 1U;
        reticle_ensure_gun_known(r, r->cur_gun);
        if(r->baseline.valid && r->cur_gun < BS_RETICLE_GUN_COUNT) {
            r->baseline.gun_edited_mask |= (uint32_t)(1UL << r->cur_gun);
        }
        gun->color = (uint8_t)bs_state_step_int((int)gun->color, delta, 1, (int)max_c, true);
        bs_reticle_recompute_dirty(r);
        UiRequestWeaponSetReticleColor req = { 0U, (ROE_U8)(r->cur_gun + 1U), gun->color };
        (void)ui_ipc_send_weapon_set_reticle_color(&req);
        return true;
    } else if(cmd_id == 5U && !is_step) {
        r->luma_adaptive = !r->luma_adaptive;
        bs_reticle_recompute_dirty(r);
        send_common_reticle(r);
        return true;
    } else if(cmd_id == 6U && is_step) {
        r->manual_luma = (uint8_t)bs_state_step_int((int)r->manual_luma, delta, 0, 10, false);
        bs_reticle_recompute_dirty(r);
        UiRequestWeaponSetReticleBrightness req = { (uint8_t)(r->manual_luma * 10U) };
        (void)ui_ipc_send_weapon_set_reticle_brightness(&req);
        return true;
    } else if(cmd_id == 7U && !is_step) {
        r->ballistic = !r->ballistic;
        bs_reticle_recompute_dirty(r);
        send_common_reticle(r);
        return true;
    } else if(cmd_id == 8U && !is_step) {
        /* 与 ZK1756 三级一致：先发 5.1.8 查询，响应到达才打开距离页 */
        if(s_wait_dist_open) return true;
        s_wait_dist_open = true;
        r->dist_stage2_actions = false;
        r->dist_list_focus = 0U;
        r->pending_dist_op = 0U;
        r->wait_l3_after_query = true;
        UiRequestWeaponOperateShootDistance req = { 0U, (ROE_U8)(r->cur_gun + 1U), 0U, 0U, 0U, 0U };
        (void)ui_ipc_send_weapon_operate_shoot_distance(&req);
        return true;
    } else if(cmd_id == 9U && !is_step) {
        bs_open_modal(ctx, BS_MODAL_RETICLE_RESET_WEAPON, "dlgRetReset", "reset", "cancel", true);
        return true;
    } else if(cmd_id == 10U && !is_step) {
        r->save_pending = 0U;
        (void)ui_ipc_send_weapon_save_config();
        return true;
    }
    (void)entering_lock;
    return true;
}

static bool exec_reticle_dist(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step)
{
    if(is_step) return false;
    bs_reticle_state_t * r = &ctx->state.reticle;
    bs_reticle_gun_t * gun = bs_reticle_cur_gun(r);
    if(gun == NULL) return false;

    if(cmd_id >= 100U) {
        r->active_dist_tag = (uint8_t)(cmd_id - 100U);
        r->dist_list_focus = ctx->state.focus_row;
        r->dist_stage2_actions = true;
        ctx->state.focus_row = 0U;
        return true;
    }
    if(cmd_id == 1U) {
        open_dist_editor(ctx, false, 100U);
        return true;
    }
    if(cmd_id == 10U) {
        UiRequestWeaponSetDefaultShootDistance req = {
            0U, (ROE_U8)(r->cur_gun + 1U), (ROE_U8)(r->active_dist_tag + 1U)
        };
        reticle_ensure_gun_dist_known(r, r->cur_gun);
        if(r->baseline.valid && r->cur_gun < BS_RETICLE_GUN_COUNT) {
            r->baseline.gun_edited_mask |= (uint32_t)(1UL << r->cur_gun);
        }
        gun->default_idx = r->active_dist_tag;
        bs_reticle_recompute_dirty(r);
        (void)ui_ipc_send_weapon_set_default_shoot_distance(&req);
        return true;
    }
    if(cmd_id == 11U) {
        UiRequestWeaponSetShootPosition req = {
            0U, (ROE_U8)(r->cur_gun + 1U), (ROE_U8)(r->active_dist_tag + 1U), 0
        };
        (void)ui_ipc_send_weapon_set_shoot_position(&req);
        bs_menu_nav_open_page(ctx, BS_PAGE_RETICLE_CALIB);
        return true;
    }
    if(cmd_id == 12U) {
        bs_reticle_dist_t * d = bs_reticle_find_dist(gun, r->active_dist_tag);
        open_dist_editor(ctx, true, d != NULL ? d->dist : 100U);
        return true;
    }
    if(cmd_id == 13U) {
        bs_open_modal(ctx, BS_MODAL_RETICLE_DEL_DIST, "dlgRetDelDist", "delete", "cancel", true);
        return true;
    }
    return false;
}

static bool exec_reticle_calib(bs_app_ctx_t * ctx, uint16_t cmd_id, bool is_step, int delta)
{
    bs_reticle_state_t * r = &ctx->state.reticle;
    uint8_t w = (uint8_t)(r->cur_gun + 1U);
    uint8_t d = (uint8_t)(r->active_dist_tag + 1U);

    if(cmd_id == 0U && is_step) {
        UiRequestWeaponSetShootPosition req = { 0U, w, d, (delta > 0) ? 4 : 3 };
        r->baseline.calib_dirty = true;
        bs_reticle_recompute_dirty(r);
        (void)ui_ipc_send_weapon_set_shoot_position(&req);
        return true;
    }
    if(cmd_id == 1U && is_step) {
        UiRequestWeaponSetShootPosition req = { 0U, w, d, (delta > 0) ? 1 : 2 };
        r->baseline.calib_dirty = true;
        bs_reticle_recompute_dirty(r);
        (void)ui_ipc_send_weapon_set_shoot_position(&req);
        return true;
    }
    if(cmd_id == 2U && is_step) {
        UiRequestAdjustVideoZoom req = { (delta > 0) ? 1U : 0U };
        (void)ui_ipc_send_video_zoom(&req);
        return true;
    }
    if(cmd_id == 3U && !is_step) {
        ctx->state.freeze_on = !ctx->state.freeze_on;
        UiRequestFreezeVideoInput req = { ctx->state.freeze_on ? 1U : 0U };
        (void)ui_ipc_send_freeze_video_input(&req);
        return true;
    }
    if(cmd_id == 4U && !is_step) {
        r->save_pending = 2U;
        bs_open_modal(ctx, BS_MODAL_RETICLE_ZERO_ACTION, "dlgRetSaveCalib", "save", "cancel", false);
        return true;
    }
    if(cmd_id == 5U && !is_step) {
        UiRequestWeaponSetShootZero req = { 0U, w, d, 0U };
        r->baseline.calib_dirty = true;
        bs_reticle_recompute_dirty(r);
        (void)ui_ipc_send_weapon_set_shoot_zero(&req);
        return true;
    }
    if(cmd_id == 6U && !is_step) {
        UiRequestWeaponSetShootZero req = { 0U, w, d, 1U };
        r->baseline.calib_dirty = true;
        bs_reticle_recompute_dirty(r);
        (void)ui_ipc_send_weapon_set_shoot_zero(&req);
        return true;
    }
    return false;
}

bool bs_reticle_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                     bool is_step, int delta, bool is_lock_enter)
{
    if(ctx == NULL) return false;
    if(page == BS_PAGE_RETICLE_L2) return exec_reticle_l2(ctx, cmd_id, is_step, delta, is_lock_enter);
    if(page == BS_PAGE_RETICLE_DIST) return exec_reticle_dist(ctx, cmd_id, is_step);
    if(page == BS_PAGE_RETICLE_CALIB) return exec_reticle_calib(ctx, cmd_id, is_step, delta);
    return false;
}

void bs_reticle_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    lv_obj_add_event_cb(ctx->views.aux_cards.dist_card, on_dist_editor_key, LV_EVENT_KEY, ctx);
}

void bs_reticle_on_notify_overall(bs_app_ctx_t * ctx, const UiNotificationReticleOverallInfo * info)
{
    if(ctx == NULL || info == NULL) return;
    bs_reticle_state_t * r = &ctx->state.reticle;
    r->gun_count = (info->weaponTypeCount <= BS_RETICLE_GUN_COUNT) ? info->weaponTypeCount : BS_RETICLE_GUN_COUNT;
    r->style_count = info->reticleTypeCount;
    r->color_count = info->colorCount;
    r->visible = (info->displaySwitch != 0U);
    r->rotate = (info->rotateSwitch != 0U);
    r->luma_adaptive = (info->lumaAdaptiveAdjustSwitch != 0U);
    r->ballistic = (info->ballisticSwitch != 0U);
    if(info->currentWeaponIndex > 0U && info->currentWeaponIndex <= BS_RETICLE_GUN_COUNT) {
        r->cur_gun = (uint8_t)(info->currentWeaponIndex - 1U);
    }
    if(r->baseline.valid && !r->dirty &&
       ctx->state.page != BS_PAGE_RETICLE_L2 &&
       ctx->state.page != BS_PAGE_RETICLE_DIST &&
       ctx->state.page != BS_PAGE_RETICLE_CALIB) {
        bs_reticle_clear_session(r);
    }
    bs_sync_ui(ctx);
}

ROE_S32 bs_reticle_on_rsp_common_config(const UiResponseSetReticleCommonConfig * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastFailed"), true);
        return ROE_FAILURE;
    }
    bs_reticle_state_t * r = &ctx->state.reticle;
    r->visible = (res->currentShowReticle != 0U);
    r->rotate = (res->currentRotateReticle != 0U);
    r->luma_adaptive = (res->currentBrightnessBall != 0U);
    r->ballistic = (res->currentBallisticSolve != 0U);
    bs_reticle_recompute_dirty(r);
    bs_menu_nav_refresh(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_style(const UiResponseWeaponSetReticleStyle * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) return ROE_FAILURE;
    if(res->weaponIndex > 0U && res->weaponIndex <= BS_RETICLE_GUN_COUNT) {
        ctx->state.reticle.guns[res->weaponIndex - 1U].style = res->reticleTypeIndex;
    }
    bs_reticle_recompute_dirty(&ctx->state.reticle);
    bs_menu_nav_refresh(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_color(const UiResponseWeaponSetReticleColor * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) return ROE_FAILURE;
    if(res->weaponIndex > 0U && res->weaponIndex <= BS_RETICLE_GUN_COUNT) {
        ctx->state.reticle.guns[res->weaponIndex - 1U].color = res->reticleColorIndex;
    }
    bs_reticle_recompute_dirty(&ctx->state.reticle);
    bs_menu_nav_refresh(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_brightness(const UiResponseWeaponSetReticleBrightness * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    return (res->result == 0U) ? ROE_SUCCESS : ROE_FAILURE;
}

ROE_S32 bs_reticle_on_rsp_save_config(const UiResponseWeaponSaveConfig * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0U) {
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastFailed"), true);
        return ROE_FAILURE;
    }
    reticle_sync_baseline_after_save(&ctx->state.reticle);
    bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
    if(ctx->state.reticle.save_pending == 1U || ctx->state.reticle.save_pending == 3U) {
        ctx->state.reticle.save_pending = 0U;
        bs_menu_nav_go_back(ctx);
    } else {
        bs_menu_nav_refresh(ctx);
    }
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_mark_config_operate(const UiResponseWeaponMarkConfigOperate * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    bs_reticle_state_t * r = &ctx->state.reticle;
    uint8_t op = r->pending_mark_op;
    r->pending_mark_op = 0xFFU;
    if(res->result != 0U) return ROE_FAILURE;

    uint8_t gidx = (res->weaponIndex > 0U && res->weaponIndex <= BS_RETICLE_GUN_COUNT)
                   ? (uint8_t)(res->weaponIndex - 1U) : r->cur_gun;
    r->cur_gun = gidx;
    if(res->defaultWeaponIndex > 0U && res->defaultWeaponIndex <= BS_RETICLE_GUN_COUNT) {
        r->default_gun = (uint8_t)(res->defaultWeaponIndex - 1U);
    }
    bs_reticle_gun_t * gun = &r->guns[gidx];
    gun->style = res->reticleTypeIndex;
    gun->color = res->reticleColorIndex;
    gun->default_idx = (res->defaultDistanceIndex > 0U) ? (uint8_t)(res->defaultDistanceIndex - 1U) : 0U;
    gun->count = (res->shootDistanceCount <= BS_RETICLE_MAX_DIST_ITEMS)
                 ? res->shootDistanceCount : BS_RETICLE_MAX_DIST_ITEMS;
    for(uint8_t i = 0; i < gun->count; i++) {
        gun->items[i].tag_idx = i;
        gun->items[i].dist = res->shootDistances[i];
    }
    if(op == 2U) {
        reticle_sync_baseline_after_save(r);
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
    } else {
        if(r->baseline.valid && gidx < BS_RETICLE_GUN_COUNT &&
           (r->baseline.gun_edited_mask & (uint32_t)(1UL << gidx)) == 0U) {
            r->baseline.guns[gidx] = r->guns[gidx];
            r->baseline.gun_known_mask |= (uint32_t)(1UL << gidx);
            r->baseline.gun_dist_known_mask |= (uint32_t)(1UL << gidx);
        }
        bs_reticle_recompute_dirty(r);
    }
    if(s_wait_open && op == 0U) {
        /* 进分划页的查询响应到达：与 ZK1756 一致，此时才打开页面 */
        s_wait_open = false;
        s_open_confirmed = true;
        bs_menu_nav_open_page(ctx, BS_PAGE_RETICLE_L2);
        return ROE_SUCCESS;
    }
    bs_menu_nav_refresh(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_default_distance(const UiResponseWeaponSetDefaultShootDistance * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0U) return ROE_FAILURE;
    if(res->weaponIndex > 0U && res->weaponIndex <= BS_RETICLE_GUN_COUNT && res->defaultDistanceIndex > 0U) {
        bs_reticle_gun_t * gun = &ctx->state.reticle.guns[res->weaponIndex - 1U];
        gun->default_idx = (uint8_t)(res->defaultDistanceIndex - 1U);
    }
    bs_reticle_recompute_dirty(&ctx->state.reticle);
    bs_menu_nav_refresh(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_operate_distance(const UiResponseWeaponOperateShootDistance * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    bs_reticle_state_t * r = &ctx->state.reticle;
    uint8_t op = r->pending_dist_op;
    r->pending_dist_op = 0xFFU;
    if(res->result != 0U) return ROE_FAILURE;

    bs_reticle_gun_t * gun = bs_reticle_cur_gun(r);
    if(gun != NULL) {
        gun->count = (res->shootDistanceCount <= BS_RETICLE_MAX_DIST_ITEMS)
                     ? res->shootDistanceCount : BS_RETICLE_MAX_DIST_ITEMS;
        gun->default_idx = (res->defaultDistanceIndex > 0U) ? (uint8_t)(res->defaultDistanceIndex - 1U) : 0U;
        for(uint8_t i = 0; i < gun->count; i++) {
            gun->items[i].tag_idx = i;
            gun->items[i].dist = res->shootDistances[i];
        }
        if(op == 2U) {
            r->dist_stage2_actions = false;
            ctx->state.focus_row = r->dist_list_focus;
        }
        uint8_t gidx = (r->cur_gun < BS_RETICLE_GUN_COUNT) ? r->cur_gun : 0U;
        if(op == 0U) {
            if(r->baseline.valid && (r->baseline.gun_dist_known_mask & (uint32_t)(1UL << gidx)) == 0U) {
                reticle_ensure_gun_dist_known(r, gidx);
            }
        } else if(op == 1U || op == 2U || op == 3U) {
            if(r->baseline.valid) {
                r->baseline.gun_edited_mask |= (uint32_t)(1UL << gidx);
            }
        }
    }
    bs_reticle_recompute_dirty(r);
    if(s_wait_dist_open && op == 0U) {
        /* 进距离页的查询响应到达：与 ZK1756 三级一致，此时才打开页面 */
        s_wait_dist_open = false;
        r->wait_l3_after_query = false;
        bs_menu_nav_open_page(ctx, BS_PAGE_RETICLE_DIST);
        return ROE_SUCCESS;
    }
    bs_menu_nav_refresh(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_shoot_position(const UiResponseWeaponSetShootPosition * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0U) return ROE_FAILURE;
    bs_reticle_gun_t * gun = bs_reticle_cur_gun(&ctx->state.reticle);
    if(gun != NULL && res->distanceIndex > 0U) {
        bs_reticle_dist_t * d = bs_reticle_find_dist(gun, (uint8_t)(res->distanceIndex - 1U));
        if(d != NULL) {
            d->zero.abs_x = res->absX;
            d->zero.abs_y = res->absY;
            d->zero.rel_x = res->relX;
            d->zero.rel_y = res->relY;
        }
    }
    bs_menu_nav_refresh(ctx);
    return ROE_SUCCESS;
}

ROE_S32 bs_reticle_on_rsp_set_shoot_zero(const UiResponseWeaponSetShootZero * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0U) return ROE_FAILURE;
    bs_reticle_gun_t * gun = bs_reticle_cur_gun(&ctx->state.reticle);
    if(gun != NULL && res->distanceIndex > 0U) {
        bs_reticle_dist_t * d = bs_reticle_find_dist(gun, (uint8_t)(res->distanceIndex - 1U));
        if(d != NULL) {
            d->zero.abs_x = res->absX;
            d->zero.abs_y = res->absY;
            d->zero.rel_x = res->relX;
            d->zero.rel_y = res->relY;
        }
    }
    if(ctx->state.reticle.save_pending == 2U) {
        ctx->state.reticle.save_pending = 3U;
        (void)ui_ipc_send_weapon_save_config();
    } else {
        bs_dialogs_show_toast(&ctx->views.dialogs, ui_i18n_text("toastSaved"), false);
        bs_menu_nav_refresh(ctx);
    }
    return ROE_SUCCESS;
}
