#include "image_path.h"

#include "lvgl/lvgl.h"

#include <stdio.h>
#include <string.h>

static char g_images_path[256];
static int g_hooked;
static void * (*g_orig_open)(lv_fs_drv_t * drv, const char * path, lv_fs_mode_t mode);

void ui_images_set_path(const char * path)
{
    if(path == NULL || path[0] == '\0') {
        g_images_path[0] = '\0';
        return;
    }

    const int written = snprintf(g_images_path, sizeof(g_images_path), "%s", path);
    if(written < 0 || (size_t)written >= sizeof(g_images_path)) {
        LV_LOG_WARN("[IMG][DROP] image path too long, keeping default");
        g_images_path[0] = '\0';
        return;
    }

    /* 允许调用方少写末尾的 '/'。 */
    const size_t len = strlen(g_images_path);
    if(len > 0 && g_images_path[len - 1] != '/' && g_images_path[len - 1] != '\\' &&
       len + 1 < sizeof(g_images_path)) {
        g_images_path[len] = '/';
        g_images_path[len + 1] = '\0';
    }
}

const char * ui_images_get_path(void)
{
    return g_images_path[0] != '\0' ? g_images_path : NULL;
}

static const char * path_basename(const char * path)
{
    const char * base = path;
    for(const char * p = path; *p != '\0'; p++) {
        if(*p == '/' || *p == '\\') base = p + 1;
    }
    return base;
}

/* 只重写图片目录：真机路径形如 ./assets/images/x.png，
 * 模拟器则是 <构建机绝对路径>/images/x.png。两者都含 "images/" 这一段，
 * 取最后一段文件名拼到新目录下即可，其它资源（fonts/ 等）原样放行。 */
static void * image_open_redirect(lv_fs_drv_t * drv, const char * path, lv_fs_mode_t mode)
{
    if(g_images_path[0] != '\0' && path != NULL && mode == LV_FS_MODE_RD &&
       (strstr(path, "images/") != NULL || strstr(path, "images\\") != NULL)) {
        const char * name = path_basename(path);
        char redirected[512];
        const int written = snprintf(redirected, sizeof(redirected), "%s%s", g_images_path, name);
        if(written > 0 && (size_t)written < sizeof(redirected)) {
            return g_orig_open(drv, redirected, mode);
        }
        LV_LOG_WARN("[IMG][DROP] redirected path too long: %s%s", g_images_path, name);
    }
    return g_orig_open(drv, path, mode);
}

void ui_image_path_init(const char * path)
{
    ui_images_set_path(path);

    if(g_hooked) return;

    lv_fs_drv_t * drv = lv_fs_get_drv(LV_FS_STDIO_LETTER);
    if(drv == NULL || drv->open_cb == NULL) {
        LV_LOG_WARN("[IMG] stdio fs driver not ready; image path override unavailable");
        return;
    }

    g_orig_open = drv->open_cb;
    drv->open_cb = image_open_redirect;
    g_hooked = 1;

    if(g_images_path[0] != '\0') {
        LV_LOG_USER("[IMG] image directory overridden: %s", g_images_path);
    }
}
