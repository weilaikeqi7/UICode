/*
 * font_loader —— 表驱动 FreeType 字体加载器（Layer 3 公共 UI 工具包）。
 *
 * 职责：按产品提供的静态字体规格表（ui_font_spec_t 数组），从字体目录批量
 * 创建 FreeType 字体并写入产品的全局 lv_font_t* 槽位；每条规格支持
 * 主字体 + 两级 fallback 链（缺字形时沿链回退，覆盖多语言字符集）。
 * 任一字体文件缺失都自动降级，槽位绝不为 NULL（最坏为 LV_FONT_DEFAULT）。
 *
 * 对外 API：ui_font_loader_init（幂等）/ ui_font_loader_deinit（链式安全释放）。
 *
 * 产品层用法：products/<name>/resources/font_table.c 定义 s_font_specs 静态表
 * （target 指向本产品的字号槽位），product_descriptor 在初始化时调用 init、
 * 退出时调用 deinit。三产品各自独立表，互不影响。
 *
 * 所有权：FreeType 字体对象由本模块创建/销毁；specs 表与 target 槽位归产品所有，
 * deinit 只释放字体并把槽位置 NULL，不 free 表本身。
 *
 * 线程约束：FreeType/LVGL 非线程安全，init/deinit 只能在 UI 线程调用，
 * 且须在任何控件使用这些字体之前 init、所有控件销毁之后 deinit。
 */
#ifndef UI_KIT_FONT_LOADER_H
#define UI_KIT_FONT_LOADER_H

#include "lvgl/lvgl.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 声明式字体规格：支持主字体 + 最多两级 fallback 链（如 Inter -> MiSans -> MiSansArabic）。 */
typedef struct {
    lv_font_t ** target;       /* 产品全局字体指针槽位；加载结果写这里，deinit 置 NULL */
    const char * primary_file; /* 以下均为相对字体目录的文件名，NULL/空串表示该级省略 */
    const char * fallback_1;
    const char * fallback_2;
    uint16_t     size;
} ui_font_spec_t;

/* 幂等初始化字体表；单级缺失会跳过继续串联其余字体，仅整条主/备链全失败时降级至 LV_FONT_DEFAULT，
 * 保证每个有效槽位 *specs[i].target 不为 NULL。
 * dir_path 可为 NULL 或空串（回落 "./assets/fonts/"）且自动剥离 "A:" 盘符前缀；
 * 首次 init 前调用方须确保 *specs[i].target 为 NULL（非 NULL 槽位按幂等跳过）。 */
void ui_font_loader_init(const char * dir_path, const ui_font_spec_t * specs, size_t count);

/* 安全链式释放全部 FreeType 字体对象（永不释放 LV_FONT_DEFAULT），并将指针置 NULL。 */
void ui_font_loader_deinit(const ui_font_spec_t * specs, size_t count);

#ifdef __cplusplus
}
#endif

#endif /* UI_KIT_FONT_LOADER_H */
