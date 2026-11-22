#include "ui/base/image_path.h"
#include "ui/base/log.h"

#include "lvgl/lvgl.h"

#include <stdio.h>
#include <string.h>

static char s_images_path[512];
static int s_hooked;
static void * (*s_orig_open)(lv_fs_drv_t * drv, const char * path, lv_fs_mode_t mode);

void ui_images_set_path(const char * path)
{
    if(path == NULL || path[0] == '\0') {
        s_images_path[0] = '\0';
        return;
    }

    int written = snprintf(s_images_path, sizeof(s_images_path), "%s", path);
    if(written < 0 || (size_t)written >= sizeof(s_images_path)) {
        UI_LOG_WARN("[IMG][DROP] image path too long, keeping default");
        s_images_path[0] = '\0';
        return;
    }

    size_t len = strlen(s_images_path);
    if(len > 0U && s_images_path[len - 1U] != '/' && s_images_path[len - 1U] != '\\' &&
       len + 1U < sizeof(s_images_path)) {
        s_images_path[len] = '/';
        s_images_path[len + 1U] = '\0';
    }
}

const char * ui_images_get_path(void)
{
    return s_images_path[0] != '\0' ? s_images_path : NULL;
}

static const char * path_basename(const char * path)
{
    const char * base = path;
    for(const char * p = path; *p != '\0'; p++) {
        if(*p == '/' || *p == '\\') base = p + 1;
    }
    return base;
}

static void * image_open_redirect(lv_fs_drv_t * drv, const char * path, lv_fs_mode_t mode)
{
    if(s_images_path[0] != '\0' && path != NULL && mode == LV_FS_MODE_RD &&
       (strstr(path, "images/") != NULL || strstr(path, "images\\") != NULL)) {
        const char * name = path_basename(path);
        char redirected[640];
        int written = snprintf(redirected, sizeof(redirected), "%s%s", s_images_path, name);
        if(written > 0 && (size_t)written < sizeof(redirected)) {
            return s_orig_open(drv, redirected, mode);
        }
        UI_LOG_WARN("[IMG][DROP] redirected path too long: %s%s", s_images_path, name);
    }
    return s_orig_open(drv, path, mode);
}

void ui_image_path_init(const char * path)
{
    ui_images_set_path(path);

    if(s_hooked) return;

    lv_fs_drv_t * drv = lv_fs_get_drv(LV_FS_STDIO_LETTER);
    if(drv == NULL || drv->open_cb == NULL) {
        UI_LOG_WARN("[IMG] stdio fs driver not ready; image path override unavailable");
        return;
    }

    s_orig_open = drv->open_cb;
    drv->open_cb = image_open_redirect;
    s_hooked = 1;

    if(s_images_path[0] != '\0') {
        UI_LOG_USER("[IMG] image directory overridden: %s", s_images_path);
    }
}
