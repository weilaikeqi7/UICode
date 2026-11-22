/*
 * Layer 1 基础层：图片目录运行期重定向的实现。
 * 原理：界面代码里的图片路径是编译期写死的（如 "A:./assets/images/x.bin"），
 * 无法逐个改调用点；因此替换 LVGL stdio 驱动的 open_cb，在文件打开瞬间
 * 把含 "images/" 的只读路径改写为 覆盖目录 + 文件名。字体/语言包等其它
 * 资源路径不受影响。所有调用均发生在 UI 主线程（LVGL 文件系统回调上下文）。
 */
#include "ui/base/image_path.h"
#include "ui/base/log.h"

#include "lvgl/lvgl.h"

#include <stdio.h>
#include <string.h>

static char s_images_path[512];
/* 钩子安装标志：open_cb 只能替换一次，重复安装会把自身记为原始回调导致无限递归。 */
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
    /* 统一补末尾 '/'，后续拼接文件名时无需再判断分隔符。 */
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

/* stdio 驱动 open 钩子：仅拦截含 "images/"（或反斜杠变体）的只读打开，
 * 其余路径原样透传，保证字体/语言包/写操作不受影响。 */
static void * image_open_redirect(lv_fs_drv_t * drv, const char * path, lv_fs_mode_t mode)
{
    if(s_images_path[0] != '\0' && path != NULL && mode == LV_FS_MODE_RD &&
       (strstr(path, "images/") != NULL || strstr(path, "images\\") != NULL)) {
        /* 只取文件名拼接：覆盖目录是扁平结构，不保留原子目录层级。 */
        const char * name = path_basename(path);
        /* 640 = 覆盖目录上限 512 + 文件名余量，超长则放弃重定向走原路径。 */
        char redirected[640];
        int written = snprintf(redirected, sizeof(redirected), "%s%s", s_images_path, name);
        if(written > 0 && (size_t)written < sizeof(redirected)) {
            return s_orig_open(drv, redirected, mode);
        }
        UI_LOG_WARN("[IMG][DROP] redirected path too long: %s%s", s_images_path, name);
    }
    return s_orig_open(drv, path, mode);
}

/* 启动期安装重定向钩子。必须在 lv_init() 之后调用（stdio 驱动 'A' 由
 * LVGL 初始化注册）；可重复调用以更换覆盖目录，但钩子只安装一次。 */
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
