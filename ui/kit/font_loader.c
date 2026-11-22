#include "ui/kit/font_loader.h"
#include "ui/base/log.h"

#include <stdio.h>
#include <string.h>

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
    if(written < 0 || (size_t)written >= sizeof(full_path)) {
        UI_LOG_ERROR("[FONT][DROP] path too long: %s%s%s", dir_path, sep, file_name);
        return NULL;
    }

    lv_font_t * font = lv_freetype_font_create(full_path,
                                               LV_FREETYPE_FONT_RENDER_MODE_BITMAP,
                                               size,
                                               LV_FREETYPE_FONT_STYLE_NORMAL);
    if(font == NULL) {
        UI_LOG_WARN("[FONT][DROP] failed to load: %s (size=%u)", full_path, (unsigned)size);
    }
    return font;
}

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
    return (lv_font_t *)LV_FONT_DEFAULT;
}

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
    if((path[0] == 'A' || path[0] == 'a') && path[1] == ':') path += 2;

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
