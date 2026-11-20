# Standalone GNU Make source manifest. Keep in sync with the supported
# source/feature selection when adding files or changing platforms.
# FreeType module amalgamations and their required base extensions.

FREETYPE_SOURCES := \
    src/base/ftsystem.c \
    src/autofit/autofit.c \
    src/base/ftbase.c \
    src/base/ftbbox.c \
    src/base/ftbitmap.c \
    src/base/ftdebug.c \
    src/base/ftglyph.c \
    src/base/ftinit.c \
    src/base/ftmm.c \
    src/base/ftstroke.c \
    src/bdf/bdf.c \
    src/cache/ftcache.c \
    src/cff/cff.c \
    src/cid/type1cid.c \
    src/gzip/ftgzip.c \
    src/lzw/ftlzw.c \
    src/sfnt/sfnt.c \
    src/pcf/pcf.c \
    src/pfr/pfr.c \
    src/psaux/psaux.c \
    src/pshinter/pshrec.c \
    src/pshinter/pshalgo.c \
    src/pshinter/pshglob.c \
    src/pshinter/pshmod.c \
    src/psnames/psmodule.c \
    src/raster/raster.c \
    src/sdf/sdf.c \
    src/svg/svg.c \
    src/type1/type1.c \
    src/type42/type42.c \
    src/winfonts/winfnt.c \
    src/smooth/smooth.c \
    src/truetype/truetype.c
FREETYPE_SOURCES := $(addprefix freetype/,$(FREETYPE_SOURCES))
