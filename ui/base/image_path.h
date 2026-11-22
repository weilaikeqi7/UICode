/*
 * Layer 1 基础层：图片资源目录的运行期重定向接口（实现在 image_path.c）。
 * 各界面代码引用图片时使用编译期固定路径（IMAGES_PATH），本模块通过钩住
 * LVGL stdio 文件驱动的 open 回调，在打开瞬间把图片路径改写到覆盖目录，
 * 使模拟器/测试无需重编译即可换用另一套图片资源。
 * 由宿主入口（linux_main.c / sim_main.c）在启动时调用 ui_image_path_init()。
 */
#ifndef UI_BASE_IMAGE_PATH_H
#define UI_BASE_IMAGE_PATH_H

#ifdef __cplusplus
extern "C" {
#endif

/* 真机图片目录的唯一编译期默认值；模拟器在启动期通过 ui_image_path_init() 重定向。 */
#ifndef IMAGES_PATH
#define IMAGES_PATH "A:./assets/images/"
#endif

/* 设置覆盖目录（仅 UI 线程调用）：path 必须是不带 "A:" 盘符的原生文件系统路径
 * （open_cb 运行在 LVGL 剥离盘符之后直接传给 fopen），覆盖目录须为扁平结构（按文件名匹配）。
 * 内部缓冲 512 字节（含 NUL）：无末尾分隔符时自动补 '/'（需留 1 字节余量，即不含尾 '/' 时有效上限 510 字节）；
 * NULL/空串/超长（>=512 字节）表示取消覆盖，恢复默认路径。 */
void ui_images_set_path(const char * path);
/* 返回当前覆盖目录（仅 UI 线程调用）；未设置覆盖时返回 NULL。 */
const char * ui_images_get_path(void);
/* 启动时一次性调用（仅 UI 线程调用）：设置覆盖目录（path 约束同 ui_images_set_path）
 * 并安装 open 钩子（幂等，钩子只装一次）。需在 lv_init() 之后调用，否则 stdio 驱动尚未注册。 */
void ui_image_path_init(const char * path);

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_IMAGE_PATH_H */
