/*
 * zk1756 多语言目录接口：向公共 i18n 引擎提供本产品静态 catalog
 * （源码原文 -> 规范 key 映射表 + 内置英文回退包）。
 */
#ifndef ZK1756_I18N_CATALOG_H
#define ZK1756_I18N_CATALOG_H

#include "ui/kit/i18n.h"

#ifdef __cplusplus
extern "C" {
#endif

const ui_i18n_catalog_t * zk_i18n_get_catalog(void);

#ifdef __cplusplus
}
#endif

#endif /* ZK1756_I18N_CATALOG_H */
