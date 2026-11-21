# Build UiCode directly with GNU Make and GCC. No CMake or Ninja is required.
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

PRODUCT ?= bs7535
BUILD_TYPE ?= Release
PLATFORM ?= $(if $(filter Windows_NT,$(OS)),sim,arm)
CROSS_COMPILE ?= /opt/toolchain/bin/aarch64-v01c01-linux-gnu-
SDL2_PREFIX ?= /ucrt64

PRODUCTS := bs7535 zk1756 rg26c
ifneq ($(words $(PRODUCT)),1)
$(error Set PRODUCT to one of: $(PRODUCTS))
endif
ifeq ($(filter $(PRODUCTS),$(PRODUCT)),)
$(error Unsupported PRODUCT '$(PRODUCT)'; choose $(PRODUCTS))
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

TARGET_bs7535 := bs7535UiAarch64V01c01Glibc
TARGET_zk1756 := zk1756lcUiAarch64V01c01Glibc
TARGET_rg26c := rg26cUiAarch64V01c01Glibc
PRODUCT_DIR := ui/product/$(PRODUCT)
override BUILD_DIR := make-build/$(PLATFORM)/$(PRODUCT)/$(BUILD_TYPE)

include mk/ui.mk mk/lvgl.mk mk/freetype.mk
BUILD_FILES := $(MAKEFILE_LIST)

UI_SOURCES := $(UI_COMMON_SOURCES)
LVGL_SOURCES := $(LVGL_COMMON_SOURCES)
COMMON_INCLUDES := -I. -Ilvgl -Ilvgl/include -Ifreetype/include
LVGL_DEFINES := -DFT2_BUILD_LIBRARY -DLV_CONF_INCLUDE_SIMPLE -DLV_KCONFIG_IGNORE -DLV_LVGL_H_INCLUDE_SIMPLE
UI_DEFINES := $(LVGL_DEFINES) -D_DEFAULT_SOURCE
ENTRY_DEFINES :=

ifeq ($(PRODUCT),rg26c)
UI_SOURCES += $(RG26C_SOURCES)
PRODUCT_INCLUDES := $(PRODUCT_DIR) $(addprefix $(PRODUCT_DIR)/,$(RG26C_INCLUDE_SUBDIRS)) lvgl/src/libs/tjpgd
else
UI_SOURCES += $(MENU_SOURCES) $(MENU_SHARED_SOURCES)
PRODUCT_INCLUDES := $(addprefix $(PRODUCT_DIR)/,$(filter generated/%,$(MENU_INCLUDE_SUBDIRS))) $(PRODUCT_DIR) $(addprefix $(PRODUCT_DIR)/,$(filter-out generated/% business/reticle,$(MENU_INCLUDE_SUBDIRS))) lvgl/src/libs/tjpgd $(PRODUCT_DIR)/business/reticle
endif

# Quote shell arguments, including string-valued C macros and optional SDK paths.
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
    ENTRY_SOURCE := $(PRODUCT_DIR)/simulator.c
    UI_SOURCES += $(UI_SIM_SOURCES)
    LVGL_SOURCES += $(LVGL_SIM_SOURCES)
    # Drive-qualified forward-slash paths also work when the simulator is
    # launched from Explorer or from a directory outside the source tree.
    NATIVE_PRODUCT_DIR := $(shell cygpath -am $(call shq,$(PRODUCT_DIR)))
    SIM_ASSET_DEF = $(call shq,-DUI_SIMULATOR_$(1)_PATH="$(NATIVE_PRODUCT_DIR)/$(2)/")
    SIM_MOCK_DEF := $(call shq,-DUI_SIMULATOR_MOCK_DIR="$(NATIVE_PRODUCT_DIR)/mock_thumbs")
    ENTRY_DEFINES += $(call SIM_ASSET_DEF,FONT,fonts) $(call SIM_ASSET_DEF,IMAGE,images) $(call SIM_ASSET_DEF,LANG,lang)
    ifneq ($(wildcard $(PRODUCT_DIR)/mock_thumbs),)
        ENTRY_DEFINES += $(SIM_MOCK_DEF)
    endif
    ifneq ($(PRODUCT),rg26c)
        UI_SOURCES += $(MENU_SIM_SOURCE)
        UI_DEFINES += $(call SIM_ASSET_DEF,LANG,lang) $(SIM_MOCK_DEF)
    endif
    SDL2_INCLUDE := $(SDL2_PREFIX)/include/SDL2
    SDL2_LIB := $(SDL2_PREFIX)/lib/libSDL2.dll.a
    SDL2_DLL := $(SDL2_PREFIX)/bin/SDL2.dll
    SDL2_CPPFLAGS := -isystem $(call shq,$(SDL2_INCLUDE))
    PLATFORM_LIBS := $(call shq,$(SDL2_LIB))
    EXE_SUFFIX := .exe
    DLL_TARGET := $(BUILD_DIR)/bin/SDL2.dll
else
    ifneq ($(filter-out help clean list-sources,$(or $(MAKECMDGOALS),all)),)
        ifeq ($(OS),Windows_NT)
            $(error PLATFORM=arm requires Linux, WSL, or the Hi3519 Docker container)
        endif
    endif
    # The selected SDK prefix wins over CC/AR inherited from the shell.
    # Command-line assignments (make CC=... AR=...) still override these.
    CC := $(CROSS_COMPILE)gcc
    AR := $(CROSS_COMPILE)ar
    ENTRY_SOURCE := $(PRODUCT_DIR)/main.c
    UI_SOURCES += $(UI_ARM_SOURCES)
    LVGL_SOURCES += $(LVGL_ARM_SOURCES)
    ARCH_FLAGS := -mcpu=cortex-a55
    PLATFORM_LIBS := -lm -lpthread
    # Mirror zhukong build/aarch64v01c01Glibc/Makefile.secure.param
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

UI_CPPFLAGS := $(UI_DEFINES) $(addprefix -I,$(UI_COMMON_INCLUDES) $(PRODUCT_INCLUDES)) -Ilvgl/src $(COMMON_INCLUDES) $(SDL2_CPPFLAGS)
LVGL_CPPFLAGS := $(LVGL_DEFINES) -Ilvgl/include/lvgl $(COMMON_INCLUDES) $(SDL2_CPPFLAGS)
FREETYPE_CPPFLAGS := -DFT2_BUILD_LIBRARY -Ifreetype/include
BASE_CFLAGS := -std=gnu11 $(ARCH_FLAGS) $(CONFIG_FLAGS) $(PLATFORM_ALIGN_CFLAGS)
UI_CFLAGS := -Wall -Wextra -Wno-unused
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
EXECUTABLE := $(BUILD_DIR)/bin/$(TARGET_$(PRODUCT))$(EXE_SUFFIX)
BUILD_CONFIG := $(BUILD_DIR)/.build-config

.PHONY: all clean help list-sources FORCE
all: $(EXECUTABLE) $(DLL_TARGET)

help:
	@printf '%s\n' 'make -j8 [PRODUCT=bs7535|zk1756|rg26c] [BUILD_TYPE=Release|Debug]' \
	    'PLATFORM defaults to sim in MSYS2 UCRT64, arm on Linux/WSL/Docker.' \
	    'arm: override CROSS_COMPILE if the Hi3519 SDK is elsewhere.' \
	    'sim: override SDL2_PREFIX if SDL2 is outside /ucrt64.' \
	    'make clean: remove only the selected platform/product/configuration.' \
	    'make list-sources: print the source files for the selected build.'

clean:
	rm -rf -- '$(BUILD_DIR)'

list-sources:
	@printf '%s\n' $(sort $(ENTRY_SOURCE) $(UI_SOURCES) $(LVGL_SOURCES) $(FREETYPE_SOURCES))

# Make tracks timestamps, not compiler flags or removed prerequisites. Update
# this stamp only if the effective configuration actually changes.
FORCE:
$(BUILD_CONFIG): FORCE $(BUILD_FILES)
	@set -eu; \
	mkdir -p '$(@D)'; \
	machine=$$($(CC) -dumpmachine) || { printf '%s\n' 'Cannot run CC=$(CC). Install the selected toolchain or set CC.' >&2; exit 1; }; \
	case '$(PLATFORM)':$$machine in \
	    arm:aarch64*-linux-*|sim:x86_64*-mingw*) ;; \
	    *) printf '%s\n' "Wrong compiler target for $(PLATFORM): $$machine" >&2; exit 1;; \
	esac; \
	$(AR) --version >/dev/null || { printf '%s\n' 'Cannot run AR=$(AR).' >&2; exit 1; }; \
	if [ '$(PLATFORM)' = sim ]; then \
	    for f in $(call shq,$(SDL2_INCLUDE)/SDL.h) $(call shq,$(SDL2_LIB)) $(call shq,$(SDL2_DLL)); do \
	        [ -f "$$f" ] || { printf '%s\n' "Missing SDL2 dependency: $$f (install mingw-w64-ucrt-x86_64-SDL2 or set SDL2_PREFIX)" >&2; exit 1; }; \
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

$(ALL_OBJECTS): $(BUILD_DIR)/obj/%.o: %.c $(BUILD_CONFIG)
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
# Update the runtime DLL without forcing a relink when only the DLL changed.
$(DLL_TARGET): FORCE | $(BUILD_CONFIG)
	@mkdir -p '$(@D)'
	@set -eu; \
	new=$(sha256sum < $(call shq,$(SDL2_DLL))); \
	if [ ! -f '$@' ] || [ "$new" != "$(sha256sum < '$@')" ]; then cp -f $(call shq,$(SDL2_DLL)) '$@'; fi
endif

-include $(ALL_OBJECTS:.o=.d)
