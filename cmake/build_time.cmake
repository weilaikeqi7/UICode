# 构建时间戳生成器：每次构建重写 <构建目录>/gen/ui_build/build_time_gen.h
#
#   cmake -DUI_BUILD_TIME_OUT=<头文件绝对路径> -P cmake/build_time.cmake
#
# 之所以放在构建期而不是 configure 期：tools/cmake_win_sim.ps1 只在
# build.ninja 缺失时才重新 configure，configure 期写下时间会长期停留在
# 首次构建的时刻。由顶层 CMakeLists.txt 的 ui_build_time 目标每次构建调用。

if(NOT DEFINED UI_BUILD_TIME_OUT OR UI_BUILD_TIME_OUT STREQUAL "")
    message(FATAL_ERROR "UI_BUILD_TIME_OUT is required (-DUI_BUILD_TIME_OUT=<path>)")
endif()

get_filename_component(_ui_build_time_dir "${UI_BUILD_TIME_OUT}" DIRECTORY)
file(MAKE_DIRECTORY "${_ui_build_time_dir}")

string(TIMESTAMP _ui_build_time_now "%Y-%m-%d %H:%M:%S")

# 输出格式必须与 Makefile 中的 printf 规则逐字一致。
file(WRITE "${UI_BUILD_TIME_OUT}"
    "/* 自动生成，勿手改：每次构建重写 */\n"
    "#ifndef UI_BUILD_TIME_GEN_H\n"
    "#define UI_BUILD_TIME_GEN_H\n"
    "#define UI_BUILD_TIME \"${_ui_build_time_now}\"\n"
    "#endif /* UI_BUILD_TIME_GEN_H */\n")
