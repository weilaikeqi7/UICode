/*
 * i18n_catalog.h —— rg26c 内置多语言词条目录
 *
 * 提供产品级 ui_i18n_catalog_t（中文源键 → k000..kNNN 键 ID →
 * 中/英/俄/阿四语内置译文 + 各语言复数规则），产品装配时交给
 * ui/kit/i18n 注册；外挂 lang/ 下的 .txt 语言包可运行时覆盖内置译文。
 */
#ifndef RG26C_I18N_CATALOG_H
#define RG26C_I18N_CATALOG_H

#include "ui/kit/i18n.h"

#ifdef __cplusplus
extern "C" {
#endif

const ui_i18n_catalog_t * rg_i18n_get_catalog(void);

#ifdef __cplusplus
}
#endif

#endif /* RG26C_I18N_CATALOG_H */
