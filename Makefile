# Standalone GNU Make build for all products under ui/products/<PRODUCT>/.
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

PRODUCT ?= zk1756
BUILD_TYPE ?= Release
PLATFORM ?= $(if $(filter Windows_NT,$(OS)),sim,arm)
CROSS_COMPILE ?= /opt/toolchain/bin/aarch64-v01c01-linux-gnu-
SDL2_PREFIX ?= /ucrt64

PRODUCT_DIR := ui/products/$(PRODUCT)
PRODUCT_MK  := $(PRODUCT_DIR)/product.mk

ifeq ($(wildcard $(PRODUCT_MK)),)
$(error Unknown PRODUCT '$(PRODUCT)': missing $(PRODUCT_MK))
endif

ifneq ($(words $(BUILD_TYPE)),1)
$(error Set BUILD_TYPE to Release or Debug)
endif
ifeq ($(filter Release Debug,$(BUILD_TYPE)),)
$(error Unsupported BUILD_TYPE '$(BUILD_TYPE)'; choose Release or Debug)
endif
ifneq ($(words $(PLATFORM)),1)
$(error Set PLATFORM to arm or sim)
endif
ifeq ($(filter arm sim,$(PLATFORM)),)
$(error Unsupported PLATFORM '$(PLATFORM)'; choose arm or sim)
endif
ifneq ($(filter clean,$(MAKECMDGOALS)),)
ifneq ($(filter-out clean help,$(MAKECMDGOALS)),)
$(error Run clean and build as separate commands)
endif
endif

# 共读产品单一元数据真源
include $(PRODUCT_MK)
override BUILD_DIR := make-build/$(PLATFORM)/$(PRODUCT)/$(BUILD_TYPE)

# 构建时间戳头文件：由下面 $(UI_BUILD_TIME_HEADER) 规则每次构建重写，
# 仅被 ui/base/build_info.c 包含（include 路径见 UI_BUILD_TIME_INCLUDES）。
UI_BUILD_TIME_GEN_DIR := $(BUILD_DIR)/gen
UI_BUILD_TIME_HEADER := $(UI_BUILD_TIME_GEN_DIR)/build_time_gen.h

include mk/ui.mk mk/lvgl.mk mk/freetype.mk
BUILD_FILES := $(MAKEFILE_LIST)

UI_SOURCES := $(UI_COMMON_SOURCES) $(UI_PRODUCT_SOURCES)
LVGL_SOURCES := $(LVGL_COMMON_SOURCES)
COMMON_INCLUDES := -I. -I$(PRODUCT_DIR) -Ilvgl -Ilvgl/include -Ilvgl/src -Ilvgl/src/libs/tjpgd -Ifreetype/include
UI_BUILD_TIME_INCLUDES := -I$(UI_BUILD_TIME_GEN_DIR)
LVGL_DEFINES := -DFT2_BUILD_LIBRARY -DLV_CONF_INCLUDE_SIMPLE -DLV_KCONFIG_IGNORE -DLV_LVGL_H_INCLUDE_SIMPLE
UI_DEFINES := $(LVGL_DEFINES) -D_DEFAULT_SOURCE \
    -DUI_PRODUCT_NAME=\"$(PRODUCT)\" \
    -DUI_PRODUCT_DISPLAY_NAME=\"$(PRODUCT_DISPLAY_NAME)\" \
    -DUI_PRODUCT_WIDTH=$(PRODUCT_WIDTH) \
    -DUI_PRODUCT_HEIGHT=$(PRODUCT_HEIGHT)
ENTRY_DEFINES :=

shq = '$(subst ','"'"',$(1))'

ifeq ($(PLATFORM),sim)
    ifneq ($(filter-out help clean list-sources,$(or $(MAKECMDGOALS),all)),)
        ifneq ($(OS):$(MSYSTEM),Windows_NT:UCRT64)
            $(error PLATFORM=sim requires the MSYS2 UCRT64 terminal on Windows)
        endif
    endif
    ifeq ($(origin CC),default)
        CC := gcc
    endif
    ifeq ($(origin AR),default)
        AR := ar
    endif
    ENTRY_SOURCE := ui/app/sim_main.c
    UI_SOURCES += $(UI_SIM_SOURCES)
    LVGL_SOURCES += $(LVGL_SIM_SOURCES)
    NATIVE_PRODUCT_DIR := $(shell cygpath -am $(call shq,$(PRODUCT_DIR)))
    SIM_ASSET_DEF = $(call shq,-DUI_SIMULATOR_$(1)_PATH="$(NATIVE_PRODUCT_DIR)/$(2)/")
    SIM_MOCK_DEF := $(call shq,-DUI_SIMULATOR_MOCK_DIR="$(NATIVE_PRODUCT_DIR)/mock_thumbs")
    ENTRY_DEFINES += $(call SIM_ASSET_DEF,FONT,fonts) $(call SIM_ASSET_DEF,IMAGE,images)
    ifneq ($(wildcard $(PRODUCT_DIR)/lang),)
        ENTRY_DEFINES += $(call SIM_ASSET_DEF,LANG,lang)
        UI_DEFINES += $(call SIM_ASSET_DEF,LANG,lang)
    endif
    ifneq ($(wildcard $(PRODUCT_DIR)/mock_thumbs),)
        ENTRY_DEFINES += $(SIM_MOCK_DEF)
        UI_DEFINES += $(SIM_MOCK_DEF)
    endif
    SDL2_INCLUDE := $(SDL2_PREFIX)/include/SDL2
    SDL2_LIB := $(SDL2_PREFIX)/lib/libSDL2.dll.a
    SDL2_DLL := $(SDL2_PREFIX)/bin/SDL2.dll
    SDL2_CPPFLAGS := -isystem $(call shq,$(SDL2_INCLUDE))
    PLATFORM_LIBS := $(call shq,$(SDL2_LIB)) -lws2_32
    EXE_SUFFIX := .exe
    DLL_TARGET := $(BUILD_DIR)/bin/SDL2.dll
else
    ifneq ($(filter-out help clean list-sources,$(or $(MAKECMDGOALS),all)),)
        ifeq ($(OS),Windows_NT)
            $(error PLATFORM=arm requires Linux, WSL, or the Hi3519 Docker container)
        endif
    endif
    CC := $(CROSS_COMPILE)gcc
    AR := $(CROSS_COMPILE)ar
    ENTRY_SOURCE := ui/app/linux_main.c
    UI_SOURCES += $(UI_LINUX_SOURCES)
    LVGL_SOURCES += $(LVGL_ARM_SOURCES)
    ARCH_FLAGS := -mcpu=cortex-a55
    PLATFORM_LIBS := -lm -lpthread
    PLATFORM_HARDEN_CFLAGS := -fPIE -fstack-protector-strong
    PLATFORM_HARDEN_LDFLAGS := -pie -s -Wl,-z,relro -Wl,-z,noexecstack -Wl,-z,now
    PLATFORM_ALIGN_CFLAGS := -fsigned-char -fno-aggressive-loop-optimizations \
                             -D_FILE_OFFSET_BITS=64 -D_LARGEFILE_SOURCE -D_LARGEFILE64_SOURCE
endif

ifeq ($(BUILD_TYPE),Release)
    CONFIG_FLAGS := -O2 -DNDEBUG
else
    CONFIG_FLAGS := -g
endif

UI_CPPFLAGS := $(UI_DEFINES) $(COMMON_INCLUDES) $(UI_BUILD_TIME_INCLUDES) $(SDL2_CPPFLAGS)
LVGL_CPPFLAGS := $(LVGL_DEFINES) -Ilvgl/include/lvgl $(COMMON_INCLUDES) $(SDL2_CPPFLAGS)
FREETYPE_CPPFLAGS := -DFT2_BUILD_LIBRARY -Ifreetype/include
BASE_CFLAGS := -std=gnu11 $(ARCH_FLAGS) $(CONFIG_FLAGS) $(PLATFORM_ALIGN_CFLAGS)
UI_CFLAGS := -Wall -Wextra -Werror=implicit-function-declaration -Werror=return-type
LVGL_CFLAGS := -Wno-psabi

objects = $(addprefix $(BUILD_DIR)/obj/,$(1:.c=.o))
ENTRY_OBJECT := $(call objects,$(ENTRY_SOURCE))
UI_OBJECTS := $(call objects,$(UI_SOURCES))
LVGL_OBJECTS := $(call objects,$(LVGL_SOURCES))
FREETYPE_OBJECTS := $(call objects,$(FREETYPE_SOURCES))
ALL_OBJECTS := $(ENTRY_OBJECT) $(UI_OBJECTS) $(LVGL_OBJECTS) $(FREETYPE_OBJECTS)
UI_LIB := $(BUILD_DIR)/lib/libui_app.a
LVGL_LIB := $(BUILD_DIR)/lib/liblvgl.a
FREETYPE_LIB := $(BUILD_DIR)/lib/libfreetype.a
LIBRARIES := $(UI_LIB) $(LVGL_LIB) $(FREETYPE_LIB)
EXECUTABLE := $(BUILD_DIR)/bin/$(PRODUCT_TARGET)$(EXE_SUFFIX)
BUILD_CONFIG := $(BUILD_DIR)/.build-config

.PHONY: all clean help list-sources FORCE
all: $(EXECUTABLE) $(DLL_TARGET)

help:
	@printf '%s\n' 'make -j8 [PRODUCT=<name under ui/products/>] [BUILD_TYPE=Release|Debug]' \
	    'PLATFORM defaults to sim in MSYS2 UCRT64, arm on Linux/WSL/Docker.' \
	    'arm: override CROSS_COMPILE if the Hi3519 SDK is elsewhere.' \
	    'sim: override SDL2_PREFIX if SDL2 is outside /ucrt64.' \
	    'make clean / make list-sources'

clean:
	rm -rf -- '$(BUILD_DIR)'

list-sources:
	@printf '%s\n' $(sort $(ENTRY_SOURCE) $(UI_SOURCES) $(LVGL_SOURCES) $(FREETYPE_SOURCES))

FORCE:

# 构建时间戳：FORCE 前置使其每次构建都重写（内容格式须与 cmake/build_time.cmake 一致）。
# 头文件 mtime 变化经 -MMD 依赖只让 base/build_info.o 重编并重新链接。
$(UI_BUILD_TIME_HEADER): FORCE
	@mkdir -p '$(UI_BUILD_TIME_GEN_DIR)'
	@printf '/* 自动生成，勿手改：每次构建重写 */\n#ifndef UI_BUILD_TIME_GEN_H\n#define UI_BUILD_TIME_GEN_H\n#define UI_BUILD_TIME "%s"\n#endif /* UI_BUILD_TIME_GEN_H */\n' "$$(date +'%Y-%m-%d %H:%M:%S')" > '$@'

$(BUILD_CONFIG): FORCE $(BUILD_FILES)
	@set -eu; \
	mkdir -p '$(@D)'; \
	machine=$$($(CC) -dumpmachine) || { printf '%s\n' 'Cannot run CC=$(CC).' >&2; exit 1; }; \
	case '$(PLATFORM)':$$machine in \
	    arm:aarch64*-linux-*|sim:x86_64*-mingw*) ;; \
	    *) printf '%s\n' "Wrong compiler target for $(PLATFORM): $$machine" >&2; exit 1;; \
	esac; \
	$(AR) --version >/dev/null || { printf '%s\n' 'Cannot run AR=$(AR).' >&2; exit 1; }; \
	if [ '$(PLATFORM)' = sim ]; then \
	    for f in $(call shq,$(SDL2_INCLUDE)/SDL.h) $(call shq,$(SDL2_LIB)) $(call shq,$(SDL2_DLL)); do \
	        [ -f "$$f" ] || { printf '%s\n' "Missing SDL2 dependency: $$f" >&2; exit 1; }; \
	    done; \
	fi; \
	trap 'rm -f "$@.tmp"' EXIT; \
	{ printf '%s\n' $(foreach v,CC AR CPPFLAGS CFLAGS LDFLAGS LDLIBS UI_CPPFLAGS ENTRY_DEFINES LVGL_CPPFLAGS FREETYPE_CPPFLAGS BASE_CFLAGS PLATFORM_ALIGN_CFLAGS PLATFORM_HARDEN_CFLAGS PLATFORM_HARDEN_LDFLAGS UI_CFLAGS LVGL_CFLAGS PLATFORM_LIBS ENTRY_SOURCE UI_SOURCES LVGL_SOURCES FREETYPE_SOURCES,$(call shq,$(v)=$($(v)))); \
	  printf '%s\n' "$$machine"; $(CC) --version; cksum $(BUILD_FILES); \
	  if [ '$(PLATFORM)' = sim ]; then cksum $(call shq,$(SDL2_LIB)); fi; \
	} > '$@.tmp'; \
	if [ ! -f '$@' ] || [ "$$(cat '$@.tmp')" != "$$(cat '$@')" ]; then mv -f '$@.tmp' '$@'; fi

$(ENTRY_OBJECT): private TARGET_CPPFLAGS = $(UI_CPPFLAGS) $(ENTRY_DEFINES)
$(UI_OBJECTS): private TARGET_CPPFLAGS = $(UI_CPPFLAGS)
$(ENTRY_OBJECT) $(UI_OBJECTS): private TARGET_CFLAGS = $(UI_CFLAGS)
$(LVGL_OBJECTS): private TARGET_CPPFLAGS = $(LVGL_CPPFLAGS)
$(LVGL_OBJECTS): private TARGET_CFLAGS = $(LVGL_CFLAGS)
$(FREETYPE_OBJECTS): private TARGET_CPPFLAGS = $(FREETYPE_CPPFLAGS)

$(ALL_OBJECTS): $(BUILD_DIR)/obj/%.o: %.c $(BUILD_CONFIG) | $(UI_BUILD_TIME_HEADER)
	@mkdir -p '$(@D)'
	$(CC) $(TARGET_CPPFLAGS) $(CPPFLAGS) $(BASE_CFLAGS) $(PLATFORM_HARDEN_CFLAGS) $(TARGET_CFLAGS) $(CFLAGS) -MMD -MP -MF '$(@:.o=.d)' -MT '$@' -c '$<' -o '$@'

$(UI_LIB): $(UI_OBJECTS)
$(LVGL_LIB): $(LVGL_OBJECTS)
$(FREETYPE_LIB): $(FREETYPE_OBJECTS)
$(LIBRARIES): $(BUILD_CONFIG)
	@mkdir -p '$(@D)'
	@rm -f '$@.tmp'
	$(AR) rcs '$@.tmp' $(filter %.o,$^)
	@mv -f '$@.tmp' '$@'

$(EXECUTABLE): $(ENTRY_OBJECT) $(LIBRARIES)
	@mkdir -p '$(@D)'
	$(CC) $(ARCH_FLAGS) $(PLATFORM_HARDEN_LDFLAGS) $(LDFLAGS) -o '$@' '$<' -Wl,--start-group $(LIBRARIES) -Wl,--end-group $(PLATFORM_LIBS) $(LDLIBS)

ifeq ($(PLATFORM),sim)
$(DLL_TARGET): FORCE | $(BUILD_CONFIG)
	@mkdir -p '$(@D)'
	@set -eu; \
	new=$$(sha256sum < $(call shq,$(SDL2_DLL))); \
	if [ ! -f '$@' ] || [ "$$new" != "$$(sha256sum < '$@')" ]; then cp -f $(call shq,$(SDL2_DLL)) '$@'; fi
endif

-include $(ALL_OBJECTS:.o=.d)
