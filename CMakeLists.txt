cmake_minimum_required(VERSION 3.16)

# ---------------------------------------------------------------------------
# 统一产品选择：所有产品平级位于 ui/products/<PRODUCT>/，
# 均由同一份 product.mk + sources.txt 描述（CMake 与 GNU Make 共读）。
# ---------------------------------------------------------------------------
set(PRODUCT "zk1756" CACHE STRING "Target product under ui/products/")
set(PRODUCT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ui/products/${PRODUCT}")
if(NOT EXISTS "${PRODUCT_DIR}/product.mk")
    message(FATAL_ERROR
            "Unknown PRODUCT '${PRODUCT}'. Expected ui/products/${PRODUCT}/product.mk")
endif()

# 解析 KEY = VALUE 格式的 product.mk（与 GNU Make 共用唯一元数据真源）
file(READ "${PRODUCT_DIR}/product.mk" _PRODUCT_MK_RAW)
string(REPLACE "\r\n" "\n" _PRODUCT_MK_RAW "${_PRODUCT_MK_RAW}")
string(REPLACE "\n" ";" _PRODUCT_MK_LINES "${_PRODUCT_MK_RAW}")
foreach(_LINE IN LISTS _PRODUCT_MK_LINES)
    string(REGEX REPLACE "#.*" "" _LINE "${_LINE}")
    string(STRIP "${_LINE}" _LINE)
    if(_LINE MATCHES "^([A-Z0-9_]+)[ \t]*=[ \t]*(.+)$")
        set(_K "${CMAKE_MATCH_1}")
        string(STRIP "${CMAKE_MATCH_2}" _V)
        set(${_K} "${_V}")
    endif()
endforeach()

if(NOT DEFINED PRODUCT_TARGET OR NOT PRODUCT_TARGET)
    message(FATAL_ERROR "${PRODUCT_DIR}/product.mk missing PRODUCT_TARGET")
endif()
message(STATUS "Product: ${PRODUCT} (${PRODUCT_DISPLAY_NAME}) ${PRODUCT_WIDTH}x${PRODUCT_HEIGHT} -> ${PRODUCT_TARGET}")

project(${PRODUCT_TARGET} LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# 目标机 Linux/ARM 对齐主控硬化编译与链接参数
if(NOT WIN32)
    add_compile_options(-fsigned-char -fno-aggressive-loop-optimizations)
    add_compile_options(-fstack-protector-strong -fPIE)
    add_compile_definitions(_FILE_OFFSET_BITS=64 _LARGEFILE_SOURCE _LARGEFILE64_SOURCE)
    add_link_options(-pie -Wl,-z,relro -Wl,-z,noexecstack -Wl,-z,now -s)
    string(REPLACE "-O3" "-O2" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
    string(REPLACE "-O3" "-O2" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
else()
    message(STATUS "Hardening flags: skipped (WIN32 simulator build)")
endif()

unset(LV_BUILD_CONF_PATH CACHE)
unset(LV_BUILD_CONF_DIR CACHE)

add_subdirectory(freetype)

if(WIN32)
    find_package(SDL2 CONFIG REQUIRED)
endif()

set(LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
add_subdirectory(lvgl)

# 裁剪 LVGL 未启用模块，保持上游 lvgl/ 目录零侵入
get_target_property(LVGL_SOURCES lvgl SOURCES)
set(LVGL_SOURCE_SKIP_PATTERNS
        "^debugging/"
        "^others/"
        "^drivers/display/(drm|ft81x|lovyan_gfx|mipi|nxp_elcdif|renesas_glcdc|st_ltdc|tft_espi)/"
        "^drivers/(draw|evdev|libinput|nuttx|opengles|qnx|uefi|wayland|windows|x11)/"
        "^draw/(dma2d|espressif|eve|nanovg|nema_gfx|nxp|opengles|renesas|sdl|sifli|snapshot|vg_lite)/"
        "^draw/sw/blend/(arm2d|helium|neon|riscv_v|sve2)/"
        "^draw/convert/(helium|neon)/"
        "^draw/lv_draw_(3d|vector)\\.c$"
        "^draw/sw/lv_draw_sw_vector\\.c$"
        "^libs/(FT800-FT813|barcode|ffmpeg|frogfs|gif|gltf|gstreamer|libjpeg_turbo|libpng|libwebp|lz4|nanovg|qrcode|rle|rlottie|thorvg|tiny_ttf|vg_lite_driver)/"
        "^fs/lv_fs_(arduino_esp_littlefs|arduino_sd|fatfs|frogfs|littlefs|memfs|posix|uefi|win32)\\.(c|cpp)$"
        "^font/(binfont_loader|font_manager|imgfont|tiny_ttf)/"
        "^font/lv_font_(dejavu_16_persian_hebrew|source_han_sans_sc_14_cjk|source_han_sans_sc_16_cjk|unscii_8|unscii_16|montserrat_28_compressed)\\.c$"
        "^font/freetype/lv_ftsystem\\.c$"
        "^image/(lv_libjpeg_turbo|lv_libpng|lv_libwebp)\\.c$"
        "^image/svg/"
        "^core/lv_obj_property\\.c$"
        "^indev/lv_(gridnav|indev_gesture)\\.c$"
        "^misc/lv_matrix\\.c$"
        "^stdlib/(clib|micropython|rtthread|uefi)/"
        "^widgets/(3dtexture|barcode|ffmpeg|gif|gstreamer|ime|lottie|objx_templ|property|qrcode)/"
)

if(WIN32)
    list(APPEND LVGL_SOURCE_SKIP_PATTERNS
            "^drivers/display/fb/"
            "^osal/lv_(cmsis_rtos2|freertos|linux|mqx|pthread|rtthread|sdl2|windows)\\.c$"
    )
else()
    list(APPEND LVGL_SOURCE_SKIP_PATTERNS
            "^drivers/sdl/"
            "^osal/lv_(cmsis_rtos2|freertos|mqx|os_none|rtthread|sdl2|windows)\\.c$"
    )
endif()

set(LVGL_FILTERED_SOURCES)
foreach(LVGL_SOURCE IN LISTS LVGL_SOURCES)
    file(RELATIVE_PATH LVGL_SOURCE_RELATIVE "${PROJECT_SOURCE_DIR}/lvgl/src" "${LVGL_SOURCE}")
    string(REPLACE "\\" "/" LVGL_SOURCE_RELATIVE "${LVGL_SOURCE_RELATIVE}")
    set(LVGL_SKIP_SOURCE OFF)
    foreach(LVGL_SKIP_PATTERN IN LISTS LVGL_SOURCE_SKIP_PATTERNS)
        if(LVGL_SOURCE_RELATIVE MATCHES "${LVGL_SKIP_PATTERN}")
            set(LVGL_SKIP_SOURCE ON)
            break()
        endif()
    endforeach()
    if(NOT LVGL_SKIP_SOURCE)
        list(APPEND LVGL_FILTERED_SOURCES "${LVGL_SOURCE}")
    endif()
endforeach()

set_property(TARGET lvgl PROPERTY SOURCES "${LVGL_FILTERED_SOURCES}")
target_compile_options(lvgl PRIVATE -Wno-psabi)
target_include_directories(lvgl PUBLIC ${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/freetype/include)
target_link_libraries(lvgl PUBLIC freetype)
if(WIN32)
    target_link_libraries(lvgl PUBLIC SDL2::SDL2)
endif()
target_compile_definitions(lvgl PUBLIC FT2_BUILD_LIBRARY)

# 构建时间戳：每次构建重写 <build>/gen/ui_build/build_time_gen.h，仅被
# ui/base/build_info.c 包含。刻意放在构建期而非 configure 期：Windows 侧
# 脚本复用已有 build.ninja 时不会重新 configure，时间会滞后于真实构建。
set(UI_BUILD_TIME_GEN_DIR "${CMAKE_BINARY_DIR}/gen/ui_build")

add_subdirectory(ui)

add_custom_target(ui_build_time ALL
        COMMAND ${CMAKE_COMMAND}
        -DUI_BUILD_TIME_OUT=${UI_BUILD_TIME_GEN_DIR}/build_time_gen.h
        -P ${CMAKE_SOURCE_DIR}/cmake/build_time.cmake
        BYPRODUCTS ${UI_BUILD_TIME_GEN_DIR}/build_time_gen.h
        COMMENT "ui: stamp build time"
        VERBATIM)
add_dependencies(ui_app ui_build_time)

# 统一入口：三产品共用 ui/app/sim_main.c 或 ui/app/linux_main.c
if(WIN32)
    add_executable(${PROJECT_NAME} ${PROJECT_SOURCE_DIR}/ui/app/sim_main.c)
    target_compile_definitions(${PROJECT_NAME}
            PRIVATE
            UI_SIMULATOR_FONT_PATH="${PRODUCT_DIR}/fonts/"
            UI_SIMULATOR_IMAGE_PATH="${PRODUCT_DIR}/images/"
    )
    if(EXISTS "${PRODUCT_DIR}/lang")
        target_compile_definitions(${PROJECT_NAME} PRIVATE UI_SIMULATOR_LANG_PATH="${PRODUCT_DIR}/lang/")
        target_compile_definitions(ui_app PRIVATE UI_SIMULATOR_LANG_PATH="${PRODUCT_DIR}/lang/")
    endif()
    if(EXISTS "${PRODUCT_DIR}/mock_thumbs")
        target_compile_definitions(${PROJECT_NAME} PRIVATE UI_SIMULATOR_MOCK_DIR="${PRODUCT_DIR}/mock_thumbs")
        target_compile_definitions(ui_app PRIVATE UI_SIMULATOR_MOCK_DIR="${PRODUCT_DIR}/mock_thumbs")
    endif()
else()
    add_executable(${PROJECT_NAME} ${PROJECT_SOURCE_DIR}/ui/app/linux_main.c)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE ui_app)
if(WIN32)
    # 主控替身桥接（ui/app/sim_host_bridge.c）用 winsock2；必须排在 ui_app 之后，
    # 静态库单遍扫描下前置会留下 __imp_bind/__imp_recv 等未定义符号。
    target_link_libraries(${PROJECT_NAME} PRIVATE ws2_32)
endif()
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Werror=implicit-function-declaration -Werror=return-type)
target_compile_definitions(${PROJECT_NAME} PRIVATE _DEFAULT_SOURCE)
target_include_directories(${PROJECT_NAME}
        PRIVATE
        ${PROJECT_SOURCE_DIR}
        ${PRODUCT_DIR}
        ${PROJECT_SOURCE_DIR}/lvgl
        ${PROJECT_SOURCE_DIR}/lvgl/include
        ${PROJECT_SOURCE_DIR}/lvgl/src
)

set(EXECUTABLE_OUTPUT_PATH ${PROJECT_BINARY_DIR}/bin)
add_custom_target(run COMMAND $<TARGET_FILE:${PROJECT_NAME}> DEPENDS ${PROJECT_NAME})
