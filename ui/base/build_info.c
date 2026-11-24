#include "ui/base/build_info.h"

/* 构建期生成，位于 <构建目录>/gen/ui_build/，靠 -I 该目录命中。
 * 用 __has_include 探测，保证脱离构建系统的裸编译（IDE/clangd 索引）不报错。 */
#if defined(__has_include)
#  if __has_include("build_time_gen.h")
#    include "build_time_gen.h"
#  endif
#else
#  include "build_time_gen.h"
#endif

#ifndef UI_BUILD_TIME
#define UI_BUILD_TIME "unknown"
#endif

#include "ui/base/log.h"

const char * ui_build_time(void)
{
    return UI_BUILD_TIME;
}

void ui_build_info_log(void)
{
    UI_LOG_INFO("[UI][BUILD] compiled at %s", UI_BUILD_TIME);
}
