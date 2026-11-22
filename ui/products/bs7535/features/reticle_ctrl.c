/*
 * bs7535 分划板业务控制器（本产品最复杂的状态机）。
 *
 * 业务模型：最多 20 把枪(gun/profile)，每枪最多 20 条距离档；每档带
 * 归零偏移 zero{abs_x/y 绝对像素偏移, rel_x/y 相对默认档偏移}。
 * 弹道解算(ballistic)与分划图像渲染都在主控侧完成，UI 只下发开关/
 * 移动指令并消费结果——本文件没有本地弹道公式，只有下标换算与分页计算。
 *
 * 菜单层级：
 *   L1 顶层菜单 Reticle 行（ENTER 打开）/ Ballistic 行（ENTER 切开关）
 *   L2 分划面板：8 个固定行(显隐/旋转/枪号/样式/颜色/重置/加距离/保存)
 *      + 距离档列表（第 0 页 2 条、后续页各 10 条，见 BS_RET_DIST_*）
 *   L3 单距离操作：校准 / 设优先距离 / 修改 / 删除
 *   L4 校枪归零：X/Y 偏移步进、清零/重置、数字变倍、画面冻结
 *
 * 核心约定——请求/响应驱动：任何修改先发 IPC 请求并记录在途操作码
 * （pending_mark_op: 0查询/1切枪/2重置；pending_dist_op: 0查询/1新增/
 * 2删除/3修改；save_pending: 1保存行/2退出保存），成功响应到达后才
 * 回填 state.reticle 并调 reload_reticle_from_state() 原位重刷视图
 * （保留焦点与编辑态）。dirty 标记未保存修改，退出时弹保存确认；
 * weapon_save_config 成功后由主控持久化，UI 掉电不丢数据。
 *
 * 枪号与距离下标：UI/state 为 0-based，9341 协议为 1-based，经 ui_idx_to_proto /
 * proto_idx_to_ui 换算；gun->style / gun->color 在 state 中直接按 1-based 原样保存，
 * videoChannel 恒 0，opType=1 新增距离时 distanceIndex=0。
 * 行高亮约定：LV_STATE_USER_1=编辑态，LV_STATE_USER_2=优先(默认)距离标记。
 */
#include "ui/products/bs7535/features/reticle_ctrl.h"
#include "ui/base/log.h"
#include "ui/ipc/client/client.h"
#include "ui/kit/focus_mgr.h"
#include "ui/products/bs7535/features/menu_nav.h"

/* L2 距离列表分页容量：第 0 页与 8 个固定行同屏只放 2 条，后续纯列表页各 10 条 */
#define BS_RET_DIST_FIRST_PAGE 2U
#define BS_RET_DIST_OTHER_PAGE 10U

/* UI 0-based 下标 -> 协议 1-based 下标 */
static inline ROE_U8 ui_idx_to_proto(uint8_t idx0)
{
    return (ROE_U8)(idx0 + 1U);
}

/* 协议 1-based -> UI 0-based；协议 0（未指定）兜底映射到第 0 项 */
static inline uint8_t proto_idx_to_ui(ROE_U8 idx1)
{
    return (idx1 > 0U) ? (uint8_t)(idx1 - 1U) : 0U;
}

/* 距离列表总页数：首页 2 条，其余每页 10 条向上取整；空列表也至少 1 页 */
static uint8_t calc_dist_pages(uint8_t dist_cnt)
{
    if(dist_cnt <= BS_RET_DIST_FIRST_PAGE) return 1U;
    uint8_t remain = (uint8_t)(dist_cnt - BS_RET_DIST_FIRST_PAGE);
    uint8_t extra = (uint8_t)((remain + BS_RET_DIST_OTHER_PAGE - 1U) / BS_RET_DIST_OTHER_PAGE);
    return (uint8_t)(1U + (extra > 0U ? extra : 1U));
}

/* 距离条目下标 -> 所在页号（首页 2 条，其后每 10 条一页） */
static uint8_t dist_page_from_idx(uint8_t entry_idx)
{
    if(entry_idx < BS_RET_DIST_FIRST_PAGE) return 0U;
    return (uint8_t)(1U + ((entry_idx - BS_RET_DIST_FIRST_PAGE) / BS_RET_DIST_OTHER_PAGE));
}

/* 计算某页的起始条目下标与本页显示条数（越界页返回 show=0） */
static void calc_dist_page_range(uint8_t page, uint8_t dist_cnt, uint8_t * out_start, uint8_t * out_show)
{
    if(page == 0U) {
        *out_start = 0U;
        *out_show = (dist_cnt < BS_RET_DIST_FIRST_PAGE) ? dist_cnt : BS_RET_DIST_FIRST_PAGE;
        return;
    }
    uint8_t start = (uint8_t)(BS_RET_DIST_FIRST_PAGE + (page - 1U) * BS_RET_DIST_OTHER_PAGE);
    *out_start = start;
    if(start >= dist_cnt) {
        *out_show = 0U;
        return;
    }
    uint8_t left = (uint8_t)(dist_cnt - start);
    *out_show = (left < BS_RET_DIST_OTHER_PAGE) ? left : BS_RET_DIST_OTHER_PAGE;
}

static int find_dist_idx_by_tag(const bs_reticle_gun_t * gun, uint8_t tag_idx)
{
    if(gun == NULL) return -1;
    uint8_t n = (gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : BS_RETICLE_MAX_DIST_ITEMS;
    for(uint8_t i = 0; i < n; i++) {
        if(gun->items[i].tag_idx == tag_idx) return (int)i;
    }
    return -1;
}

static int find_dist_idx_by_obj(const bs_app_ctx_t * ctx, const lv_obj_t * obj)
{
    if(ctx == NULL || obj == NULL) return -1;
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL) return -1;
    uint8_t n = (gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : BS_RETICLE_MAX_DIST_ITEMS;
    for(uint8_t i = 0; i < n; i++) {
        if(ctx->views.menu.reticle_dist_rows[i].root == obj) return (int)i;
    }
    return -1;
}

/*
 * 把协议距离身份下标 active_dist_tag 换算成当前列表行位置 reticle_selected_idx。
 * 响应重排距离列表后二者可能错位，统一经此函数对齐；
 * 找不到 tag 时仅把越界的行位置钳到末行，不改变身份锚点。
 */
static void sync_selected_to_active_tag(bs_app_ctx_t * ctx)
{
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || gun->count == 0U) {
        ctx->reticle_selected_idx = 0U;
        return;
    }
    int idx = find_dist_idx_by_tag(gun, ctx->state.reticle.active_dist_tag);
    if(idx >= 0) {
        ctx->reticle_selected_idx = (uint8_t)idx;
    } else if(ctx->reticle_selected_idx >= gun->count) {
        ctx->reticle_selected_idx = (uint8_t)(gun->count - 1U);
    }
}

/* 给当前选中距离行设置/清除编辑态高亮（USER_1） */
static void set_selected_distance_editing(bs_app_ctx_t * ctx, bool editing)
{
    sync_selected_to_active_tag(ctx);
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || ctx->reticle_selected_idx >= gun->count) return;
    lv_obj_t * row = ctx->views.menu.reticle_dist_rows[ctx->reticle_selected_idx].root;
    if(row != NULL) lv_obj_set_state(row, LV_STATE_USER_1, editing);
}

/* 清除分划板全部行的编辑态高亮（切页/关闭/响应重刷前统一复位） */
static void clear_reticle_edit_states(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * rows[] = {
        m->reticle_profile.root,  m->reticle_style.root,   m->reticle_color.root,
        m->reticle_add_dist.root, m->reticle_save.root,    m->dist_calibration.root,
        m->dist_modify.root,      m->cal_zero_x.root,      m->cal_zero_y.root,
        m->cal_zero_clear.root,   m->cal_digital_zoom.root,
    };
    for(size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        if(rows[i] != NULL) lv_obj_set_state(rows[i], LV_STATE_USER_1, false);
    }
    for(uint32_t i = 0; i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
        if(m->reticle_dist_rows[i].root != NULL) {
            lv_obj_set_state(m->reticle_dist_rows[i].root, LV_STATE_USER_1, false);
        }
    }
}

/* L2 的 8 个固定行只在第 0 页显示，纯距离列表页全部隐藏 */
static void set_l2_fixed_rows_hidden(bs_menu_view_t * m, bool hide)
{
    lv_obj_t * rows[] = {
        m->reticle_visible.root,  m->reticle_rotate.root, m->reticle_profile.root,
        m->reticle_style.root,    m->reticle_color.root,  m->reticle_reset.root,
        m->reticle_add_dist.root, m->reticle_save.root,
    };
    for(size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        if(rows[i] != NULL) lv_obj_set_hidden(rows[i], hide);
    }
}

/* 按当前 dist_page 应用 L2 可见性：钳页号、算窗口、隐藏窗口外的距离行 */
static void apply_l2_page_visibility(bs_app_ctx_t * ctx, uint8_t * out_start, uint8_t * out_show)
{
    bs_menu_view_t * m = &ctx->views.menu;
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    uint8_t dist_cnt = (gun != NULL && gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : 0U;
    uint8_t pages = calc_dist_pages(dist_cnt);
    if(pages == 0U) pages = 1U;
    if(ctx->state.reticle.dist_page >= pages) {
        ctx->state.reticle.dist_page = (uint8_t)(pages - 1U);
    }

    uint8_t start = 0U, show_n = 0U;
    calc_dist_page_range(ctx->state.reticle.dist_page, dist_cnt, &start, &show_n);
    set_l2_fixed_rows_hidden(m, ctx->state.reticle.dist_page != 0U);

    for(uint8_t i = 0; i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
        bool in_range = (i < dist_cnt) && (i >= start) && (i < (uint8_t)(start + show_n));
        lv_obj_set_hidden(m->reticle_dist_rows[i].root, !in_range);
    }

    if(out_start != NULL) *out_start = start;
    if(out_show != NULL) *out_show = show_n;
}

/*
 * state -> 视图的全量同步：开关勾选、G/S/C 编号文案（枪号显示 1-based，
 * 样式/颜色协议本身 1-based 直显）、距离数值、优先档 USER_2 标记、状态栏摘要。
 */
static void sync_gun_and_global_to_ui(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    bs_reticle_state_t * r = &ctx->state.reticle;
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(r);

    bs_row_switch_set_checked(&m->reticle_visible, r->visible);
    bs_row_switch_set_checked(&m->reticle_rotate, r->rotate);
    bs_row_switch_set_checked(&m->row_ballistic, r->ballistic);

    lv_label_set_text_fmt(m->reticle_profile.label, "G%u", (unsigned)(r->cur_gun + 1U));
    if(gun != NULL) {
        lv_label_set_text_fmt(m->reticle_style.label, "S%u", (unsigned)gun->style);
        lv_label_set_text_fmt(m->reticle_color.label, "C%u", (unsigned)gun->color);

        uint8_t n = (gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : BS_RETICLE_MAX_DIST_ITEMS;
        uint8_t prim = (gun->default_idx < n) ? gun->default_idx : 0U;
        for(uint8_t i = 0; i < n; i++) {
            lv_label_set_text_fmt(m->reticle_dist_rows[i].label, "%u", (unsigned)gun->items[i].dist);
            lv_obj_set_state(m->reticle_dist_rows[i].root, LV_STATE_USER_2, i == prim);
        }
    }
    bs_status_bar_update_reticle_summary(&ctx->views.status_bar, &ctx->state);
}

/* L4 校准页刷新：X/Y 行显示的是相对偏移 rel_x/rel_y（绝对偏移仅内部保存） */
static void refresh_calibration_ui(bs_app_ctx_t * ctx)
{
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || ctx->reticle_selected_idx >= gun->count) return;
    const bs_reticle_zero_t * z = &gun->items[ctx->reticle_selected_idx].zero;
    bs_menu_view_t * m = &ctx->views.menu;

    lv_label_set_text_fmt(m->cal_zero_x.label, "%d", (int)z->rel_x);
    lv_label_set_text_fmt(m->cal_zero_y.label, "%d", (int)z->rel_y);
    bs_reticle_refresh_calib_zoom(ctx);
    bs_reticle_refresh_calib_freeze(ctx);
}

void bs_reticle_refresh_calib_zoom(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    lv_label_set_text_fmt(ctx->views.menu.cal_digital_zoom.label,
                          "%.*f",
                          (int)ctx->state.zoom_precision,
                          (double)ctx->state.zoom_value);
}

void bs_reticle_refresh_calib_freeze(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_row_switch_set_checked(&ctx->views.menu.cal_freeze, ctx->state.freeze_on);
}

/* L2 焦点链重建：第 0 页 = 8 固定行 + 本页距离行；其余页只有距离行 */
static void rebuild_l2_focus(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    uint8_t start = 0U, show_n = 0U;
    apply_l2_page_visibility(ctx, &start, &show_n);

    ui_focus_clear();
    if(ctx->state.reticle.dist_page == 0U) {
        lv_obj_t * fixed_rows[] = {
            m->reticle_visible.root,  m->reticle_rotate.root, m->reticle_profile.root,
            m->reticle_style.root,    m->reticle_color.root,  m->reticle_reset.root,
            m->reticle_add_dist.root, m->reticle_save.root,
        };
        for(size_t i = 0; i < sizeof(fixed_rows) / sizeof(fixed_rows[0]); i++) {
            (void)ui_focus_add(fixed_rows[i]);
        }
    }
    for(uint8_t i = 0; i < show_n; i++) {
        (void)ui_focus_add(m->reticle_dist_rows[start + i].root);
    }
    lv_obj_update_layout(m->reticle_rows_box);
    lv_obj_scroll_to_y(m->reticle_rows_box, 0, LV_ANIM_OFF);
}

/* L3 焦点链：校准/设优先/修改/删除 四行 */
static void rebuild_l3_focus(bs_app_ctx_t * ctx, lv_obj_t * target)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * objs[] = {
        m->dist_calibration.root, m->dist_set_primary.root,
        m->dist_modify.root,      m->dist_delete.root,
    };
    (void)ui_focus_set_list(objs, 4U, target ? target : objs[0]);
}

/* L4 焦点链：X 偏移/Y 偏移/清零重置/数字变倍/冻结 五行 */
static void rebuild_l4_focus(bs_app_ctx_t * ctx, lv_obj_t * target)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * objs[] = {
        m->cal_zero_x.root,      m->cal_zero_y.root, m->cal_zero_clear.root,
        m->cal_digital_zoom.root, m->cal_freeze.root,
    };
    (void)ui_focus_set_list(objs, 5U, target ? target : objs[0]);
}

/* 在 L2 中定位并聚焦某距离行：同步身份锚点、翻到其所在页、重建焦点链 */
static void focus_distance_in_l2(bs_app_ctx_t * ctx, uint8_t entry_idx)
{
    if(!ctx->state.reticle.opened) return;
    bs_menu_view_t * m = &ctx->views.menu;
    if(lv_obj_is_hidden(m->reticle_container)) return;

    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    uint8_t dist_cnt = (gun != NULL && gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : 0U;
    if(dist_cnt == 0U) {
        ctx->state.reticle.dist_page = 0U;
        rebuild_l2_focus(ctx);
        (void)ui_focus_obj(m->reticle_add_dist.root);
        return;
    }
    if(entry_idx >= dist_cnt) entry_idx = (uint8_t)(dist_cnt - 1U);
    ctx->reticle_selected_idx = entry_idx;
    ctx->state.reticle.active_dist_tag = gun->items[entry_idx].tag_idx;
    ctx->state.reticle.dist_page = dist_page_from_idx(entry_idx);

    rebuild_l2_focus(ctx);
    (void)ui_focus_obj(m->reticle_dist_rows[entry_idx].root);
}

static void hide_all_reticle_submenus(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->reticle_container, true);
    lv_obj_set_hidden(m->distance_container, true);
    lv_obj_set_hidden(m->calibration_container, true);
    bs_menu_relayout(ctx);
}

/* 进入 L2 分划面板：身份锚点复位到优先档，焦点落在第一个固定行 */
static void show_l2_reticle(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->reticle_container, false);
    lv_obj_set_hidden(m->distance_container, true);
    lv_obj_set_hidden(m->calibration_container, true);

    clear_reticle_edit_states(ctx);
    sync_gun_and_global_to_ui(ctx);
    rebuild_l2_focus(ctx);
    set_selected_distance_editing(ctx, false);

    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun != NULL && gun->count > 0U) {
        ctx->state.reticle.active_dist_tag = gun->default_idx;
        sync_selected_to_active_tag(ctx);
    }
    (void)ui_focus_obj(m->reticle_visible.root);
    bs_menu_relayout(ctx);
}

/* 进入 L3 单距离操作页：选中距离行保持编辑高亮，焦点落在“校准”行 */
static void show_l3_distance(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_set_hidden(m->distance_container, false);
    lv_obj_set_hidden(m->calibration_container, true);

    clear_reticle_edit_states(ctx);
    sync_selected_to_active_tag(ctx);
    set_selected_distance_editing(ctx, true);
    rebuild_l3_focus(ctx, m->dist_calibration.root);
    bs_menu_relayout(ctx);
}

/*
 * 下发弹着点移动请求（L4 校枪核心指令）。moveDir 协议约定：
 * 0=进入校准，-1=退出校准（主控据此切换校准态），
 * 1/2=Y+/Y-，3/4=X-/X+（见 l4_calibration_row_cb 的按键映射）。
 * 每次步进的新偏移由 set_shoot_position 响应回填，UI 不本地累加。
 */
static void send_shoot_pos_move(bs_app_ctx_t * ctx, ROE_S8 move_dir)
{
    UiRequestWeaponSetShootPosition req = {
        .videoChannel = 0U,
        .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
        .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
        .moveDir = move_dir,
    };
    (void)ui_ipc_send_weapon_set_shoot_position(&req);
}

/*
 * 进入 L4 校枪归零页：先发 moveDir=0 让主控进入校准态，再隐藏 L1/L2/L3
 * 容器独占屏幕（校准需要最大可视区域观察弹着点）。
 */
static void show_l4_calibration(bs_app_ctx_t * ctx)
{
    bs_menu_view_t * m = &ctx->views.menu;
    send_shoot_pos_move(ctx, 0); /* 0 = 进入校准 */

    lv_obj_set_hidden(m->l1_windows[1], true);
    lv_obj_set_hidden(m->l1_title, true);
    lv_obj_set_hidden(m->reticle_container, true);
    lv_obj_set_hidden(m->distance_container, true);
    lv_obj_set_hidden(m->calibration_container, false);

    clear_reticle_edit_states(ctx);
    sync_selected_to_active_tag(ctx);
    refresh_calibration_ui(ctx);
    set_selected_distance_editing(ctx, true);

    rebuild_l4_focus(ctx, m->cal_zero_x.root);
    bs_menu_relayout(ctx);
}

static bool is_l2_fixed_row(const bs_menu_view_t * m, const lv_obj_t * obj)
{
    return obj == m->reticle_visible.root || obj == m->reticle_rotate.root ||
           obj == m->reticle_profile.root || obj == m->reticle_style.root ||
           obj == m->reticle_color.root || obj == m->reticle_reset.root ||
           obj == m->reticle_add_dist.root || obj == m->reticle_save.root;
}

static bool is_l3_row(const bs_menu_view_t * m, const lv_obj_t * obj)
{
    return obj == m->dist_calibration.root || obj == m->dist_set_primary.root ||
           obj == m->dist_modify.root || obj == m->dist_delete.root;
}

static bool is_l4_row(const bs_menu_view_t * m, const lv_obj_t * obj)
{
    return obj == m->cal_zero_x.root || obj == m->cal_zero_y.root ||
           obj == m->cal_zero_clear.root || obj == m->cal_digital_zoom.root ||
           obj == m->cal_freeze.root;
}

/*
 * 响应回填后的原位重刷：按当前可见容器判断所处层级（L4>L3>L2 互斥），
 * 同步数据后重建该层焦点链，并尽量恢复原焦点行与其编辑态（USER_1），
 * 保证异步响应不打断用户正在进行的导航/编辑。
 */
static void reload_reticle_from_state(bs_app_ctx_t * ctx)
{
    if(!ctx->state.reticle.opened) {
        sync_gun_and_global_to_ui(ctx);
        return;
    }

    bs_menu_view_t * m = &ctx->views.menu;
    bool l4_vis = !lv_obj_is_hidden(m->calibration_container);
    bool l3_vis = !l4_vis && !lv_obj_is_hidden(m->distance_container);
    bool l2_vis = !l4_vis && !l3_vis && !lv_obj_is_hidden(m->reticle_container);

    lv_obj_t * focused = ui_focus_get_focused();
    bool had_user1 = (focused != NULL) ? lv_obj_has_state(focused, LV_STATE_USER_1) : false;
    int restore_dist_idx = find_dist_idx_by_obj(ctx, focused);

    sync_gun_and_global_to_ui(ctx);
    sync_selected_to_active_tag(ctx);

    if(l4_vis) {
        apply_l2_page_visibility(ctx, NULL, NULL);
        refresh_calibration_ui(ctx);
        set_selected_distance_editing(ctx, true);
        lv_obj_t * target = is_l4_row(m, focused) ? focused : m->cal_zero_x.root;
        rebuild_l4_focus(ctx, target);
        if(is_l4_row(m, focused) && had_user1) lv_obj_set_state(focused, LV_STATE_USER_1, true);
        return;
    }
    if(l3_vis) {
        apply_l2_page_visibility(ctx, NULL, NULL);
        set_selected_distance_editing(ctx, true);
        lv_obj_t * target = is_l3_row(m, focused) ? focused : m->dist_calibration.root;
        rebuild_l3_focus(ctx, target);
        if(is_l3_row(m, focused) && had_user1) lv_obj_set_state(focused, LV_STATE_USER_1, true);
        return;
    }
    if(l2_vis) {
        if(restore_dist_idx >= 0) {
            focus_distance_in_l2(ctx, ctx->reticle_selected_idx);
            return;
        }
        if(is_l2_fixed_row(m, focused)) ctx->state.reticle.dist_page = 0U;
        rebuild_l2_focus(ctx);
        if(is_l2_fixed_row(m, focused)) {
            (void)ui_focus_obj(focused);
            if(had_user1) lv_obj_set_state(focused, LV_STATE_USER_1, true);
        } else {
            (void)ui_focus_obj(m->reticle_visible.root);
        }
    }
}

/* ---- 1. 分划板确认弹框 (Save / Exit / Zero) ---- */
/* 按弹窗种类取对应视图句柄（三种弹窗共用一套按键回调） */
static bs_dialog_box_t * current_reticle_dialog(bs_app_ctx_t * ctx)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    switch(ctx->reticle_dlg_kind) {
    case BS_RET_DLG_SAVE_ROW:    return &d->save_reticle;
    case BS_RET_DLG_EXIT_PROMPT: return &d->save_changes;
    case BS_RET_DLG_ZERO_ACTION: return &d->zero_action;
    default:                     return NULL;
    }
}

/*
 * 打开确认弹窗：记录发起行 owner 及其原有编辑态（关闭时精确还原，
 * 避免把本来就在编辑态的行误清），焦点切到 OK/Cancel 两按钮。
 */
static void open_reticle_dialog(bs_app_ctx_t * ctx, bs_reticle_dlg_kind_t kind, lv_obj_t * owner)
{
    ctx->reticle_dlg_kind = kind;
    ctx->reticle_restore_focus = owner;
    ctx->reticle_dlg_owner = owner;
    ctx->reticle_dlg_owner_had_user1 = (owner != NULL) ? lv_obj_has_state(owner, LV_STATE_USER_1) : false;
    if(owner != NULL && !ctx->reticle_dlg_owner_had_user1) {
        lv_obj_set_state(owner, LV_STATE_USER_1, true);
    }

    bs_dialog_box_t * dlg = current_reticle_dialog(ctx);
    if(dlg == NULL) return;
    lv_obj_set_hidden(dlg->root, false);
    bs_menu_relayout(ctx);

    lv_obj_t * objs[] = { dlg->ok_btn.root, dlg->cancel_btn.root };
    (void)ui_focus_set_list(objs, 2U, objs[0]);
}

/* 关闭弹窗：还原 owner 编辑态，按当前可见层级把焦点还给发起行 */
static void close_reticle_dialog(bs_app_ctx_t * ctx)
{
    bs_dialog_box_t * dlg = current_reticle_dialog(ctx);
    if(dlg != NULL) lv_obj_set_hidden(dlg->root, true);
    ctx->reticle_dlg_kind = BS_RET_DLG_NONE;

    if(ctx->reticle_dlg_owner != NULL) {
        if(!ctx->reticle_dlg_owner_had_user1) {
            lv_obj_set_state(ctx->reticle_dlg_owner, LV_STATE_USER_1, false);
        }
        ctx->reticle_dlg_owner = NULL;
    }

    bs_menu_view_t * m = &ctx->views.menu;
    lv_obj_t * restore = ctx->reticle_restore_focus;
    ctx->reticle_restore_focus = NULL;

    if(!lv_obj_is_hidden(m->calibration_container)) {
        rebuild_l4_focus(ctx, restore);
    } else if(!lv_obj_is_hidden(m->distance_container)) {
        rebuild_l3_focus(ctx, restore);
    } else if(!lv_obj_is_hidden(m->reticle_container)) {
        rebuild_l2_focus(ctx);
        if(restore != NULL) (void)ui_focus_obj(restore);
    } else {
        bs_menu_focus_top_page(ctx, 1U, m->row_reticle.root);
    }
}

/*
 * 三种确认弹窗的统一按键回调（user_data 1=OK 0=Cancel）：
 * - SAVE_ROW：OK -> save_pending=1 发保存请求，响应只清 dirty 不关面板；
 * - EXIT_PROMPT：OK -> save_pending=2 发保存请求，等保存成功响应才真正
 *   关闭面板（保证不丢数据）；Cancel -> 放弃修改立即关闭；
 * - ZERO_ACTION：按钮文案实为 Clear/Reset，OK(Clear)->zeroType=0 清零，
 *   Cancel(Reset)->zeroType=1 重置归零，两者都发 set_shoot_zero；
 *   只有 ESC 才是不发请求的纯取消。
 */
static void reticle_dialog_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || ctx->reticle_dlg_kind == BS_RET_DLG_NONE) return;

    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        close_reticle_dialog(ctx);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    bs_reticle_dlg_kind_t kind = ctx->reticle_dlg_kind;
    if(kind == BS_RET_DLG_SAVE_ROW) {
        if(is_ok) {
            ctx->state.reticle.save_pending = 1U;
            (void)ui_ipc_send_weapon_save_config();
        }
        close_reticle_dialog(ctx);
    } else if(kind == BS_RET_DLG_EXIT_PROMPT) {
        if(is_ok) {
            ctx->state.reticle.save_pending = 2U;
            (void)ui_ipc_send_weapon_save_config();
            close_reticle_dialog(ctx);
        } else {
            close_reticle_dialog(ctx);
            ctx->state.reticle.dirty = false;
            clear_reticle_edit_states(ctx);
            hide_all_reticle_submenus(ctx);
            ctx->state.reticle.opened = false;
            bs_menu_focus_top_page(ctx, 1U, ctx->views.menu.row_reticle.root);
        }
    } else if(kind == BS_RET_DLG_ZERO_ACTION) {
        UiRequestWeaponSetShootZero req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
            .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
            .zeroType = is_ok ? 0U : 1U,
        };
        (void)ui_ipc_send_weapon_set_shoot_zero(&req);
        close_reticle_dialog(ctx);
    }
}

/* ---- 2. 距离 4 位编辑器 (Add / Modify) ---- */
static void refresh_dist_editor_labels(bs_app_ctx_t * ctx)
{
    bs_dialogs_view_t * d = &ctx->views.dialogs;
    for(int i = 0; i < 4; i++) {
        lv_label_set_text_fmt(d->distance_editor.digits[i].label,
                              "%d", ctx->dist_editor_digits[i]);
    }
}

/*
 * 打开距离 4 位逐位编辑器（0..9999 米）。is_modify 区分新增/修改：
 * 决定确认后发的 opType（1=新增 / 3=修改）与弹窗横向位置
 * （修改态右移 BS_DLG_MODIFY_DX，避免压住 L3 菜单）。
 * 焦点链 = 千/百/十/个 4 个数字位 + OK + Cancel。
 */
static void open_distance_editor(bs_app_ctx_t * ctx, int init_val, lv_obj_t * owner, bool is_modify)
{
    if(init_val < 0) init_val = 0;
    if(init_val > 9999) init_val = 9999;

    ctx->dist_editor_open = true;
    ctx->dist_editor_is_modify = is_modify;
    ctx->dist_editor_return_focus = owner;
    ctx->dist_editor_digits[0] = (init_val / 1000) % 10;
    ctx->dist_editor_digits[1] = (init_val / 100) % 10;
    ctx->dist_editor_digits[2] = (init_val / 10) % 10;
    ctx->dist_editor_digits[3] = init_val % 10;

    bs_dialogs_view_t * d = &ctx->views.dialogs;
    refresh_dist_editor_labels(ctx);
    for(int i = 0; i < 4; i++) {
        bs_num_cell_set_editing(&d->distance_editor.digits[i], false);
    }
    if(owner != NULL) lv_obj_set_state(owner, LV_STATE_USER_1, true);

    lv_obj_set_hidden(d->distance_editor.root, false);
    lv_obj_set_pos(d->distance_editor.root,
                   is_modify ? (BS_DLG_X + BS_DLG_MODIFY_DX) : BS_DLG_X,
                   BS_DLG_Y);

    lv_obj_t * objs[6] = {
        d->distance_editor.digits[0].box, d->distance_editor.digits[1].box,
        d->distance_editor.digits[2].box, d->distance_editor.digits[3].box,
        d->distance_editor.ok_btn.root,   d->distance_editor.cancel_btn.root,
    };
    (void)ui_focus_set_list(objs, 6U, objs[0]);
}

/*
 * 关闭距离编辑器。confirm=true 时按新增/修改组装 operate_shoot_distance
 * 请求（新增 distanceIndex=0 由主控分配；修改带当前身份下标），并置
 * pending_dist_op 等响应回填；confirm=false 纯取消。新增关闭后焦点回
 * “Add Distance”行，修改取消则留在 L3“Modify”行。
 */
static void close_distance_editor(bs_app_ctx_t * ctx, bool confirm)
{
    if(!ctx->dist_editor_open) return;
    ctx->dist_editor_open = false;

    bs_dialogs_view_t * d = &ctx->views.dialogs;
    bs_menu_view_t * m = &ctx->views.menu;
    for(int i = 0; i < 4; i++) {
        bs_num_cell_set_editing(&d->distance_editor.digits[i], false);
    }
    lv_obj_set_hidden(d->distance_editor.root, true);

    if(ctx->dist_editor_return_focus != NULL) {
        lv_obj_set_state(ctx->dist_editor_return_focus, LV_STATE_USER_1, false);
    }

    int val = ctx->dist_editor_digits[0] * 1000 + ctx->dist_editor_digits[1] * 100 +
              ctx->dist_editor_digits[2] * 10 + ctx->dist_editor_digits[3];

    if(!ctx->dist_editor_is_modify) {
        if(confirm) {
            UiRequestWeaponOperateShootDistance req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
                .distanceIndex = 0U,
                .distanceValue = (ROE_U16)val,
                .opType = 1U,
                .syncMoveReticle = 0U,
            };
            ctx->state.reticle.pending_dist_op = 1U;
            (void)ui_ipc_send_weapon_operate_shoot_distance(&req);
        }
        set_selected_distance_editing(ctx, false);
        rebuild_l2_focus(ctx);
        (void)ui_focus_obj(m->reticle_add_dist.root);
    } else {
        if(confirm) {
            UiRequestWeaponOperateShootDistance req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
                .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
                .distanceValue = (ROE_U16)val,
                .opType = 3U,
                .syncMoveReticle = 0U,
            };
            ctx->state.reticle.pending_dist_op = 3U;
            (void)ui_ipc_send_weapon_operate_shoot_distance(&req);

            lv_obj_set_hidden(m->distance_container, true);
            lv_obj_set_hidden(m->calibration_container, true);
            bs_menu_relayout(ctx);
            set_selected_distance_editing(ctx, false);
            rebuild_l2_focus(ctx);
        } else {
            rebuild_l3_focus(ctx, m->dist_modify.root);
        }
    }
}

/*
 * 数字位按键：ENTER 切换该位编辑态；编辑态下 UP/DOWN 对该位 +/-1
 * （模 10 回绕，+9 等价 -1），非编辑态 UP/DOWN 沿焦点链移动。
 */
static void dist_editor_digit_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if(idx >= 4U) return;

    bs_num_cell_t * cell = &ctx->views.dialogs.distance_editor.digits[idx];
    bool editing = bs_num_cell_is_editing(cell);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_ESC) {
        close_distance_editor(ctx, false);
    } else if(key == LV_KEY_ENTER) {
        bs_num_cell_set_editing(cell, !editing);
    } else if(key == LV_KEY_UP) {
        if(!editing) (void)ui_focus_next();
        else {
            ctx->dist_editor_digits[idx] = (ctx->dist_editor_digits[idx] + 1) % 10;
            refresh_dist_editor_labels(ctx);
        }
    } else if(key == LV_KEY_DOWN) {
        if(!editing) (void)ui_focus_prev();
        else {
            ctx->dist_editor_digits[idx] = (ctx->dist_editor_digits[idx] + 9) % 10;
            refresh_dist_editor_labels(ctx);
        }
    }
}

static void dist_editor_btn_cb(lv_event_t * e)
{
    if(lv_event_get_code(e) != LV_EVENT_KEY) return;
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bool is_ok = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    uint32_t key = lv_indev_get_key(lv_indev_active());

    if(key == LV_KEY_UP) (void)ui_focus_next();
    else if(key == LV_KEY_DOWN) (void)ui_focus_prev();
    else if(key == LV_KEY_ESC) close_distance_editor(ctx, false);
    else if(key == LV_KEY_ENTER) close_distance_editor(ctx, is_ok);
}

/* ---- 3. 打开 / 关闭 分划板系统 ---- */
/*
 * 打开分划板：置 opened 并复位交互状态，先发 opType=0 查询当前枪配置
 * （pending_mark_op=0），L2 面板等查询响应到达后才展开（见 mark 响应）。
 */
static void open_reticle_feature(bs_app_ctx_t * ctx)
{
    if(ctx->state.reticle.opened) return;
    ctx->state.reticle.opened = true;
    ctx->state.reticle.dist_page = 0U;
    ctx->state.reticle.dirty = false;
    ctx->state.reticle.wait_l3_after_query = false;

    clear_reticle_edit_states(ctx);
    hide_all_reticle_submenus(ctx);
    bs_menu_focus_top_page(ctx, 1U, ctx->views.menu.row_reticle.root);

    UiRequestWeaponMarkConfigOperate req = {
        .videoChannel = 0U,
        .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
        .opType = 0U,
    };
    ctx->state.reticle.pending_mark_op = 0U;
    (void)ui_ipc_send_weapon_mark_config_operate(&req);
}

/*
 * 关闭分划板（L2 的 ESC）：有弹窗时不响应；dirty 时先弹退出保存确认，
 * 由弹窗回调决定保存后关闭还是放弃修改关闭；无修改则直接收起。
 */
static void close_reticle_feature(bs_app_ctx_t * ctx)
{
    if(ctx->reticle_dlg_kind != BS_RET_DLG_NONE) return;
    bs_menu_view_t * m = &ctx->views.menu;

    if(!ctx->state.reticle.opened) {
        hide_all_reticle_submenus(ctx);
        lv_obj_set_state(m->row_reticle.root, LV_STATE_USER_1, false);
        bs_menu_focus_top_page(ctx, 1U, m->row_reticle.root);
        return;
    }

    ctx->state.reticle.wait_l3_after_query = false;
    clear_reticle_edit_states(ctx);
    set_selected_distance_editing(ctx, false);

    if(ctx->state.reticle.dirty) {
        open_reticle_dialog(ctx, BS_RET_DLG_EXIT_PROMPT, m->row_reticle.root);
        return;
    }

    hide_all_reticle_submenus(ctx);
    ctx->state.reticle.opened = false;
    lv_obj_set_state(m->row_reticle.root, LV_STATE_USER_1, false);
    bs_menu_focus_top_page(ctx, 1U, m->row_reticle.root);
}

/*
 * 外部强制收起（如菜单整体关闭/远程关菜单）：跳过 dirty 确认，全部复位。
 * 注意：若当前正处于 L4 校准态，强制关闭仅做本地隐藏与复位，不向主控补发 moveDir=-1。
 */
void bs_reticle_force_close_all(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    ctx->dist_editor_open = false;
    lv_obj_set_hidden(ctx->views.dialogs.distance_editor.root, true);
    lv_obj_set_hidden(ctx->views.dialogs.save_reticle.root, true);
    lv_obj_set_hidden(ctx->views.dialogs.save_changes.root, true);
    lv_obj_set_hidden(ctx->views.dialogs.zero_action.root, true);
    ctx->reticle_dlg_kind = BS_RET_DLG_NONE;
    ctx->state.reticle.dirty = false;
    ctx->state.reticle.opened = false;
    ctx->state.reticle.wait_l3_after_query = false;
    clear_reticle_edit_states(ctx);
    hide_all_reticle_submenus(ctx);
}

/* ---- 4. 顶层 Reticle / Ballistic 与 L2/L3/L4 交互 ---- */
/*
 * 顶层两行共用回调（user_data 0=Reticle 1=Ballistic）：
 * Ballistic 是纯开关，ENTER 直接发 common_config（saveFlag=1 立即持久化，
 * 其余字段 -1 表示“不修改”）；Reticle 行 ENTER 打开分划板子系统。
 */
static void top_reticle_ballistic_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bool is_ballistic = ((uintptr_t)lv_event_get_user_data(e) != 0U);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        bs_menu_view_set_title(m->l1_title, m->l1_title_src, sizeof(m->l1_title_src),
                               is_ballistic ? "Ballistic" : "Reticle");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ESC) {
        lv_obj_set_state(row, LV_STATE_USER_1, false);
        bs_menu_hide_top(ctx);
        return;
    }
    if(key != LV_KEY_ENTER) return;

    if(is_ballistic) {
        bool cur = bs_row_switch_is_checked(&m->row_ballistic);
        UiRequestSetReticleCommonConfig req = {
            .saveFlag = 1U,
            .showReticle = -1,
            .rotateReticle = -1,
            .brightnessBall = -1,
            .ballisticSolve = cur ? 0 : 1,
        };
        (void)ui_ipc_send_set_reticle_common_config(&req);
    } else {
        lv_obj_set_state(row, LV_STATE_USER_1, !lv_obj_has_state(row, LV_STATE_USER_1));
        open_reticle_feature(ctx);
    }
}

/*
 * L2 导航（非编辑态 UP/DOWN）：焦点链按“固定行 -> 第0页距离 -> 第1页距离…”
 * 顺序排列，UP=沿链前进(focus_next)、DOWN=后退。到达页边界时翻页并落到
 * 新页首/末行；链尾（末页末行）UP 回绕到第 0 页首个固定行，链首 DOWN
 * 回绕到末页末行，形成环形导航。ESC 走关闭流程（可能弹保存确认）。
 */
static void handle_l2_nav(bs_app_ctx_t * ctx, uint32_t key)
{
    bs_menu_view_t * m = &ctx->views.menu;
    if(key == LV_KEY_ESC) {
        close_reticle_feature(ctx);
        return;
    }
    if(key != LV_KEY_UP && key != LV_KEY_DOWN) return;

    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    uint8_t cnt = (gun != NULL && gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : 0U;
    uint8_t pages = calc_dist_pages(cnt);
    if(pages > 1U) {
        lv_obj_t * focused = ui_focus_get_focused();
        uint8_t start = 0U, show_n = 0U;
        calc_dist_page_range(ctx->state.reticle.dist_page, cnt, &start, &show_n);

        lv_obj_t * first_it = (show_n > 0U) ? m->reticle_dist_rows[start].root : NULL;
        lv_obj_t * last_it = (show_n > 0U) ? m->reticle_dist_rows[start + show_n - 1U].root : NULL;

        uint8_t lstart = 0U, lshow = 0U;
        calc_dist_page_range((uint8_t)(pages - 1U), cnt, &lstart, &lshow);
        lv_obj_t * last_page_last = (lshow > 0U) ? m->reticle_dist_rows[lstart + lshow - 1U].root : NULL;

        if(key == LV_KEY_UP && last_page_last != NULL && focused == last_page_last) {
            ctx->state.reticle.dist_page = 0U;
            rebuild_l2_focus(ctx);
            (void)ui_focus_obj(m->reticle_visible.root);
            return;
        }
        if(key == LV_KEY_DOWN && focused == m->reticle_visible.root && last_page_last != NULL) {
            ctx->state.reticle.dist_page = (uint8_t)(pages - 1U);
            rebuild_l2_focus(ctx);
            (void)ui_focus_obj(last_page_last);
            return;
        }
        if(key == LV_KEY_UP && last_it != NULL && focused == last_it &&
           (uint8_t)(ctx->state.reticle.dist_page + 1U) < pages) {
            ctx->state.reticle.dist_page++;
            rebuild_l2_focus(ctx);
            uint8_t nstart = 0U, nshow = 0U;
            calc_dist_page_range(ctx->state.reticle.dist_page, cnt, &nstart, &nshow);
            if(nshow > 0U) (void)ui_focus_obj(m->reticle_dist_rows[nstart].root);
            return;
        }
        if(key == LV_KEY_DOWN && first_it != NULL && focused == first_it &&
           ctx->state.reticle.dist_page > 0U) {
            ctx->state.reticle.dist_page--;
            rebuild_l2_focus(ctx);
            uint8_t pstart = 0U, pshow = 0U;
            calc_dist_page_range(ctx->state.reticle.dist_page, cnt, &pstart, &pshow);
            if(pshow > 0U) {
                (void)ui_focus_obj(m->reticle_dist_rows[pstart + pshow - 1U].root);
            } else if(ctx->state.reticle.dist_page == 0U) {
                (void)ui_focus_obj(m->reticle_save.root);
            }
            return;
        }
    }

    if(key == LV_KEY_UP) (void)ui_focus_next();
    else (void)ui_focus_prev();
}

/*
 * L2 八个固定行统一回调（user_data=行下标 0..7，见 k_l2_titles）。
 * ENTER 语义分行：
 *  0 显隐 / 1 旋转：发 common_config 翻转开关（saveFlag=0 暂不持久化，
 *    统一由 Save 行的 weapon_save_config 落盘；-1 字段=不修改）；
 *  2 枪号 / 3 样式 / 4 颜色：ENTER 进出编辑态，编辑态下 UP/DOWN 环形
 *    切换并立即发对应请求（枪号走 mark_config opType=1 切枪，样式/颜色
 *    走 set_style/set_color，协议下标 1-based 环形递增/递减）；
 *  5 重置：mark_config opType=2；6 加距离：开编辑器（默认 100 米）；
 *  7 保存：弹 SAVE_ROW 确认。
 * 非编辑态 UP/DOWN 交给 handle_l2_nav 做跨页环形导航。
 */
static void l2_fixed_row_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bs_reticle_state_t * r = &ctx->state.reticle;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_l2_titles[8] = {
        "Display switch", "Rotary switch", "Profile",      "Reticle Style",
        "Reticle Color",  "Reticle Reset", "Add Distance", "Save",
    };
    if(code == LV_EVENT_FOCUSED && idx < 8U) {
        bs_menu_view_set_title(m->reticle_title, m->reticle_title_src,
                               sizeof(m->reticle_title_src), k_l2_titles[idx]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    bool editing = lv_obj_has_state(row, LV_STATE_USER_1);

    /* Profile / Style / Color 编辑态下按上下键切换 */
    if(editing && (key == LV_KEY_UP || key == LV_KEY_DOWN)) {
        const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(r);
        if(idx == 2U) { /* Profile */
            uint8_t total = r->gun_count ? r->gun_count : BS_RETICLE_GUN_COUNT;
            uint8_t next_gun = (key == LV_KEY_UP)
                                   ? (uint8_t)((r->cur_gun + 1U) % total)
                                   : (uint8_t)((r->cur_gun + total - 1U) % total);
            UiRequestWeaponMarkConfigOperate req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(next_gun),
                .opType = 1U,
            };
            r->pending_mark_op = 1U;
            (void)ui_ipc_send_weapon_mark_config_operate(&req);
            return;
        }
        if(idx == 3U && gun != NULL) { /* Style */
            uint8_t maxc = r->style_count ? r->style_count : 10U;
            uint8_t sidx = (key == LV_KEY_UP)
                               ? (uint8_t)(gun->style % maxc + 1U)
                               : (uint8_t)((gun->style + maxc - 2U) % maxc + 1U);
            UiRequestWeaponSetReticleStyle req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(r->cur_gun),
                .reticleTypeIndex = sidx,
            };
            (void)ui_ipc_send_weapon_set_reticle_style(&req);
            return;
        }
        if(idx == 4U && gun != NULL) { /* Color */
            uint8_t maxc = r->color_count ? r->color_count : 10U;
            uint8_t cidx = (key == LV_KEY_UP)
                               ? (uint8_t)(gun->color % maxc + 1U)
                               : (uint8_t)((gun->color + maxc - 2U) % maxc + 1U);
            UiRequestWeaponSetReticleColor req = {
                .videoChannel = 0U,
                .weaponIndex = ui_idx_to_proto(r->cur_gun),
                .reticleColorIndex = cidx,
            };
            (void)ui_ipc_send_weapon_set_reticle_color(&req);
            return;
        }
    }

    if(key != LV_KEY_ENTER) {
        handle_l2_nav(ctx, key);
        return;
    }

    switch(idx) {
    case 0U: { /* Display switch */
        UiRequestSetReticleCommonConfig req = {
            .saveFlag = 0U,
            .showReticle = r->visible ? 0 : 1,
            .rotateReticle = -1,
            .brightnessBall = -1,
            .ballisticSolve = -1,
        };
        (void)ui_ipc_send_set_reticle_common_config(&req);
        break;
    }
    case 1U: { /* Rotary switch */
        UiRequestSetReticleCommonConfig req = {
            .saveFlag = 0U,
            .showReticle = -1,
            .rotateReticle = r->rotate ? 0 : 1,
            .brightnessBall = -1,
            .ballisticSolve = -1,
        };
        (void)ui_ipc_send_set_reticle_common_config(&req);
        break;
    }
    case 2U:
    case 3U:
    case 4U:
        lv_obj_set_state(row, LV_STATE_USER_1, !editing);
        break;
    case 5U: { /* Reset */
        UiRequestWeaponMarkConfigOperate req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(r->cur_gun),
            .opType = 2U,
        };
        r->pending_mark_op = 2U;
        (void)ui_ipc_send_weapon_mark_config_operate(&req);
        break;
    }
    case 6U: /* Add Distance */
        open_distance_editor(ctx, 100, m->reticle_add_dist.root, false);
        break;
    case 7U: /* Save */
        open_reticle_dialog(ctx, BS_RET_DLG_SAVE_ROW, m->reticle_save.root);
        break;
    default:
        break;
    }
}

/*
 * L2 距离行回调：FOCUSED 只更新选中行与标题；ENTER 记录身份锚点并置
 * wait_l3_after_query，发 opType=0 查询该档详情（归零偏移等），
 * 等查询成功响应到达才展开 L3——保证 L3/校准页拿到的是主控最新数据。
 */
static void l2_dist_row_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    uint8_t idx = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || idx >= gun->count) return;

    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_FOCUSED) {
        ctx->reticle_selected_idx = idx;
        bs_menu_view_set_title(m->reticle_title, m->reticle_title_src,
                               sizeof(m->reticle_title_src), "Distance");
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_ENTER) {
        ctx->reticle_selected_idx = idx;
        ctx->state.reticle.active_dist_tag = gun->items[idx].tag_idx;
        ctx->state.reticle.wait_l3_after_query = true;

        UiRequestWeaponOperateShootDistance req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
            .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
            .distanceValue = 0U,
            .opType = 0U,
            .syncMoveReticle = 0U,
        };
        ctx->state.reticle.pending_dist_op = 0U;
        (void)ui_ipc_send_weapon_operate_shoot_distance(&req);
    } else {
        handle_l2_nav(ctx, key);
    }
}

/*
 * L3 单距离操作回调（user_data 0=校准 1=设优先 2=修改 3=删除）：
 * 校准进 L4；设优先发 set_default_shoot_distance；修改开距离编辑器；
 * 删除发 opType=2 并立即退回 L2（列表由删除响应重排）。
 * ESC 退回 L2 并把焦点还给选中距离行（无距离时落到 Add Distance）。
 */
static void l3_distance_row_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_l3_titles[4] = {
        "Zeroing profile", "Set Primacy Distance", "Modify Distance", "Delete Distance"
    };
    if(code == LV_EVENT_FOCUSED && idx < 4U) {
        bs_menu_view_set_title(m->distance_title, m->distance_title_src,
                               sizeof(m->distance_title_src), k_l3_titles[idx]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
    if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    if(key == LV_KEY_ESC) {
        clear_reticle_edit_states(ctx);
        lv_obj_set_hidden(m->distance_container, true);
        lv_obj_set_hidden(m->calibration_container, true);
        bs_menu_relayout(ctx);
        set_selected_distance_editing(ctx, false);
        rebuild_l2_focus(ctx);
        const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
        if(gun != NULL && gun->count > 0U && ctx->reticle_selected_idx < gun->count) {
            (void)ui_focus_obj(m->reticle_dist_rows[ctx->reticle_selected_idx].root);
        } else {
            (void)ui_focus_obj(m->reticle_add_dist.root);
        }
        return;
    }
    if(key != LV_KEY_ENTER) return;

    sync_selected_to_active_tag(ctx);
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&ctx->state.reticle);
    if(gun == NULL || ctx->reticle_selected_idx >= gun->count) return;
    const bs_reticle_dist_t * item = &gun->items[ctx->reticle_selected_idx];

    switch(idx) {
    case 0U:
        show_l4_calibration(ctx);
        break;
    case 1U: {
        UiRequestWeaponSetDefaultShootDistance req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
            .defaultDistanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
        };
        (void)ui_ipc_send_weapon_set_default_shoot_distance(&req);
        break;
    }
    case 2U:
        open_distance_editor(ctx, (int)item->dist, m->dist_modify.root, true);
        break;
    case 3U: {
        UiRequestWeaponOperateShootDistance req = {
            .videoChannel = 0U,
            .weaponIndex = ui_idx_to_proto(ctx->state.reticle.cur_gun),
            .distanceIndex = ui_idx_to_proto(ctx->state.reticle.active_dist_tag),
            .distanceValue = 0U,
            .opType = 2U,
            .syncMoveReticle = 0U,
        };
        ctx->state.reticle.pending_dist_op = 2U;
        (void)ui_ipc_send_weapon_operate_shoot_distance(&req);

        lv_obj_set_hidden(m->distance_container, true);
        lv_obj_set_hidden(m->calibration_container, true);
        bs_menu_relayout(ctx);
        set_selected_distance_editing(ctx, false);
        rebuild_l2_focus(ctx);
        break;
    }
    default:
        break;
    }
}

/*
 * L4 校枪归零回调（user_data 0=X偏移 1=Y偏移 2=清零/重置 3=数字变倍 4=冻结）：
 * X/Y/变倍行 ENTER 进出编辑态，编辑态 UP/DOWN 发步进指令：
 * X/Y 走 send_shoot_pos_move（moveDir 映射见下方行内注释），变倍走
 * video_zoom（direction 1=放大 0=缩小）；清零/重置弹 ZERO_ACTION 选择框；
 * 冻结行 ENTER 翻转 freeze_video_input。ESC 发 moveDir=-1 退出校准态回 L3。
 */
static void l4_calibration_row_cb(lv_event_t * e)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    lv_obj_t * row = lv_event_get_current_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    static const char * const k_l4_titles[5] = {
        "Zero Modify(X)", "Zero Modify(Y)", "Zero Clear/Reset", "Digtal Zoom", "Freeze"
    };
    if(code == LV_EVENT_FOCUSED && idx < 5U) {
        bs_menu_view_set_title(m->calibration_title, m->calibration_title_src,
                               sizeof(m->calibration_title_src), k_l4_titles[idx]);
        return;
    }
    if(code != LV_EVENT_KEY) return;

    uint32_t key = lv_indev_get_key(lv_indev_active());
    bool editing = lv_obj_has_state(row, LV_STATE_USER_1);

    if(key == LV_KEY_ESC) {
        send_shoot_pos_move(ctx, -1); /* -1 = 退出校准 */
        clear_reticle_edit_states(ctx);
        lv_obj_set_hidden(m->calibration_container, true);
        lv_obj_set_hidden(m->l1_windows[1], false);
        lv_obj_set_hidden(m->reticle_container, false);
        lv_obj_set_hidden(m->distance_container, false);
        bs_menu_relayout(ctx);
        set_selected_distance_editing(ctx, true);
        rebuild_l3_focus(ctx, m->dist_calibration.root);
        return;
    }

    if(!editing) {
        if(key == LV_KEY_UP) { (void)ui_focus_next(); return; }
        if(key == LV_KEY_DOWN) { (void)ui_focus_prev(); return; }
    } else if(key == LV_KEY_UP || key == LV_KEY_DOWN) {
        /* 精确遵守线上实测 moveDir：1=Y+/上，2=Y-/下，3=X-/左，4=X+/右 */
        if(idx == 0U) {
            send_shoot_pos_move(ctx, (key == LV_KEY_UP) ? 4 : 3);
        } else if(idx == 1U) {
            send_shoot_pos_move(ctx, (key == LV_KEY_UP) ? 1 : 2);
        } else if(idx == 3U) {
            UiRequestAdjustVideoZoom req = { .direction = (key == LV_KEY_UP) ? 1U : 0U };
            (void)ui_ipc_send_video_zoom(&req);
        }
        return;
    }

    if(key != LV_KEY_ENTER) return;
    if(idx == 0U || idx == 1U || idx == 3U) {
        lv_obj_set_state(row, LV_STATE_USER_1, !editing);
    } else if(idx == 2U) {
        open_reticle_dialog(ctx, BS_RET_DLG_ZERO_ACTION, m->cal_zero_clear.root);
    } else if(idx == 4U) {
        UiRequestFreezeVideoInput req = { .freeze = ctx->state.freeze_on ? 0U : 1U };
        (void)ui_ipc_send_freeze_video_input(&req);
    }
}

/* 绑定分划板全部视图行的按键回调；user_data 编码行下标/按钮身份（1=OK） */
void bs_reticle_ctrl_bind(bs_app_ctx_t * ctx)
{
    if(ctx == NULL) return;
    bs_menu_view_t * m = &ctx->views.menu;
    bs_dialogs_view_t * d = &ctx->views.dialogs;

    sync_gun_and_global_to_ui(ctx);

    lv_obj_add_event_cb(m->row_reticle.root, top_reticle_ballistic_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->row_ballistic.root, top_reticle_ballistic_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);

    lv_obj_t * l2_fixed[8] = {
        m->reticle_visible.root,  m->reticle_rotate.root, m->reticle_profile.root,
        m->reticle_style.root,    m->reticle_color.root,  m->reticle_reset.root,
        m->reticle_add_dist.root, m->reticle_save.root,
    };
    for(uint32_t i = 0; i < 8U; i++) {
        lv_obj_add_event_cb(l2_fixed[i], l2_fixed_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    for(uint32_t i = 0; i < BS_RETICLE_MAX_DIST_ITEMS; i++) {
        lv_obj_add_event_cb(m->reticle_dist_rows[i].root, l2_dist_row_cb,
                            LV_EVENT_ALL, (void *)(uintptr_t)i);
    }

    lv_obj_add_event_cb(m->dist_calibration.root, l3_distance_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->dist_set_primary.root, l3_distance_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->dist_modify.root, l3_distance_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(m->dist_delete.root, l3_distance_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);

    lv_obj_add_event_cb(m->cal_zero_x.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(m->cal_zero_y.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(m->cal_zero_clear.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)2U);
    lv_obj_add_event_cb(m->cal_digital_zoom.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)3U);
    lv_obj_add_event_cb(m->cal_freeze.root, l4_calibration_row_cb, LV_EVENT_ALL, (void *)(uintptr_t)4U);

    lv_obj_add_event_cb(d->save_reticle.ok_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->save_reticle.cancel_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(d->save_changes.ok_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->save_changes.cancel_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
    lv_obj_add_event_cb(d->zero_action.ok_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->zero_action.cancel_btn.root, reticle_dialog_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);

    for(uint32_t i = 0; i < 4U; i++) {
        lv_obj_add_event_cb(d->distance_editor.digits[i].box, dist_editor_digit_cb,
                            LV_EVENT_ALL, (void *)(uintptr_t)i);
    }
    lv_obj_add_event_cb(d->distance_editor.ok_btn.root, dist_editor_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)1U);
    lv_obj_add_event_cb(d->distance_editor.cancel_btn.root, dist_editor_btn_cb, LV_EVENT_ALL, (void *)(uintptr_t)0U);
}

/* ---- 5. IPC 通知与 10 条分划板响应实现 ---- */
/*
 * 用响应里的距离数组整体重建枪内距离列表。tag_idx 重新按位置 i 编号
 * （协议距离身份=列表位置+1）；因距离列表响应不含各档偏移，暂保留旧缓存
 * （可能因删中间项短暂错位），新增档位偏移清零；进入 L3 前必发 opType=0
 * 向主控拉取真值覆写。
 */
static void sync_gun_dist_list(bs_reticle_gun_t * gun, uint8_t count, const ROE_U16 * dists)
{
    if(gun == NULL || (count > 0U && dists == NULL)) return;
    if(count > BS_RETICLE_MAX_DIST_ITEMS) count = BS_RETICLE_MAX_DIST_ITEMS;

    bs_reticle_dist_t old_items[BS_RETICLE_MAX_DIST_ITEMS];
    uint8_t old_count = (gun->count <= BS_RETICLE_MAX_DIST_ITEMS) ? gun->count : BS_RETICLE_MAX_DIST_ITEMS;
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
static bs_reticle_dist_t * ensure_dist_entry(bs_reticle_gun_t * gun, ROE_U8 proto_dist_idx)
{
    if(gun == NULL) return NULL;
    uint8_t idx = proto_idx_to_ui(proto_dist_idx);
    if(idx >= BS_RETICLE_MAX_DIST_ITEMS) return NULL;
    if(idx >= gun->count) gun->count = (uint8_t)(idx + 1U);
    gun->items[idx].tag_idx = idx;
    return &gun->items[idx];
}

/*
 * 分划板总览通知（上电/主控状态变化）：同步枪数/样式数/颜色数与三个
 * 全局开关，把当前枪的优先档距离写入模型。计数为 0 时兜底为 1，
 * 保证后续环形切换的取模运算不除零。
 */
void bs_reticle_on_notify_overall(bs_app_ctx_t * ctx, const UiNotificationReticleOverallInfo * info)
{
    if(ctx == NULL || info == NULL) return;
    bs_reticle_state_t * r = &ctx->state.reticle;

    r->gun_count = info->weaponTypeCount ? info->weaponTypeCount : 1U;
    if(r->gun_count > BS_RETICLE_GUN_COUNT) r->gun_count = BS_RETICLE_GUN_COUNT;
    r->style_count = info->reticleTypeCount ? info->reticleTypeCount : 1U;
    r->color_count = info->colorCount ? info->colorCount : 1U;
    r->visible = (info->displaySwitch != 0U);
    r->rotate = (info->rotateSwitch != 0U);
    r->ballistic = (info->ballisticSwitch != 0U);
    bs_row_switch_set_checked(&ctx->views.menu.row_ballistic, r->ballistic);

    r->cur_gun = proto_idx_to_ui(info->currentWeaponIndex);
    if(r->cur_gun >= BS_RETICLE_GUN_COUNT) r->cur_gun = 0U;

    bs_reticle_gun_t * gun = &r->guns[r->cur_gun];
    gun->default_idx = proto_idx_to_ui(info->defaultDistanceIndex);
    if(gun->default_idx >= BS_RETICLE_MAX_DIST_ITEMS) gun->default_idx = 0U;
    if(gun->count == 0U) gun->count = 1U;
    if(gun->default_idx >= gun->count) gun->count = (uint8_t)(gun->default_idx + 1U);
    if(gun->count > BS_RETICLE_MAX_DIST_ITEMS) gun->count = BS_RETICLE_MAX_DIST_ITEMS;

    gun->items[gun->default_idx].tag_idx = gun->default_idx;
    gun->items[gun->default_idx].dist = info->defaultDistance;
    bs_status_bar_update_reticle_summary(&ctx->views.status_bar, &ctx->state);
}

/* common_config 响应：回填显隐/旋转/弹道解算当前值；开关改动计入 dirty */
ROE_S32 bs_reticle_on_rsp_common_config(const UiResponseSetReticleCommonConfig * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0) return ROE_FAILURE;
    bs_reticle_state_t * r = &ctx->state.reticle;

    r->visible = (res->currentShowReticle != 0U);
    r->rotate = (res->currentRotateReticle != 0U);
    r->ballistic = (res->currentBallisticSolve != 0U);
    bs_row_switch_set_checked(&ctx->views.menu.row_ballistic, r->ballistic);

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
ROE_S32 bs_reticle_on_rsp_mark_config_operate(const UiResponseWeaponMarkConfigOperate * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0) return ROE_FAILURE;
    if(res->videoChannel != 0U) return ROE_SUCCESS;

    bs_reticle_state_t * r = &ctx->state.reticle;
    r->default_gun = proto_idx_to_ui(res->defaultWeaponIndex);
    r->cur_gun = proto_idx_to_ui(res->weaponIndex);
    if(r->default_gun >= BS_RETICLE_GUN_COUNT || r->cur_gun >= BS_RETICLE_GUN_COUNT) {
        UI_LOG_WARN("[RETICLE][RSP][3.62] invalid weapon index default:%u current:%u",
                    (unsigned)res->defaultWeaponIndex, (unsigned)res->weaponIndex);
        return ROE_FAILURE;
    }

    bs_reticle_gun_t * gun = &r->guns[r->cur_gun];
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
ROE_S32 bs_reticle_on_rsp_set_style(const UiResponseWeaponSetReticleStyle * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun = proto_idx_to_ui(res->weaponIndex);
    if(gun >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;
    ctx->state.reticle.guns[gun].style = res->reticleTypeIndex;
    ctx->state.reticle.dirty = true;
    reload_reticle_from_state(ctx);
    return ROE_SUCCESS;
}

/* set_color 响应：同 set_style，回填颜色 */
ROE_S32 bs_reticle_on_rsp_set_color(const UiResponseWeaponSetReticleColor * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun = proto_idx_to_ui(res->weaponIndex);
    if(gun >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;
    ctx->state.reticle.guns[gun].color = res->reticleColorIndex;
    ctx->state.reticle.dirty = true;
    reload_reticle_from_state(ctx);
    return ROE_SUCCESS;
}

/* 亮度响应：本产品 UI 未提供亮度编辑行，无状态可回填，仅校验 result */
ROE_S32 bs_reticle_on_rsp_set_brightness(const UiResponseWeaponSetReticleBrightness * res)
{
    return (res != NULL && res->result == 0) ? ROE_SUCCESS : ROE_FAILURE;
}

/*
 * set_default_shoot_distance 响应（L3“设优先”）：回填优先档下标及该档
 * 距离与全套归零偏移（default* 字段），置 dirty 并刷新校准页显示。
 */
ROE_S32 bs_reticle_on_rsp_set_default_distance(const UiResponseWeaponSetDefaultShootDistance * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;

    bs_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    gun->default_idx = proto_idx_to_ui(res->defaultDistanceIndex);
    bs_reticle_dist_t * e = ensure_dist_entry(gun, res->defaultDistanceIndex);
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
ROE_S32 bs_reticle_on_rsp_operate_distance(const UiResponseWeaponOperateShootDistance * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;

    bs_reticle_state_t * r = &ctx->state.reticle;
    bs_reticle_gun_t * gun = &r->guns[gun_idx];
    uint8_t dist_op = r->pending_dist_op;
    r->pending_dist_op = 0xFFU;
    uint8_t op_tag = proto_idx_to_ui(res->distanceIndex);

    uint16_t cur_dist = (op_tag < res->shootDistanceCount && op_tag < BS_RETICLE_MAX_DIST_ITEMS)
                            ? res->shootDistances[op_tag]
                            : res->distanceValue;

    if(dist_op == 0U) {
        bs_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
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
        bs_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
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
ROE_S32 bs_reticle_on_rsp_set_shoot_position(const UiResponseWeaponSetShootPosition * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;

    bs_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    bs_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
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
ROE_S32 bs_reticle_on_rsp_set_shoot_zero(const UiResponseWeaponSetShootZero * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
    if(ctx == NULL || res == NULL || res->result != 0 || res->videoChannel != 0U) return ROE_FAILURE;
    uint8_t gun_idx = proto_idx_to_ui(res->weaponIndex);
    if(gun_idx >= BS_RETICLE_GUN_COUNT) return ROE_FAILURE;

    bs_reticle_gun_t * gun = &ctx->state.reticle.guns[gun_idx];
    bs_reticle_dist_t * e = ensure_dist_entry(gun, res->distanceIndex);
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
ROE_S32 bs_reticle_on_rsp_save_config(const UiResponseWeaponSaveConfig * res)
{
    bs_app_ctx_t * ctx = bs_app_ctx();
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
        bs_menu_focus_top_page(ctx, 1U, ctx->views.menu.row_reticle.root);
    }
    ctx->state.reticle.save_pending = 0U;
    return ROE_SUCCESS;
}
