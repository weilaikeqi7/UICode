//
// RG26C 播放列表 —— 缩略图卡片（实现）
//
// 与 ZK1756/BS7535 的 pb_thumb 同一套做法：
//   1) TJPGD 把 JPEG 整图解码成 RGB888 缓冲（内置解码器是分块的，无法缩放）；
//   2) 交给 lv_image + LV_IMAGE_ALIGN_COVER，等比铺满图片区，溢出由 card 裁掉；
//   3) 缩略图目录由协议下发，按「主文件名相同」在目录里找真实文件。
//

#include "ui_playlist_thumb.h"

#include "ui.h"
#include "ui_playlist.h" /* 播放页纵向版面：playlist_grid_y()/playlist_pager_bottom() 等 */

#include <stdio.h>
#include <string.h>

/* TJPGD：整图解码缩略图，便于精确缩放。 */
#include "tjpgd.h"

#define UI_THUMB_DECODE_WORKBUF 4096
#define UI_THUMB_FS_LETTER      "A:"

/* 网格几何：由 ui_thumb_grid_init() 算出，create 时套用。 */
static lv_coord_t s_card_w;
static lv_coord_t s_card_h;
static lv_coord_t s_image_h;

/* ------------------------------------------------------------------ */
/* JPEG 整图解码                                                       */
/* ------------------------------------------------------------------ */

typedef struct {
    lv_fs_file_t file;
    uint8_t* buffer;
    uint32_t width;
    uint32_t height;
} thumb_jpeg_t;

static size_t thumb_jpeg_input(JDEC* jd, uint8_t* buff, size_t nbyte) {
    thumb_jpeg_t* ctx = (thumb_jpeg_t*)jd->device;
    if (ctx == NULL) {
        return 0;
    }

    if (buff != NULL) {
        uint32_t read = 0;
        if (lv_fs_read(&ctx->file, buff, (uint32_t)nbyte, &read) != LV_FS_RES_OK) {
            return 0;
        }
        return read;
    }

    return lv_fs_seek(&ctx->file, (uint32_t)nbyte, LV_FS_SEEK_CUR) == LV_FS_RES_OK ? nbyte : 0;
}

static int thumb_jpeg_output(JDEC* jd, void* bitmap, JRECT* rect) {
    thumb_jpeg_t* ctx = (thumb_jpeg_t*)jd->device;
    if (ctx == NULL || ctx->buffer == NULL || bitmap == NULL) {
        return 0;
    }

    const uint32_t bpp = 3; /* JD_FORMAT 0 = RGB888 */
    const uint8_t* src = (const uint8_t*)bitmap;
    uint32_t rect_w = (uint32_t)(rect->right - rect->left + 1);

    for (uint32_t y = rect->top; y <= rect->bottom; y++) {
        if (y >= ctx->height) {
            break;
        }

        uint32_t row_offset = y * ctx->width;
        for (uint32_t i = 0; i < rect_w; i++) {
            uint32_t x = rect->left + i;
            if (x >= ctx->width) {
                break;
            }

            uint8_t* dst = ctx->buffer + (row_offset + x) * bpp;
            dst[0] = src[i * bpp + 0];
            dst[1] = src[i * bpp + 1];
            dst[2] = src[i * bpp + 2];
        }
        src += rect_w * bpp;
    }
    return 1;
}

static bool thumb_jpeg_decode(const char* path, thumb_jpeg_t* ctx) {
    if (path == NULL || ctx == NULL) {
        return false;
    }

    memset(ctx, 0, sizeof(*ctx));
    if (lv_fs_open(&ctx->file, path, LV_FS_MODE_RD) != LV_FS_RES_OK) {
        /* 真机上最常见的原因就是目录拼错（见 set_thumbnail_dir() 的说明），
         * 静默失败会让「缩略图不显示」无从查起，这里必须把路径打出来。 */
        LV_LOG_WARN("[PLAYLIST] open thumb failed: %s", path);
        return false;
    }

    uint8_t* workbuf = lv_malloc(UI_THUMB_DECODE_WORKBUF);
    JDEC* jd = lv_malloc(sizeof(JDEC));
    if (workbuf == NULL || jd == NULL) {
        LV_LOG_WARN("[PLAYLIST] decoder alloc failed (workbuf:%u jd:%u)", (unsigned)UI_THUMB_DECODE_WORKBUF,
                    (unsigned)sizeof(JDEC));
        lv_free(workbuf);
        lv_free(jd);
        lv_fs_close(&ctx->file);
        return false;
    }

    bool ok = false;
    JRESULT rc = jd_prepare(jd, thumb_jpeg_input, workbuf, UI_THUMB_DECODE_WORKBUF, ctx);
    if (rc == JDR_OK) {
        ctx->width = jd->width;
        ctx->height = jd->height;

        uint32_t size = ctx->width * ctx->height * 3;
        ctx->buffer = lv_malloc(size);
        if (ctx->buffer != NULL) {
            rc = jd_decomp(jd, thumb_jpeg_output, 0);
            ok = (rc == JDR_OK);
            if (!ok) {
                LV_LOG_WARN("[PLAYLIST] jd_decomp failed rc:%d", (int)rc);
            }
        } else {
            /* 整图解码占 width*height*3 字节，一页 12 张叠起来不小，
             * 真机内存吃紧时这里会失败——不打日志就只看到「不显示」。 */
            LV_LOG_WARN("[PLAYLIST] thumb buffer alloc failed %ux%u (%u bytes)", (unsigned)ctx->width,
                        (unsigned)ctx->height, (unsigned)size);
        }
    } else {
        LV_LOG_WARN("[PLAYLIST] jd_prepare failed rc:%d", (int)rc);
    }

    lv_free(workbuf);
    lv_free(jd);
    lv_fs_close(&ctx->file);

    if (!ok && ctx->buffer != NULL) {
        lv_free(ctx->buffer);
        ctx->buffer = NULL;
    }
    return ok;
}

/* ------------------------------------------------------------------ */
/* 缩略图路径解析                                                       */
/* ------------------------------------------------------------------ */

/* 取路径最后一段（去掉目录）。 */
static const char* path_basename(const char* path) {
    const char* base = path;
    for (const char* p = path; *p != '\0'; p++) {
        if (*p == '/') {
            base = p + 1;
        }
    }
    return base;
}

/* 比较主文件名（忽略最后一个 '.' 之后的部分）。 */
static bool same_stem(const char* a, const char* b) {
    const char* a_end = strrchr(a, '.');
    const char* b_end = strrchr(b, '.');
    size_t a_len = (a_end != NULL) ? (size_t)(a_end - a) : strlen(a);
    size_t b_len = (b_end != NULL) ? (size_t)(b_end - b) : strlen(b);

    return a_len == b_len && strncmp(a, b, a_len) == 0;
}

/*
 * 在缩略图目录里按主文件名找真实文件。
 *
 * 协议只给「目录」，不给每条记录的文件名，且后缀不固定（.jpg/.JPG/.png），
 * 所以扫目录按主文件名匹配；未命中时回退到主文件名 + .jpg。
 */
static bool resolve_thumb_path(const char* thumb_dir, const char* media_file, char* out, size_t out_size) {
    if (out == NULL || out_size == 0 || thumb_dir == NULL || media_file == NULL) {
        return false;
    }

    char dir[512];
    int written = snprintf(dir, sizeof(dir), "%s%s", UI_THUMB_FS_LETTER, thumb_dir);
    if (written <= 0 || (size_t)written >= sizeof(dir)) {
        return false;
    }

    const char* target = path_basename(media_file);

    lv_fs_dir_t rddir;
    if (lv_fs_dir_open(&rddir, dir) == LV_FS_RES_OK) {
        char name[512];
        while (lv_fs_dir_read(&rddir, name, sizeof(name)) == LV_FS_RES_OK) {
            if (name[0] == '\0') {
                break;
            }
            if (name[0] == '.') {
                continue;
            }

            if (same_stem(name, target)) {
                written = snprintf(out, out_size, "%s/%s", dir, name);
                lv_fs_dir_close(&rddir);
                return written > 0 && (size_t)written < out_size;
            }
        }
        lv_fs_dir_close(&rddir);
    }

    const char* dot = strrchr(target, '.');
    size_t stem_len = (dot != NULL) ? (size_t)(dot - target) : strlen(target);
    written = snprintf(out, out_size, "%s/%.*s.jpg", dir, (int)stem_len, target);
    return written > 0 && (size_t)written < out_size;
}

/* ------------------------------------------------------------------ */
/* 焦点视觉                                                            */
/* ------------------------------------------------------------------ */

static void thumb_apply_border(lv_obj_t* card, bool focused) {
    if (card == NULL) {
        return;
    }

    if (focused) {
        ui_object_set_themeable_style_property(card, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                               _ui_theme_color_border2);
        ui_object_set_themeable_style_property(card, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                               _ui_theme_alpha_border2);
    } else {
        ui_object_set_themeable_style_property(card, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_COLOR,
                                               _ui_theme_color_board3);
        ui_object_set_themeable_style_property(card, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BORDER_OPA,
                                               _ui_theme_alpha_board3);
    }
}

static void thumb_focus_event(lv_event_t* e) {
    ui_thumb_t* thumb = (ui_thumb_t*)lv_event_get_user_data(e);
    if (thumb == NULL || thumb->card == NULL) {
        return;
    }

    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_FOCUSED) {
        thumb_apply_border(thumb->card, true);
    } else if (code == LV_EVENT_DEFOCUSED) {
        thumb_apply_border(thumb->card, false);
    }
}

/* ------------------------------------------------------------------ */
/* 网格                                                                */
/* ------------------------------------------------------------------ */

void ui_thumb_grid_init(lv_obj_t* container, uint32_t canvas_w, lv_coord_t page_h, lv_coord_t pager_bottom) {
    s_card_w = UI_THUMB_IMG_W;
    s_image_h = UI_THUMB_IMG_H;
    s_card_h = UI_THUMB_CARD_H;

    if (container == NULL) {
        return;
    }

    const lv_coord_t cols = UI_MEDIA_THUMB_COLUMNS;
    const lv_coord_t rows = UI_MEDIA_THUMB_ROWS;

    /* 容器横向铺满画布（左右各留 16，与筛选栏起点对齐）。 */
    lv_coord_t grid_w = (lv_coord_t)canvas_w - 32;
    if (grid_w < s_card_w) {
        grid_w = s_card_w;
    }

    /* 纵向：筛选栏下方到分页栏上方。 */
    lv_coord_t grid_h = page_h - playlist_grid_y() - pager_bottom - UI_PLAYLIST_PAGER_H;
    if (grid_h < s_card_h) {
        grid_h = s_card_h;
    }

    /* 列间距：剩余宽度在 5 段（左右边距 + 3 个列间）里均分，实现水平居中。 */
    lv_coord_t h_gap = (grid_w - s_card_w * cols) / (cols + 1);
    if (h_gap < 4) {
        h_gap = 4;
    }

    /*
     * 纵向居中：卡片尺寸固定，3 行占 card_h*3 + 行距*2，
     * 剩余空间上下等分（用 pad_top 实现，避免再套一层容器）。
     */
    const lv_coord_t rows_h = s_card_h * rows + UI_THUMB_V_GAP * (rows - 1);
    lv_coord_t v_pad = (grid_h > rows_h) ? (grid_h - rows_h) / 2 : 0;

    lv_obj_set_size(container, grid_w, grid_h);
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(container, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(container, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(container, h_gap, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(container, UI_THUMB_V_GAP, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(container, h_gap, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(container, v_pad, LV_PART_MAIN | LV_STATE_DEFAULT);
}

lv_coord_t ui_thumb_card_width(void) {
    return s_card_w;
}

lv_coord_t ui_thumb_card_height(void) {
    return s_card_h;
}

/* ------------------------------------------------------------------ */
/* 卡片                                                                */
/* ------------------------------------------------------------------ */

ui_thumb_t* ui_thumb_create(lv_obj_t* parent) {
    if (parent == NULL || s_card_w <= 0 || s_card_h <= 0) {
        return NULL;
    }

    ui_thumb_t* thumb = lv_malloc(sizeof(*thumb));
    if (thumb == NULL) {
        return NULL;
    }
    memset(thumb, 0, sizeof(*thumb));

    thumb->root = lv_obj_create(parent);
    lv_obj_set_size(thumb->root, s_card_w, s_card_h);
    lv_obj_set_scrollable(thumb->root, false);
    lv_obj_set_style_bg_opa(thumb->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(thumb->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(thumb->root, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    thumb->card = lv_obj_create(thumb->root);
    lv_obj_set_size(thumb->card, s_card_w, s_image_h);
    lv_obj_set_pos(thumb->card, 0, 0);
    lv_obj_set_scrollable(thumb->card, false);
    lv_obj_set_style_radius(thumb->card, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(thumb->card, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_COLOR,
                                           _ui_theme_color_bg6);
    ui_object_set_themeable_style_property(thumb->card, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_BG_OPA,
                                           _ui_theme_alpha_bg6);
    lv_obj_set_style_border_width(thumb->card, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(thumb->card, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    /* COVER 模式下图片会溢出卡片，必须裁切；clip_corner 让裁切跟随圆角。 */
    lv_obj_set_overflow_visible(thumb->card, false);
    lv_obj_set_style_clip_corner(thumb->card, true, LV_PART_MAIN | LV_STATE_DEFAULT);

    thumb->image = lv_image_create(thumb->card);
    lv_obj_set_size(thumb->image, s_card_w, s_image_h);
    lv_obj_set_pos(thumb->image, 0, 0);
    lv_image_set_inner_align(thumb->image, LV_IMAGE_ALIGN_COVER);
    lv_obj_set_clickable(thumb->image, false);
    lv_obj_set_hidden(thumb->image, true);

    /* 时长叠在图片右下角，宽度自适应（固定宽会把 00:01:08 裁掉前导 0）。 */
    thumb->duration = lv_label_create(thumb->card);
    lv_obj_set_size(thumb->duration, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(thumb->duration, LV_ALIGN_BOTTOM_RIGHT, -4, -3);
    lv_obj_set_style_text_font(thumb->duration, ui_font_interregularttf13, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(thumb->duration, lv_color_white(), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(thumb->duration, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_hidden(thumb->duration, true);

    /* 文件名：整行宽度，超宽按字符裁切而不是换行，避免撑高卡片。 */
    thumb->caption = lv_label_create(thumb->root);
    lv_obj_set_pos(thumb->caption, 0, s_image_h);
    lv_obj_set_size(thumb->caption, s_card_w, UI_THUMB_CAPTION_H);
    lv_label_set_long_mode(thumb->caption, LV_LABEL_LONG_MODE_CLIP);
    lv_obj_set_style_text_font(thumb->caption, ui_font_interregularttf13, LV_PART_MAIN | LV_STATE_DEFAULT);
    ui_object_set_themeable_style_property(thumb->caption, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                           _ui_theme_color_text1);
    ui_object_set_themeable_style_property(thumb->caption, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                           _ui_theme_alpha_text1);

    thumb_apply_border(thumb->card, false);

    lv_obj_add_event_cb(thumb->root, thumb_focus_event, LV_EVENT_FOCUSED, thumb);
    lv_obj_add_event_cb(thumb->root, thumb_focus_event, LV_EVENT_DEFOCUSED, thumb);

    return thumb;
}

void ui_thumb_set(ui_thumb_t* thumb, const char* thumb_dir, const char* media_file, const char* duration) {
    if (thumb == NULL) {
        return;
    }

    /* 文件名单独保存：caption 会被 CLIP 裁断，不能从 label 回读。 */
    thumb->file[0] = '\0';
    if (media_file != NULL) {
        snprintf(thumb->file, sizeof(thumb->file), "%s", media_file);
        lv_label_set_text(thumb->caption, thumb->file);
    } else {
        lv_label_set_text(thumb->caption, "");
    }

    if (duration != NULL && duration[0] != '\0') {
        lv_label_set_text(thumb->duration, duration);
        lv_obj_set_hidden(thumb->duration, false);
    } else {
        lv_obj_set_hidden(thumb->duration, true);
    }

    /* 释放上一张图（重建卡片时也可能走到这里）。 */
    if (thumb->data != NULL) {
        lv_free(thumb->data);
        thumb->data = NULL;
        memset(&thumb->dsc, 0, sizeof(thumb->dsc));
    }
    lv_obj_set_hidden(thumb->image, true);

    char path[512];
    if (!resolve_thumb_path(thumb_dir, media_file, path, sizeof(path))) {
        return;
    }

    thumb_jpeg_t ctx;
    if (!thumb_jpeg_decode(path, &ctx)) {
        return;
    }

    thumb->data = ctx.buffer;
    thumb->dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    thumb->dsc.header.cf = LV_COLOR_FORMAT_RGB888;
    thumb->dsc.header.w = ctx.width;
    thumb->dsc.header.h = ctx.height;
    thumb->dsc.header.stride = ctx.width * 3;
    thumb->dsc.data_size = ctx.width * ctx.height * 3;
    thumb->dsc.data = ctx.buffer;

    lv_image_set_src(thumb->image, &thumb->dsc);
    lv_obj_set_hidden(thumb->image, false);
}

void ui_thumb_free(ui_thumb_t* thumb) {
    if (thumb == NULL) {
        return;
    }

    if (thumb->data != NULL) {
        lv_free(thumb->data);
        thumb->data = NULL;
    }
    lv_free(thumb);
}

const char* ui_thumb_file(const ui_thumb_t* thumb) {
    return (thumb != NULL) ? thumb->file : NULL;
}
