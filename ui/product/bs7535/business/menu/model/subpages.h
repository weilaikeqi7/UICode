//
// 子菜单数据表（P4）
//
// 覆盖 8 个子菜单容器：
//   ui_submenu_lrf           LRF 二级（menu1row1-5）
//   ui_submenu_image_mode          图像模式（rowitem21-29）
//   ui_submenu_standby         待机定时（rowswitch1 / rowitem1 / rowitem2）
//   ui_submenu_compass_calib         罗盘校准二级（rowitem3-5）
//   ui_menu_settings_rows    设置页（settingrow1-6）
//   ui_menu_reticle_rows    分划板二级（reticlerow1-8）
//   ui_menu_distance_rows   分划板三级（distancerow1-4）
//   ui_menu_calibration_rows 分划板四级（calibrationrow1-5）
//
// 行控件由 menu_sub_build() 统一创建，并把结果回填到既有 ui_* 全局变量
// （business 层仍在直接引用这些变量）。
//

#ifndef UI_MENU_SUBPAGES_H
#define UI_MENU_SUBPAGES_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 构建全部子菜单行。必须在 ui_main_page_screen_init() 之后调用
 * （依赖 ui_submenu_lrf / ui_submenu_image_mode / ... 容器已创建），
 * 且在 reticle_feature_init() 之前（分划板业务会引用 reticlerow* 等全局）。
 */
void menu_sub_build_all(void);

/*
 * 语言切换后刷新全部子菜单文字（行原文翻译 + 动态文本重新应用）。
 * 依赖 menu_sub_build_all() 已执行。词条缺失时保持原英文，不报错。
 */
void menu_sub_relocalize(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_MENU_SUBPAGES_H */
