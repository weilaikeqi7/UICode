/*
 * reticle_ipc.c —— ZK1756 分划板 IPC 通知与响应处理（自 reticle_ctrl.c 拆出）。
 */
#include "ui/products/zk1756/features/reticle_ctrl.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/products/zk1756/features/menu_nav.h"
#include "ui/products/zk1756/features/reticle_ctrl_internal.h"

/* ---- 5. IPC 通知与 10 条分划板响应实现 ---- */
/*
 * 用响应里的距离数组整体重建枪内距离列表。tag_idx 重新按位置 i 编号
 * （协议距离身份=列表位置+1）；因距离列表响应不含各档偏移，暂保留旧缓存
 * （可能因删中间项短暂错位），新增档位偏移清零；进入 L3 前必发 opType=0
 * 向主控拉取真值覆写。
 */
static void sync_gun_dist_list(zk_reticle_gun_t * gun, uint8_t count, const ROE_U16 * dists)
{
    if(gun == NULL || (count > 0U && dists == NULL)) return;
    if(count > ZK_RETICLE_MAX_DIST_ITEMS) count = ZK_RETICLE_MAX_DIST_ITEMS;

    zk_reticle_dist_t old_items[ZK_RETICLE_MAX_DIST_ITEMS];
    uint8_t old_count = (gun->count <= ZK_RETICLE_MAX_DIST_ITEMS) ? gun->count : ZK_RETICLE_MAX_DIST_ITEMS;
    for(uint8_t i = 0; i < old_count; i++) {
        old_items[i] = gun->items[i];
    }

    gun->count = count;
    for(uint8_t i = 0; i < count; i++) {
        gun->items[i].tag_idx = i;
        gun->items[i].dist = dists[i];
        if(i < old_count) {
            gun->items[i].zero = old_items[i].zero;
        } else {
            gun->items[i].zero.abs_x = 0;
            gun->items[i].zero.abs_y = 0;
            gun->items[i].zero.rel_x = 0;
            gun->items[i].zero.rel_y = 0;
        }
    }
}

/* 按协议下标取（必要时扩展）距离条目：响应可能引用尚未同步的档位 */
static zk_reticle_dist_t * ensure_dist_entry(zk_reticle_gun_t * gun, ROE_U8 proto_dist_idx)
{
    if(gun == NULL) return NULL;
    uint8_t idx = proto_idx_to_ui(proto_dist_idx);
    if(idx >= ZK_RETICLE_MAX_DIST_ITEMS) return NULL;
    if(idx >= gun->count) gun->count = (uint8_t)(idx + 1U);
    gun->items[idx].tag_idx = idx;
    return &gun->items[idx];
}

/*
 * 分划板总览通知（上电/主控状态变化）：同步枪数/样式数/颜色数与三个
 * 全局开关，把当前枪的优先档距离写入模型。计数为 0 时兜底为 1，
 * 保证后续环形切换的取模运算不除零。
 */
void zk_reticle_on_notify_overall(zk_app_ctx_t * ctx, const UiNotificationReticleOverallInfo * info)
{
    if(ctx == NULL || info == NULL) return;
    zk_reticle_state_t * r = &ctx->state.reticle;

    r->gun_count = info->weaponTypeCount ? info->weaponTypeCount : 1U;
    if(r->gun_count > ZK_RETICLE_GUN_COUNT) r->gun_count = ZK_RETICLE_GUN_COUNT;
    r->style_count = info->reticleTypeCount ? info->reticleTypeCount : 1U;
    r->color_count = info->colorCount ? info->colorCount : 1U;
    r->visible = (info->displaySwitch != 0U);
    r->rotate = (info->rotateSwitch != 0U);
    r->ballistic = (info->ballisticSwitch != 0U);
    zk_row_switch_set_checked(&ctx->views.menu.row_ballistic, r->ballistic);

    r->cur_gun = proto_idx_to_ui(info->currentWeaponIndex);
    if(r->cur_gun >= ZK_RETICLE_GUN_COUNT) r->cur_gun = 0U;

    zk_reticle_gun_t * gun = &r->guns[r->cur_gun];
    gun->default_idx = proto_idx_to_ui(info->defaultDistanceIndex);
    if(gun->default_idx >= ZK_RETICLE_MAX_DIST_ITEMS) gun->default_idx = 0U;
    if(gun->count == 0U) gun->count = 1U;
    if(gun->default_idx >= gun->count) gun->count = (uint8_t)(gun->default_idx + 1U);
    if(gun->count > ZK_RETICLE_MAX_DIST_ITEMS) gun->count = ZK_RETICLE_MAX_DIST_ITEMS;

    gun->items[gun->default_idx].tag_idx = gun->default_idx;
    gun->items[gun->default_idx].dist = info->defaultDistance;
    zk_status_bar_update_reticle_summary(&ctx->views.status_bar, &ctx->state);
}

/* common_config 响应：回填显隐/旋转/弹道解算当前值；开关改动计入 dirty */
ROE_S32 zk_reticle_on_rsp_common_config(const UiResponseSetReticleCommonConfig * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0) return ROE_FAILURE;
    zk_reticle_state_t * r = &ctx->state.reticle;

    r->visible = (res->currentShowReticle != 0U);
    r->rotate = (res->currentRotateReticle != 0U);
    r->ballistic = (res->currentBallisticSolve != 0U);
    zk_row_switch_set_checked(&ctx->views.menu.row_ballistic, r->ballistic);

    r->dirty = true;
    reload_reticle_from_state(ctx);
    return ROE_SUCCESS;
}

/*
 * mark_config_operate 响应（查询/切枪/重置三用，靠 pending_mark_op 区分）：
 * 回填当前枪完整模型（样式/颜色/优先档/距离列表），锚点复位到优先档。
 * 只有切枪(1)/重置(2)算用户修改置 dirty；查询(0)不算。
 * 打开流程中（opened 且 L2 还未显示）此时才展开 L2 面板——对应
 * open_reticle_feature 先发查询的时序。只处理通道 0（本 UI 恒以
 * videoChannel=0 发请求），其他通道的响应直接跳过。
 */
ROE_S32 zk_reticle_on_rsp_mark_config_operate(const UiResponseWeaponMarkConfigOperate * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0) return ROE_FAILURE;
    if(res->videoChannel != 0U) return ROE_SUCCESS;

    zk_reticle_state_t * r = &ctx->state.reticle;
    r->default_gun = proto_idx_to_ui(res->defaultWeaponIndex);
    r->cur_gun = proto_idx_to_ui(res->weaponIndex);
    if(r->default_gun >= ZK_RETICLE_GUN_COUNT || r->cur_gun >= ZK_RETICLE_GUN_COUNT) {
        UI_LOG_WARN("[RETICLE][RSP][3.62] invalid weapon index default:%u current:%u",
                    (unsigned)res->defaultWeaponIndex, (unsigned)res->weaponIndex);
        return ROE_FAILURE;
    }

    zk_reticle_gun_t * gun = &r->guns[r->cur_gun];
    gun->style = res->reticleTypeIndex;
    gun->color = res->reticleColorIndex;
    gun->default_idx = proto_idx_to_ui(res->defaultDistanceIndex);
    sync_gun_dist_list(gun, res->shootDistanceCount, res->shootDistances);

    r->active_dist_tag = gun->default_idx;
    sync_selected_to_active_tag(ctx);
    reload_reticle_from_state(ctx);

    uint8_t op = r->pending_mark_op;
    r->pending_mark_op = 0xFFU;
    if(op != 0U && op != 0xFFU) {
        r->dirty = true;
    }

    if(r->opened && lv_obj_is_hidden(ctx->views.menu.reticle_container)) {
        show_l2_reticle(ctx);
    }
    return ROE_SUCCESS;
}

/* set_style 响应：按响应枪号回填样式（1-based 原样保存），置 dirty 重刷 */
ROE_S32 zk_reticle_on_rsp_set_style(const UiResponseWeaponSetReticleStyle * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun = proto_idx_to_ui(res->weaponIndex);
    if(gun >= ZK_RETICLE_GUN_COUNT) return ROE_FAILURE;
    ctx->state.reticle.guns[gun].style = res->reticleTypeIndex;
    ctx->state.reticle.dirty = true;
    reload_reticle_from_state(ctx);
    return ROE_SUCCESS;
}

/* set_color 响应：同 set_style，回填颜色 */
ROE_S32 zk_reticle_on_rsp_set_color(const UiResponseWeaponSetReticleColor * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun = proto_idx_to_ui(res->weaponIndex);
    if(gun >= ZK_RETICLE_GUN_COUNT) return ROE_FAILURE;
    ctx->state.reticle.guns[gun].color = res->reticleColorIndex;
    ctx->state.reticle.dirty = true;
    reload_reticle_from_state(ctx);
    return ROE_SUCCESS;
}

/* 亮度响应：本产品 UI 未提供亮度编辑行，无状态可回填，仅校验 result */
ROE_S32 zk_reticle_on_rsp_set_brightness(const UiResponseWeaponSetReticleBrightness * res)
{
    return (res != NULL && res->result == 0) ? ROE_SUCCESS : ROE_FAILURE;
}

/*
 * set_default_shoot_distance 响应（L3“设优先”）：回填优先档下标及该档
 * 距离与全套归零偏移（default* 字段），置 dirty 并刷新校准页显示。
 */
ROE_S32 zk_reticle_on_rsp_set_default_distance(const UiResponseWeaponSetDefaultShootDistance * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= ZK_RETICLE_GUN_COUNT) return ROE_FAILURE;

    zk_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    gun->default_idx = proto_idx_to_ui(res->defaultDistanceIndex);
    zk_reticle_dist_t * e = ensure_dist_entry(gun, res->defaultDistanceIndex);
    if(e != NULL) {
        e->dist = res->defaultDistance;
        e->zero.abs_x = res->defaultAbsX;
        e->zero.abs_y = res->defaultAbsY;
        e->zero.rel_x = res->defaultRelX;
        e->zero.rel_y = res->defaultRelY;
    }

    reload_reticle_from_state(ctx);
    sync_selected_to_active_tag(ctx);
    ctx->state.reticle.dirty = true;
    refresh_calibration_ui(ctx);
    return ROE_SUCCESS;
}

/*
 * operate_shoot_distance 响应（查询/新增/删除/修改四用，pending_dist_op 区分）：
 * - 查询(0)：只回填被查询档的距离与归零偏移，不动列表；若处于
 *   wait_l3_after_query（L2 距离行 ENTER）此时才展开 L3；查询不置 dirty。
 * - 新增(1)/删除(2)/修改(3)：主控回全量距离数组，整体重建列表；
 *   删除时若删的是当前锚点档，锚点改指优先档；修改再补写该档偏移。
 *   三者都置 dirty；删除(2)/修改(3)聚焦回距离列表对应行，新增(1)聚焦回 L2 Add Distance 固定行。
 * - pending_dist_op==0xFF（迟到/无在途记录的响应）：仍会同步 default_idx 与全量距离列表，
 *   但不命中 0/1/2/3 分支，因此不置 dirty、不刷 UI 也不调整焦点。
 * cur_dist 优先取响应全量数组中该档的值，数组缺失时兜底用单值字段。
 */
ROE_S32 zk_reticle_on_rsp_operate_distance(const UiResponseWeaponOperateShootDistance * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= ZK_RETICLE_GUN_COUNT) return ROE_FAILURE;

    zk_reticle_state_t * r = &ctx->state.reticle;
    zk_reticle_gun_t * gun = &r->guns[gun_idx];
    uint8_t dist_op = r->pending_dist_op;
    r->pending_dist_op = 0xFFU;
    uint8_t op_tag = proto_idx_to_ui(res->distanceIndex);

    uint16_t cur_dist = (op_tag < res->shootDistanceCount && op_tag < ZK_RETICLE_MAX_DIST_ITEMS)
                            ? res->shootDistances[op_tag]
                            : res->distanceValue;

    if(dist_op == 0U) {
        zk_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
        if(e != NULL) {
            e->dist = cur_dist;
            e->zero.abs_x = res->absX;
            e->zero.abs_y = res->absY;
            e->zero.rel_x = res->relX;
            e->zero.rel_y = res->relY;
        }
        r->active_dist_tag = op_tag;
        sync_selected_to_active_tag(ctx);
        refresh_calibration_ui(ctx);
        if(r->opened && r->wait_l3_after_query) {
            r->wait_l3_after_query = false;
            show_l3_distance(ctx);
        }
        return ROE_SUCCESS;
    }

    gun->default_idx = proto_idx_to_ui(res->defaultDistanceIndex);
    sync_gun_dist_list(gun, res->shootDistanceCount, res->shootDistances);

    if(dist_op == 1U) {
        reload_reticle_from_state(ctx);
        r->dirty = true;
        rebuild_l2_focus(ctx);
        (void)ui_focus_obj(ctx->views.menu.reticle_add_dist.root);
    } else if(dist_op == 2U) {
        if(r->active_dist_tag == op_tag) {
            r->active_dist_tag = gun->default_idx;
        }
        sync_selected_to_active_tag(ctx);
        reload_reticle_from_state(ctx);
        r->dirty = true;
        focus_distance_in_l2(ctx, ctx->reticle_selected_idx);
    } else if(dist_op == 3U) {
        zk_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
        if(e != NULL) {
            e->dist = cur_dist;
            e->zero.abs_x = res->absX;
            e->zero.abs_y = res->absY;
            e->zero.rel_x = res->relX;
            e->zero.rel_y = res->relY;
        }
        r->active_dist_tag = op_tag;
        sync_selected_to_active_tag(ctx);
        reload_reticle_from_state(ctx);
        r->dirty = true;
        focus_distance_in_l2(ctx, ctx->reticle_selected_idx);
        refresh_calibration_ui(ctx);
    }
    return ROE_SUCCESS;
}

/*
 * set_shoot_position 响应（L4 每步移动/进出校准都会回）：回填该档最新
 * 距离与 abs/rel 归零偏移——弹着点坐标由主控解算，UI 只展示 rel 值。
 * 注意：响应不区分原请求 moveDir，进/出校准（moveDir=0/-1）收到响应也会无条件置 dirty。
 */
ROE_S32 zk_reticle_on_rsp_set_shoot_position(const UiResponseWeaponSetShootPosition * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= ZK_RETICLE_GUN_COUNT) return ROE_FAILURE;

    zk_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    zk_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
    if(e != NULL) {
        e->dist = res->distanceValue;
        e->zero.abs_x = res->absX;
        e->zero.abs_y = res->absY;
        e->zero.rel_x = res->relX;
        e->zero.rel_y = res->relY;
    }
    ctx->state.reticle.active_dist_tag = proto_idx_to_ui(res->distanceIndex);
    sync_selected_to_active_tag(ctx);
    ctx->state.reticle.dirty = true;
    refresh_calibration_ui(ctx);
    return ROE_SUCCESS;
}

/* set_shoot_zero 响应（清零/重置归零）：回填该档归零结果，处理同移动响应 */
ROE_S32 zk_reticle_on_rsp_set_shoot_zero(const UiResponseWeaponSetShootZero * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= ZK_RETICLE_GUN_COUNT) return ROE_FAILURE;

    zk_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    zk_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
    if(e != NULL) {
        e->dist = res->distanceValue;
        e->zero.abs_x = res->absX;
        e->zero.abs_y = res->absY;
        e->zero.rel_x = res->relX;
        e->zero.rel_y = res->relY;
    }
    ctx->state.reticle.active_dist_tag = proto_idx_to_ui(res->distanceIndex);
    sync_selected_to_active_tag(ctx);
    ctx->state.reticle.dirty = true;
    refresh_calibration_ui(ctx);
    return ROE_SUCCESS;
}

/*
 * weapon_save_config 响应（持久化落盘确认）：成功清 dirty；
 * save_pending==2（退出保存）时才继续关闭整个分划板回顶层菜单；
 * save_pending==1（Save 行）只清 dirty 留在面板。失败仅复位 pending，
 * dirty 保留，用户仍可再次保存。
 */
ROE_S32 zk_reticle_on_rsp_save_config(const UiResponseWeaponSaveConfig * res)
{
    zk_app_ctx_t * ctx = zk_app_ctx();
    if(ctx == NULL || res == NULL) return ROE_FAILURE;
    if(res->result != 0) {
        ctx->state.reticle.save_pending = 0U;
        return ROE_FAILURE;
    }

    ctx->state.reticle.dirty = false;
    if(ctx->state.reticle.save_pending == 2U) {
        hide_all_reticle_submenus(ctx);
        ctx->state.reticle.opened = false;
        lv_obj_set_state(ctx->views.menu.row_reticle.root, LV_STATE_USER_1, false);
        zk_menu_focus_top_page(ctx, 1U, ctx->views.menu.row_reticle.root);
    }
    ctx->state.reticle.save_pending = 0U;
    return ROE_SUCCESS;
}
