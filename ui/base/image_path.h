#ifndef UI_BASE_IMAGE_PATH_H
#define UI_BASE_IMAGE_PATH_H

#ifdef __cplusplus
extern "C" {
#endif

/* 真机图片目录的唯一编译期默认值；模拟器在启动期通过 ui_image_path_init() 重定向。 */
#ifndef IMAGES_PATH
#define IMAGES_PATH "A:./assets/images/"
#endif

void ui_images_set_path(const char * path);
const char * ui_images_get_path(void);
void ui_image_path_init(const char * path);

#ifdef __cplusplus
}
#endif

#endif /* UI_BASE_IMAGE_PATH_H */
