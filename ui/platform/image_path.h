//
// 运行期图片目录（与字体路径 app_args.fonts_path 对应的机制）。
//
// 背景：图片路径写在 IMAGES_PATH 宏里，调用点是编译期字符串拼接
//   lv_image_set_src(obj, IMAGES_PATH "SD.png");
// 这种写法无法直接换成运行期变量，而全工程有几百处拼接、外加一批用拼接结果做
// 静态初始化的菜单图标表（submodel.c），逐个改调用点代价很大。
//
// 这里的做法：不改任何调用点，改为包装 LVGL stdio('A:') 驱动的 open 回调，
// 把落在 images 目录里的请求重定向到运行期指定的目录。字体走 fonts/ 目录，
// 不会被重定向。默认不传参数时行为与原来完全一致。
//

#ifndef UI_PLATFORM_IMAGE_PATH_H
#define UI_PLATFORM_IMAGE_PATH_H

#ifdef __cplusplus
extern "C" {
#endif

/* 图片目录的唯一编译期默认值，三个产品共用（与字体默认 ./assets/fonts/ 对应）。
 *
 * 注意这个宏删不得：全工程几百处 lv_image_set_src(obj, IMAGES_PATH "x.png")
 * 靠它做编译期字符串拼接。能做到的是「只有这一处定义」——各产品 ui.h 不再
 * 各自 #define，CMake 也不再按平台/产品下发 UI_IMAGES_PATH。
 * 真机就用这个相对路径；模拟器由 app_args.images_path 在启动时覆盖成产品目录。 */
#ifndef IMAGES_PATH
#define IMAGES_PATH "A:./assets/images/"
#endif

/* 设置运行期图片目录，例如 "./assets/images_bs7535/"。
 * 末尾的 '/' 可省略，会补上。传 NULL / 空串 = 恢复编译期默认路径。 */
void ui_images_set_path(const char * path);

/* 当前覆盖目录；未覆盖时返回 NULL。 */
const char * ui_images_get_path(void);

/* 安装重定向并设置目录。必须在 lv_init() 之后、任何图片加载之前调用；
 * path 传 NULL 也会安装钩子（便于之后再 set），但不改变默认行为。 */
void ui_image_path_init(const char * path);

#ifdef __cplusplus
}
#endif

#endif /* UI_PLATFORM_IMAGE_PATH_H */
