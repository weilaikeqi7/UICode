/*
 * font_loader 实现：单字体加载 -> fallback 链组装 -> 幂等初始化/链式销毁。
 * 组件职责/API/所有权/线程约束见 font_loader.h 文件头。
 * 降级策略：单个文件缺失跳过该级不断链；整条链全失败回落 LV_FONT_DEFAULT。
 */
#include "ui/kit/font_loader.h"
#include "ui/base/log.h"

#include <stdio.h>
#include <string.h>

/* 加载单个 TTF 为指定位图字号；失败返回 NULL 并打日志（由上层决定跳级/降级）。 */
static lv_font_t * load_single_font(const char * dir_path, const char * file_name, uint16_t size)
{
    if(dir_path == NULL || file_name == NULL || file_name[0] == '\0' || size == 0U) {
        return NULL;
    }

    char full_path[1024];
    size_t dir_len = strlen(dir_path);
    const char * sep = "";
    if(dir_len > 0U && dir_path[dir_len - 1U] != '/' && dir_path[dir_len - 1U] != '\\') {
        sep = "/";
    }

    int written = snprintf(full_path, sizeof(full_path), "%s%s%s", dir_path, sep, file_name);
    if(written < 0 || (size_t)written >= sizeof(full_path)) { /* snprintf 返回欲写长度，>= 容量即被截断，截断路径必然打不开 */
        UI_LOG_ERROR("[FONT][DROP] path too long: %s%s%s", dir_path, sep, file_name);
        return NULL;
    }

    /* BITMAP 模式在渲染时按需栅格化并 LRU 缓存字形；选 BITMAP 因工程未启用 LV_USE_VECTOR_GRAPHIC 且目标机无矢量 GPU */
    lv_font_t * font = lv_freetype_font_create(full_path,
                                               LV_FREETYPE_FONT_RENDER_MODE_BITMAP,
                                               size,
                                               LV_FREETYPE_FONT_STYLE_NORMAL);
    if(font == NULL) {
        UI_LOG_WARN("[FONT][DROP] failed to load: %s (size=%u)", full_path, (unsigned)size);
    }
    return font;
}

/* 组装最多 3 级 fallback 链：主字体 -> fallback_1 -> fallback_2。
 * 缺失/加载失败的级直接跳过（链不断），全部失败返回 LV_FONT_DEFAULT 保证非 NULL。 */
static lv_font_t * build_font_chain(const char * dir_path, const ui_font_spec_t * spec)
{
    const char * files[3] = {spec->primary_file, spec->fallback_1, spec->fallback_2};
    lv_font_t * head = NULL;
    lv_font_t * tail = NULL;

    for(int i = 0; i < 3; i++) {
        if(files[i] == NULL || files[i][0] == '\0') continue;
        lv_font_t * f = load_single_font(dir_path, files[i], spec->size);
        if(f == NULL) continue;
        if(head == NULL) {
            head = f;
            tail = f;
        } else {
            tail->fallback = f;
            tail = f;
        }
    }

    if(head != NULL) return head;
    return (lv_font_t *)LV_FONT_DEFAULT; /* 去 const：LV_FONT_DEFAULT 是 const 内建字体，槽位类型为非 const 指针 */
}

/* 沿 fallback 链逐个销毁。先取 next 并断开 fallback 再 delete，
 * 避免释放后仍访问已 freed 节点；遇 LV_FONT_DEFAULT 立即停（内建静态字体不可释放）。 */
static void delete_font_chain(lv_font_t ** slot)
{
    if(slot == NULL) return;
    lv_font_t * cur = *slot;
    while(cur != NULL && cur != LV_FONT_DEFAULT) {
        lv_font_t * next = (lv_font_t *)cur->fallback;
        cur->fallback = NULL;
        lv_freetype_font_delete(cur);
        cur = next;
    }
    *slot = NULL;
}

void ui_font_loader_init(const char * dir_path, const ui_font_spec_t * specs, size_t count)
{
    if(specs == NULL || count == 0U) return;
    const char * path = (dir_path != NULL && dir_path[0] != '\0') ? dir_path : "./assets/fonts/";
    if((path[0] == 'A' || path[0] == 'a') && path[1] == ':') path += 2; /* 兼容调用方误传 LVGL fs 路径：剥掉盘符 "A:"，FreeType 走原生 stdio */

    for(size_t i = 0; i < count; i++) {
        if(specs[i].target == NULL) continue;
        if(*specs[i].target != NULL) continue; /* 幂等保护，避免重复加载泄漏 */
        *specs[i].target = build_font_chain(path, &specs[i]);
    }
}

void ui_font_loader_deinit(const ui_font_spec_t * specs, size_t count)
{
    if(specs == NULL || count == 0U) return;
    for(size_t i = 0; i < count; i++) {
        delete_font_chain(specs[i].target);
    }
}
