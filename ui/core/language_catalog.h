//
// 统一多语言词条目录与编译期内置英文兜底表（LanguageCatalog）
//
// 职责：
//   1. 维护 UI 源码英文字面量 -> 语言包规范 key 的唯一权威映射表（消除
//      language_manager.c 与各产品 ui_language.h 的重复表）；
//   2. 维护规范 key -> 编译期默认英文文案的内置字典，供语言包稀疏缺失或
//      未加载时安全兜底，避免向界面暴露内部 camelCase 键名；
//   3. 提供 FNV-1a 32-bit 哈希工具函数，供 LanguageManager 与词条表加速查找。
//

#ifndef UI_CORE_LANGUAGE_CATALOG_H
#define UI_CORE_LANGUAGE_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char * ui_source; /* UI 源码中的英文字面量 */
    const char * key;       /* 语言包中的规范键名 */
} language_source_map_t;

typedef struct {
    const char * key;        /* 语言包中的规范键名 */
    const char * default_en; /* 编译期内置英文兜底文案 */
} language_default_entry_t;

/* 计算字符串的 FNV-1a 32-bit 哈希（NULL 安全） */
uint32_t LanguageCatalog_Hash(const char * str);

/*
 * 按 UI 源码中的英文字面量反查语言包规范 key。
 * 未命中时返回 NULL。
 */
const char * LanguageCatalog_KeyFromSource(const char * ui_source);

/*
 * 按 UI 源码中的英文字面量获取对应的规范 key；若未在映射表中命中则原样返回 ui_source。
 */
const char * LanguageCatalog_ResolveKey(const char * ui_source);

/*
 * 按规范 key 获取编译期内置英文兜底文案。
 * 未命中时返回 NULL。
 */
const char * LanguageCatalog_DefaultText(const char * key);

/* 导出映射表及元素数量（供测试与诊断遍历） */
const language_source_map_t * LanguageCatalog_SourceMap(size_t * out_count);
const language_default_entry_t * LanguageCatalog_DefaultEntries(size_t * out_count);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /* UI_CORE_LANGUAGE_CATALOG_H */
