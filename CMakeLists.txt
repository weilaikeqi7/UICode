
cmake_minimum_required(VERSION 3.16)

# ---- 产品选择 ----
# 同一套共享代码（lvgl / freetype / ui/core / ui/ipc / ui/platform）
# 编译出不同产品的固件。产品差异全在 ui/product/<name>/ 下。
set(PRODUCT "zk1756" CACHE STRING "Target product (see ui/product/)")
set(PRODUCT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/ui/product/${PRODUCT})
if(NOT EXISTS ${PRODUCT_DIR}/product.cmake)
    message(FATAL_ERROR
            "Unknown PRODUCT '${PRODUCT}'. Expected one of the dirs under ui/product/.")
endif()
include(${PRODUCT_DIR}/product.cmake)
message(STATUS "Product: ${PRODUCT} (${PRODUCT_DISPLAY_NAME}) ${PRODUCT_WIDTH}x${PRODUCT_HEIGHT}")

project(${PRODUCT_TARGET} LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 可选：交叉编译时避免 try_run
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# ---------------------------------------------------------------------------
# 与主控 build/aarch64v01c01Glibc 的编译 / 链接参数对齐（只作用于目标平台，
# Windows 模拟器不启用，避免影响 SDL2 桌面构建）。
#   主控 Makefile.cflags.param : -fsigned-char -fno-aggressive-loop-optimizations
#                                -D_FILE_OFFSET_BITS=64 -D_LARGEFILE_SOURCE -D_LARGEFILE64_SOURCE
#   主控 Makefile.secure.param : -fPIE -fstack-protector-strong / -pie -s
#                                -Wl,-z,relro -Wl,-z,noexecstack -Wl,-z,now
# -fPIE 必须与 -pie 同时出现：只加 -pie 时 aarch64 链接会报
#   relocation R_AARCH64_ADR_PREL_PG_HI21 ... can not be used when making a shared object
# ---------------------------------------------------------------------------
if(NOT WIN32)
    add_compile_options(-fsigned-char -fno-aggressive-loop-optimizations)
    add_compile_options(-fstack-protector-strong -fPIE)
    add_compile_definitions(_FILE_OFFSET_BITS=64 _LARGEFILE_SOURCE _LARGEFILE64_SOURCE)
    add_link_options(-pie -Wl,-z,relro -Wl,-z,noexecstack -Wl,-z,now -s)
    # Release 优化级与主控一致（CMake 默认 -O3，主控为 -O2）
    string(REPLACE "-O3" "-O2" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
    string(REPLACE "-O3" "-O2" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
else()
    message(STATUS "Hardening flags: skipped (WIN32 simulator build)")
endif()

# Do not pin the LVGL configuration path. Remove values left by an older
# CLion profile so os_desktop.cmake can use the project-root lv_conf.h.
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

# LVGL's desktop helper collects every source below lvgl/src. Keep the source
# selection in the application project so the vendored LVGL tree stays intact.
# Paths are relative to lvgl/src and match the v9.6 layout.
get_target_property(LVGL_SOURCES lvgl SOURCES)
set(LVGL_SOURCE_SKIP_PATTERNS
        "^debugging/"
        "^others/"
        # Display / input backends the target hardware does not use.
        # Kept: drivers/display/fb (Linux) and drivers/sdl (Windows, see below).
        "^drivers/display/(drm|ft81x|lovyan_gfx|mipi|nxp_elcdif|renesas_glcdc|st_ltdc|tft_espi)/"
        "^drivers/(draw|evdev|libinput|nuttx|opengles|qnx|uefi|wayland|windows|x11)/"
        "^draw/(dma2d|espressif|eve|nanovg|nema_gfx|nxp|opengles|renesas|sdl|sifli|snapshot|vg_lite)/"
        "^draw/sw/blend/(arm2d|helium|neon|riscv_v|sve2)/"
        "^draw/convert/(helium|neon)/"
        "^draw/lv_draw_(3d|vector)\\.c$"
        "^draw/sw/lv_draw_sw_vector\\.c$"
        # Optional third-party libraries (disabled in lv_conf.h).
        # tjpgd stays enabled: JPEG thumbnails are decoded from /mnt/camera.
        "^libs/(FT800-FT813|barcode|ffmpeg|frogfs|gif|gltf|gstreamer|libjpeg_turbo|libpng|libwebp|lz4|nanovg|qrcode|rle|rlottie|thorvg|tiny_ttf|vg_lite_driver)/"
        # Filesystem drivers other than STDIO (LV_USE_FS_STDIO is the only one enabled).
        "^fs/lv_fs_(arduino_esp_littlefs|arduino_sd|fatfs|frogfs|littlefs|memfs|posix|uefi|win32)\\.(c|cpp)$"
        # Optional font backends and fonts the UI does not use.
        "^font/(binfont_loader|font_manager|imgfont|tiny_ttf)/"
        "^font/lv_font_(dejavu_16_persian_hebrew|source_han_sans_sc_14_cjk|source_han_sans_sc_16_cjk|unscii_8|unscii_16|montserrat_28_compressed)\\.c$"
        # FreeType is linked against the in-tree "freetype" target, so LVGL's own
        # LVGL-port system layer must not be built (LV_FREETYPE_USE_LVGL_PORT is 0).
        "^font/freetype/lv_ftsystem\\.c$"
        # Optional image decoders / SVG (LV_USE_LIBPNG/LIBJPEG_TURBO/LIBWEBP/SVG are 0).
        # LODEPNG, BMP and TJPGD stay enabled, so their wrappers are kept.
        "^image/(lv_libjpeg_turbo|lv_libpng|lv_libwebp)\\.c$"
        "^image/svg/"
        # Misc features disabled in lv_conf.h.
        "^core/lv_obj_property\\.c$"
        "^indev/lv_(gridnav|indev_gesture)\\.c$"
        "^misc/lv_matrix\\.c$"
        "^stdlib/(clib|micropython|rtthread|uefi)/"
        "^widgets/(3dtexture|barcode|ffmpeg|gif|gstreamer|ime|lottie|objx_templ|property|qrcode)/"
)

if(WIN32)
    # lv_conf.h selects LV_OS_NONE on Windows, so keep lv_os_none.c.
    list(APPEND LVGL_SOURCE_SKIP_PATTERNS
            "^drivers/display/fb/"
            "^osal/lv_(cmsis_rtos2|freertos|linux|mqx|pthread|rtthread|sdl2|windows)\\.c$"
    )
else()
    # lv_conf.h selects LV_OS_PTHREAD on Linux/target, so keep lv_pthread.c
    # (lv_linux.c is always needed for lv_os_get_idle_percent on __linux__).
    list(APPEND LVGL_SOURCE_SKIP_PATTERNS
            "^drivers/sdl/"
            "^osal/lv_(cmsis_rtos2|freertos|mqx|os_none|rtthread|sdl2|windows)\\.c$"
    )
endif()

set(LVGL_FILTERED_SOURCES)
foreach(LVGL_SOURCE IN LISTS LVGL_SOURCES)
    file(RELATIVE_PATH LVGL_SOURCE_RELATIVE
            "${PROJECT_SOURCE_DIR}/lvgl/src"
            "${LVGL_SOURCE}")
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
# lv_conf.h is a configuration header, not a translation unit. Keep it out of
# the target source list so CLion and clangd do not treat it as compilable code.
list(LENGTH LVGL_SOURCES LVGL_SOURCE_COUNT)
list(LENGTH LVGL_FILTERED_SOURCES LVGL_FILTERED_SOURCE_COUNT)
message(STATUS "LVGL sources: ${LVGL_FILTERED_SOURCE_COUNT}/${LVGL_SOURCE_COUNT}")

target_compile_options(lvgl
        PRIVATE
        -Wno-psabi
)

target_include_directories(lvgl
        PUBLIC
        ${PROJECT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/freetype/include
)

target_link_libraries(lvgl
        PUBLIC
        freetype
)

if(WIN32)
    target_link_libraries(lvgl PUBLIC SDL2::SDL2)
endif()

target_compile_definitions(lvgl
        PUBLIC
        FT2_BUILD_LIBRARY
)

add_subdirectory(ui)

if(WIN32)
    add_executable(${PROJECT_NAME} ${PRODUCT_DIR}/simulator.c)
    # 字体目录：三个产品都放各自 ${PRODUCT_DIR}/fonts；PRODUCT_FONTS_DIR 留给
    # 以后真有产品要把字体放到别处时用（当前无人定义）。
    if(DEFINED PRODUCT_FONTS_DIR)
        set(UI_SIM_FONT_DIR "${PRODUCT_FONTS_DIR}")
    else()
        set(UI_SIM_FONT_DIR "${PRODUCT_DIR}/fonts")
    endif()
    # 模拟器的图片目录同理：启动时经 app_args.images_path 覆盖编译期默认值
    # （真机不传参，仍走 image_path.h 里的 "./assets/images/"）。
    if(DEFINED PRODUCT_IMAGES_DIR)
        set(UI_SIM_IMAGE_DIR "${PRODUCT_IMAGES_DIR}")
    else()
        set(UI_SIM_IMAGE_DIR "${PRODUCT_DIR}/images")
    endif()
    target_compile_definitions(${PROJECT_NAME}
            PRIVATE
            UI_SIMULATOR_FONT_PATH="${UI_SIM_FONT_DIR}/"
            UI_SIMULATOR_IMAGE_PATH="${UI_SIM_IMAGE_DIR}/"
            UI_SIMULATOR_LANG_PATH="${PRODUCT_DIR}/lang/"
    )
    if(PRODUCT STREQUAL "bs7535" OR PRODUCT STREQUAL "zk1756")
        target_compile_definitions(ui_app PRIVATE UI_SIMULATOR_LANG_PATH="${PRODUCT_DIR}/lang/")
    endif()
    if(EXISTS ${PRODUCT_DIR}/mock_thumbs)
        # --mock 使用的预置假缩略图目录（随产品代码提交）。
        target_compile_definitions(${PROJECT_NAME}
                PRIVATE
                UI_SIMULATOR_MOCK_DIR="${PRODUCT_DIR}/mock_thumbs"
        )
    endif()
else()
    add_executable(${PROJECT_NAME} ${PRODUCT_DIR}/main.c)
endif()

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        ui_app
)

target_compile_options(${PROJECT_NAME}
        PRIVATE
        -Wall
        -Wextra
        -Wno-unused
)

target_compile_definitions(${PROJECT_NAME}
        PRIVATE
        _DEFAULT_SOURCE
)

target_include_directories(${PROJECT_NAME}
        PRIVATE
        ${PROJECT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/ui
        ${PRODUCT_DIR}
        # Classic "lvgl folder next to lv_conf.h" layout used by "lvgl/lvgl.h".
        # The v9.6 tree keeps its headers in lvgl/include, so that directory is
        # added as well.
        ${PROJECT_SOURCE_DIR}/lvgl
        ${PROJECT_SOURCE_DIR}/lvgl/include
        ${PROJECT_SOURCE_DIR}/lvgl/src
)

# 每个产品输出到自己的子目录，避免不同产品互相覆盖。
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin/${PRODUCT})
add_custom_target(run COMMAND $<TARGET_FILE:${PROJECT_NAME}> DEPENDS ${PROJECT_NAME})