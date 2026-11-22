/*
 * bs7535 多语言目录接口：向公共 i18n 引擎提供本产品静态 catalog
 * （源码原文 -> 规范 key 映射表 + 内置英文回退包）。
 */
#ifndef BS7535_I18N_CATALOG_H
#define BS7535_I18N_CATALOG_H

#include "ui/kit/i18n.h"

#ifdef __cplusplus
extern "C" {
#endif

const ui_i18n_catalog_t * bs_i18n_get_catalog(void);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_I18N_CATALOG_H */
