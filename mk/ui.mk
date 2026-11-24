# GNU Make 共享与产品源码清单读取器（与 CMake 共读完全相同的 .txt 文件）。
read_manifest = $(addprefix $(1)/,$(shell sed -e 's/\r$$//' -e 's/[[:space:]]*\#.*//' -e '/^$$/d' $(2)))

UI_COMMON_SOURCES  := $(call read_manifest,ui,ui/sources/common.txt)
UI_LINUX_SOURCES   := $(call read_manifest,ui,ui/sources/platform_linux.txt)
UI_SIM_SOURCES     := $(call read_manifest,ui,ui/sources/platform_sim.txt)
UI_PRODUCT_SOURCES := $(call read_manifest,$(PRODUCT_DIR),$(PRODUCT_DIR)/sources.txt)
