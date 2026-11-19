//
// BS7535 多语言业务适配头（委托至共享核心层 LanguageCatalog 与 LanguageManager）
//

#ifndef BS7535_UI_LANGUAGE_H
#define BS7535_UI_LANGUAGE_H

#include "ui/core/language_catalog.h"
#include "ui/core/language_manager.h"
#include <stddef.h>
#include <string.h>

static inline const char * bs7535_language_key(const char * source)
{
    if(source == NULL) return NULL;
    return LanguageCatalog_ResolveKey(source);
}

static inline int bs7535_language_is_english(void)
{
    return LanguageManager_IsSourceLanguage();
}

static inline void bs7535_format_minutes(char * buf, size_t buf_size, int minutes)
{
    LanguageManager_FormatCount(buf, buf_size, "standbyMinutesFormat", minutes, "%d minutes");
}

static inline const char * bs7535_translate_ui(const char * source)
{
    if(source == NULL) return NULL;
    return LanguageManager_TextOr(bs7535_language_key(source), source);
}

static inline const char * bs7535_translate_literal(const char * source)
{
    if(source == NULL) return NULL;
    if(bs7535_language_is_english()) {
        return LanguageManager_TranslateLiteral(source);
    }
    return bs7535_translate_ui(source);
}

static inline const char * bs7535_minutes_format(void)
{
    return LanguageManager_TextOr("standbyMinutesFormat", "%d minutes");
}

#endif
