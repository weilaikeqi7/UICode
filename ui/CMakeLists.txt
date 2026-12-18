cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED PRODUCT_DIR)
    message(FATAL_ERROR "PRODUCT_DIR is not set. Configure with -DPRODUCT=<name>.")
endif()

# 从清单 .txt 读取相对路径 .c 列表（与 GNU Make 共读同一文件，去注释与空白）
function(ui_read_source_manifest MANIFEST_FILE BASE_DIR OUT_VAR)
    if(NOT EXISTS "${MANIFEST_FILE}")
        message(FATAL_ERROR "Source manifest not found: ${MANIFEST_FILE}")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${MANIFEST_FILE}")
    file(READ "${MANIFEST_FILE}" _RAW)
    string(REPLACE "\r\n" "\n" _RAW "${_RAW}")
    string(REPLACE "\n" ";" _LINES "${_RAW}")
    set(_RESULT "")
    foreach(_LINE IN LISTS _LINES)
        string(REGEX REPLACE "#.*" "" _LINE "${_LINE}")
        string(STRIP "${_LINE}" _LINE)
        if(_LINE MATCHES "^[A-Za-z0-9_./-]+\\.c$")
            list(APPEND _RESULT "${BASE_DIR}/${_LINE}")
        elseif(NOT _LINE STREQUAL "")
            message(WARNING "Ignored malformed entry in ${MANIFEST_FILE}: '${_LINE}'")
        endif()
    endforeach()
    set(${OUT_VAR} "${_RESULT}" PARENT_SCOPE)
endfunction()

add_library(ui_app STATIC)

ui_read_source_manifest("${CMAKE_CURRENT_SOURCE_DIR}/sources/common.txt"
                        "${CMAKE_CURRENT_SOURCE_DIR}"
                        UI_COMMON_SOURCES)
if(NOT WIN32)
    ui_read_source_manifest("${CMAKE_CURRENT_SOURCE_DIR}/sources/platform_linux.txt"
                            "${CMAKE_CURRENT_SOURCE_DIR}"
                            UI_PLATFORM_SOURCES)
else()
    # 模拟器：主控替身 TCP 桥接与几何导出（ARM 目标不编译）。
    ui_read_source_manifest("${CMAKE_CURRENT_SOURCE_DIR}/sources/platform_sim.txt"
                            "${CMAKE_CURRENT_SOURCE_DIR}"
                            UI_PLATFORM_SOURCES)
endif()

ui_read_source_manifest("${PRODUCT_DIR}/sources.txt"
                        "${PRODUCT_DIR}"
                        UI_PRODUCT_SOURCES)

if(NOT UI_PRODUCT_SOURCES)
    message(FATAL_ERROR "${PRODUCT_DIR}/sources.txt contains no .c entries")
endif()

target_sources(ui_app
        PRIVATE
        ${UI_COMMON_SOURCES}
        ${UI_PLATFORM_SOURCES}
        ${UI_PRODUCT_SOURCES}
)

target_include_directories(ui_app
        PUBLIC
        ${PROJECT_SOURCE_DIR}
        ${PRODUCT_DIR}
        ${PROJECT_SOURCE_DIR}/lvgl
        ${PROJECT_SOURCE_DIR}/lvgl/include
        ${PROJECT_SOURCE_DIR}/lvgl/src
        ${PROJECT_SOURCE_DIR}/lvgl/src/libs/tjpgd
)

# 构建时间戳头文件目录（由顶层 CMakeLists.txt 的 ui_build_time 目标生成）。
# 带守卫是因为本文件被设计为可被单独 add_subdirectory；缺失时只靠 build_info.c
# 的 __has_include 兜底成 "unknown"。
if(DEFINED UI_BUILD_TIME_GEN_DIR)
    target_include_directories(ui_app PRIVATE ${UI_BUILD_TIME_GEN_DIR})
endif()

target_link_libraries(ui_app
        PUBLIC
        lvgl
        freetype
)

if(NOT WIN32)
    target_link_libraries(ui_app PUBLIC m pthread)
endif()

target_compile_definitions(ui_app
        PUBLIC
        UI_PRODUCT_NAME="${PRODUCT}"
        UI_PRODUCT_DISPLAY_NAME="${PRODUCT_DISPLAY_NAME}"
        UI_PRODUCT_WIDTH=${PRODUCT_WIDTH}
        UI_PRODUCT_HEIGHT=${PRODUCT_HEIGHT}
        PRIVATE
        _DEFAULT_SOURCE
)

# 严格零告警门禁（移除 -Wno-unused，杜绝死代码与隐式声明）
target_compile_options(ui_app
        PRIVATE
        -Wall
        -Wextra
        -Werror=implicit-function-declaration
        -Werror=return-type
)
