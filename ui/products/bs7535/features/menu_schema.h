/*
 * menu_schema.h —— BS7535 方案A 全菜单页与动态行模型声明真源。
 */
#ifndef BS7535_MENU_SCHEMA_H
#define BS7535_MENU_SCHEMA_H

#include "ui/products/bs7535/features/bs_features.h"
#include "ui/products/bs7535/views/bs_icons.h"
#include "ui/products/bs7535/views/drawer_view.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t      cmd_id;
    bs_icon_id_t  icon;
    bs_row_kind_t kind;
    char          label[64];
    char          value[64];
    bool          sw_checked;
    bool          indented;
} bs_drawer_item_t;

typedef struct {
    bs_icon_id_t     icon;
    char             title[64];
    char             tag[24];
    bs_menu_page_t   parent_page;
    bs_drawer_item_t items[BS_DRAWER_MAX_ROWS];
    uint8_t          item_count;
} bs_page_model_t;

/* 构建指定抽屉页当前可见行模型（含 DeviceAbility 硬件裁剪与动态距离表） */
void bs_menu_build_page_model(const bs_state_t * st, bs_menu_page_t page, bs_page_model_t * out);

/* 分派当前选中行动作（M 键：切换开关/进子页/进入或确认LOCK编辑/触发动作） */
bool bs_menu_dispatch_enter(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                            bs_row_kind_t kind, bool entering_lock);
/* 分派行内步进调节（LOCK 状态下 +1/-1 键） */
void bs_menu_dispatch_step(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id, int delta);
/* 分派 ESC 退出前清理或快照还原 */
void bs_menu_dispatch_cancel_lock(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id);

/* 四大域子处理器接口（分别实现在对应 ctrl.c） */
void bs_isp_lrf_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                     bool is_step, int delta, bool is_lock_enter, bool is_cancel);
void bs_ir_compass_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                        bool is_step, int delta, bool is_lock_enter, bool is_cancel);
void bs_settings_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                      bool is_step, int delta, bool is_lock_enter, bool is_cancel);
bool bs_reticle_exec(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                     bool is_step, int delta, bool is_lock_enter);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_MENU_SCHEMA_H */
