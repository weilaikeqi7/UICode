/*
 * Layer 3b 模拟器专用：把 LVGL 控件树导成 JSON，供控制器核对位置/大小。
 * ---------------------------------------------------------------------------
 * 只认识 LVGL 与 ui/base，不认识任何产品（arch_guard Layer 3b 约束）；
 * 产品私有状态请走 ui_sim_hooks_t::state_json。
 *
 * 坐标语义：绝对坐标（相对 root 的左上角），与 lv_obj_get_coords 一致，
 * 已含 scroll 位移，所以控制器可以直接拿来做「是否在画布内」判定。
 * rx/ry 是相对父节点的偏移，用来单独检查父容器包含关系。
 */
#include "ui/app/sim_geo_dump.h"

#include "lvgl/lvgl.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIM_GEO_MAX_DEPTH 14
#define SIM_GEO_MAX_NODES 4000

typedef struct {
    char * buf;
    size_t cap;
    size_t len;
    bool ovf;
} sim_writer_t;

static void w_raw(sim_writer_t * w, const char * s, size_t n)
{
    if(w->ovf) return;
    if(w->len + n >= w->cap) {
        w->ovf = true;
        return;
    }
    memcpy(w->buf + w->len, s, n);
    w->len += n;
    w->buf[w->len] = '\0';
}

static void w_str(sim_writer_t * w, const char * s)
{
    if(s == NULL) s = "";
    w_raw(w, s, strlen(s));
}

static void w_fmt(sim_writer_t * w, const char * fmt, ...)
{
    char tmp[96];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if(n <= 0) return;
    size_t len = (size_t)n < sizeof(tmp) ? (size_t)n : sizeof(tmp) - 1U;
    w_raw(w, tmp, len);
}

/* JSON 字符串：转义引号/反斜杠/控制字符，UTF-8 原样透传。 */
static void w_json_string(sim_writer_t * w, const char * s)
{
    if(s == NULL) s = "";
    w_raw(w, "\"", 1U);
    for(const unsigned char * p = (const unsigned char *)s; *p != 0; p++) {
        unsigned char c = *p;
        if(c == '"' || c == '\\') {
            char esc[2];
            esc[0] = '\\';
            esc[1] = (char)c;
            w_raw(w, esc, 2U);
        } else if(c < 0x20U) {
            w_fmt(w, "\\u%04x", (unsigned)c);
        } else {
            w_raw(w, (const char *)&c, 1U);
        }
    }
    w_raw(w, "\"", 1U);
}

/* 类名打表：LVGL 没有公开的 class->name（lv_obj_class_get_name 不存在）。 */
typedef struct {
    const lv_obj_class_t * cls;
    const char * name;
} sim_geo_class_t;

static const sim_geo_class_t k_classes[] = {
    { &lv_label_class, "label" },
    { &lv_image_class, "image" },
};

static const char * class_name(const lv_obj_t * obj)
{
    for(size_t i = 0; i < sizeof(k_classes) / sizeof(k_classes[0]); i++) {
        if(lv_obj_check_type(obj, k_classes[i].cls)) return k_classes[i].name;
    }
    return "obj";
}

static unsigned s_budget;

static void walk_node(sim_writer_t * w, lv_obj_t * obj, const char * parent_path, int32_t idx,
                      const lv_area_t * parent_coords, int depth)
{
    if(obj == NULL || depth > SIM_GEO_MAX_DEPTH || s_budget == 0U) return;
    s_budget--;

    lv_area_t coords;
    lv_obj_get_coords(obj, &coords);
    (void)idx;
    int32_t x = coords.x1;
    int32_t y = coords.y1;
    int32_t nw = coords.x2 - coords.x1 + 1;
    int32_t nh = coords.y2 - coords.y1 + 1;
    int32_t rx = parent_coords != NULL ? x - parent_coords->x1 : x;
    int32_t ry = parent_coords != NULL ? y - parent_coords->y1 : y;

    w_str(w, "{\"p\":");
    w_json_string(w, parent_path);
    w_str(w, ",\"cls\":");
    w_json_string(w, class_name(obj));
    w_fmt(w, ",\"x\":%ld,\"y\":%ld,\"w\":%ld,\"h\":%ld,\"rx\":%ld,\"ry\":%ld",
          (long)x, (long)y, (long)nw, (long)nh, (long)rx, (long)ry);
    if(!lv_obj_is_visible(obj)) w_str(w, ",\"hidden\":true");
    if(lv_obj_check_type(obj, &lv_label_class)) {
        const char * text = lv_label_get_text(obj);
        w_str(w, ",\"text\":");
        w_json_string(w, text != NULL ? text : "");
    }

    uint32_t kids = lv_obj_get_child_count(obj);
    if(kids > 0U && depth < SIM_GEO_MAX_DEPTH) {
        w_str(w, ",\"kids\":[");
        bool first = true;
        for(uint32_t i = 0; i < kids; i++) {
            char child_path[64];
            int n = snprintf(child_path, sizeof(child_path), "%s/%u", parent_path, (unsigned)i);
            if(n < 0) break;
            if(!first) w_str(w, ",");
            first = false;
            walk_node(w, lv_obj_get_child(obj, (int32_t)i), child_path, (int32_t)i, &coords, depth + 1);
            if(s_budget == 0U) break;
        }
        w_str(w, "]");
    }
    w_str(w, "}");
}

static void dump_root(sim_writer_t * w, const char * name, lv_obj_t * root, bool * first_root)
{
    if(root == NULL) return;
    lv_area_t coords;
    lv_obj_get_coords(root, &coords);
    if(!*first_root) w_str(w, ",");
    *first_root = false;
    w_str(w, "{\"name\":");
    w_json_string(w, name);
    w_fmt(w, ",\"x\":%ld,\"y\":%ld,\"w\":%ld,\"h\":%ld,\"nodes\":[",
          (long)coords.x1, (long)coords.y1,
          (long)(coords.x2 - coords.x1 + 1), (long)(coords.y2 - coords.y1 + 1));
    uint32_t kids = lv_obj_get_child_count(root);
    for(uint32_t i = 0; i < kids; i++) {
        char path[32];
        int n = snprintf(path, sizeof(path), "%u", (unsigned)i);
        if(n < 0) break;
        if(i > 0U) w_str(w, ",");
        walk_node(w, lv_obj_get_child(root, (int32_t)i), path, (int32_t)i, &coords, 1);
    }
    w_str(w, "]}");
}

size_t ui_sim_geo_dump_json(char * buf, size_t cap)
{
    if(buf == NULL || cap < 64U) return 0U;
    sim_writer_t w;
    w.buf = buf;
    w.cap = cap;
    w.len = 0U;
    w.ovf = false;
    buf[0] = '\0';
    s_budget = SIM_GEO_MAX_NODES;

    w_str(&w, "{\"roots\":[");
    bool first = true;
    dump_root(&w, "screen", lv_screen_active(), &first);
    dump_root(&w, "top", lv_layer_top(), &first);
    dump_root(&w, "sys", lv_layer_sys(), &first);
    w_str(&w, "],\"nodes_used\":");
    w_fmt(&w, "%u}", (unsigned)(SIM_GEO_MAX_NODES - s_budget));

    if(w.ovf) {
        int n = snprintf(buf, cap, "{\"error\":\"geo dump overflow\",\"bytes\":%lu}",
                         (unsigned long)(SIM_GEO_MAX_NODES - s_budget));
        if(n < 0) return 0U;
        return (size_t)n < cap ? (size_t)n : cap - 1U;
    }
    return w.len;
}

/* --geo-dump：把同一份 JSON 落盘。用堆上 512KB 缓冲，避免再吃一份静态 BSS。 */
int ui_sim_geo_dump_to_file(const char * path)
{
    if(path == NULL) return -1;
    size_t cap = 512U * 1024U;
    char * buf = (char *)malloc(cap);
    if(buf == NULL) return -1;
    size_t len = ui_sim_geo_dump_json(buf, cap);
    int written = -1;
    if(len > 0U) {
        FILE * fp = fopen(path, "wb");
        if(fp != NULL) {
            size_t n = fwrite(buf, 1U, len, fp);
            if(n == len) written = (int)len;
            (void)fclose(fp);
        }
    }
    free(buf);
    return written;
}
