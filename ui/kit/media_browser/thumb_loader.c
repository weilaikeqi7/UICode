/*
 * thumb_loader 实现：目录索引、路径解析与 TJPGD 解码。
 * 组件职责/所有权/线程约束见 thumb_loader.h 文件头。
 * 解码临时对象（JDEC/工作缓冲）用 lv_malloc 分配、函数内即释放；
 * 只有整图像素缓冲存活到 ui_thumb_release。
 */
#include "ui/kit/media_browser/thumb_loader.h"
#include "ui/base/log.h"

#include "tjpgd.h"

#include <stdio.h>
#include <string.h>

#define UI_THUMB_WORKBUF_SIZE 4096U /* TJPGD 工作缓冲：官方建议 >=3KB，取 4KB 兼顾 Huffman 表较大的 JPEG */
#define UI_THUMB_MAX_BYTES    (2U * 1024U * 1024U) /* 单张解码后像素上限 2MB（≈836x836 RGB888） */

/* 选 TJPGD 缩放档 0..3（1/1..1/8）：在保证缩放后仍不小于目标框（COVER 不糊）的前提下取最大档；
 * 目标未知（<=0）时只按内存上限降档。 */
static uint8_t pick_jpeg_scale(uint32_t w, uint32_t h, int32_t dst_w, int32_t dst_h)
{
    uint8_t s = 0U;
    while(s < 3U) {
        uint32_t nw = (w + (1U << (s + 1U)) - 1U) >> (s + 1U);
        uint32_t nh = (h + (1U << (s + 1U)) - 1U) >> (s + 1U);
        bool fits_target = dst_w > 0 && dst_h > 0 && nw >= (uint32_t)dst_w && nh >= (uint32_t)dst_h;
        uint32_t cw = (w + (1U << s) - 1U) >> s;
        uint32_t ch = (h + (1U << s) - 1U) >> s;
        bool over_mem = (uint64_t)cw * ch * 3U > UI_THUMB_MAX_BYTES;
        if(!fits_target && !over_mem) break;
        s++;
    }
    return s;
}

typedef struct {
    lv_fs_file_t file;
    uint8_t *    buffer;
    uint32_t     width;
    uint32_t     height;
} jpeg_decode_ctx_t;

static const char * path_basename(const char * path)
{
    const char * base = path;
    for(const char * p = path; *p != '\0'; p++) {
        if(*p == '/' || *p == '\\') base = p + 1;
    }
    return base;
}

/* 主文件名（去扩展名）相等判定：缩略图与媒体文件扩展名可能不同
 * （如 IMG_0001.MP4 的缩略图是 IMG_0001.jpg），故只比较 stem。 */
static bool same_stem(const char * a, const char * b)
{
    const char * a_dot = strrchr(a, '.');
    const char * b_dot = strrchr(b, '.');
    size_t a_len = (a_dot != NULL) ? (size_t)(a_dot - a) : strlen(a);
    size_t b_len = (b_dot != NULL) ? (size_t)(b_dot - b) : strlen(b);
    return a_len == b_len && strncmp(a, b, a_len) == 0;
}

/* 拼 LVGL 缩略图目录："A:<album>/<thumb_sub>"。
 * 兼容 album 已带盘符、thumb_sub 带前导斜杠、album 无尾斜杠等组合；
 * 任一步拼接会溢出 out_size 都返回 false，绝不产出截断路径。 */
bool ui_thumb_build_dir(const char * album_dir,
                        const char * thumb_sub,
                        char * out_dir,
                        size_t out_size)
{
    if(album_dir == NULL || album_dir[0] == '\0' || out_dir == NULL || out_size == 0U) {
        return false;
    }

    const bool has_drive = ((album_dir[0] == 'A' || album_dir[0] == 'a') && album_dir[1] == ':');
    int written = snprintf(out_dir, out_size, "%s%s", has_drive ? "" : "A:", album_dir);
    if(written < 0 || (size_t)written >= out_size) return false;

    if(thumb_sub == NULL || thumb_sub[0] == '\0') return true;
    const char * sub = thumb_sub;
    while(*sub == '/' || *sub == '\\') sub++;
    if(*sub == '\0') return true;

    size_t len = strlen(out_dir);
    if(len > 0U && out_dir[len - 1U] != '/' && out_dir[len - 1U] != '\\') {
        if(len + 1U >= out_size) return false;
        out_dir[len++] = '/';
        out_dir[len] = '\0';
    }
    size_t sub_len = strlen(sub);
    if(len + sub_len >= out_size) return false;
    memcpy(out_dir + len, sub, sub_len + 1U);
    return true;
}

/* 单次扫描目录建内存索引：定长文件名池从 32 条起倍增扩容，封顶 512 条。
 * 目录打不开不算失败（返回 true，count=0），让 resolve 走 .jpg 猜测路径兜底。
 * 成功后 names 池归调用方，须配对 ui_thumb_dir_index_free。 */
bool ui_thumb_dir_index_build(ui_thumb_dir_index_t * idx, const char * lv_dir)
{
    if(idx == NULL || lv_dir == NULL || lv_dir[0] == '\0') return false;
    memset(idx, 0, sizeof(*idx));

    int w = snprintf(idx->dir, sizeof(idx->dir), "%s", lv_dir);
    if(w < 0 || (size_t)w >= sizeof(idx->dir)) return false;

    /* 去掉末尾多余斜杠以便后续统一拼 '/' */
    size_t dlen = strlen(idx->dir);
    while(dlen > 2U && (idx->dir[dlen - 1U] == '/' || idx->dir[dlen - 1U] == '\\')) {
        idx->dir[--dlen] = '\0';
    }

    lv_fs_dir_t dir;
    if(lv_fs_dir_open(&dir, idx->dir) != LV_FS_RES_OK) {
        return true; /* 允许目录不存在，后续按 .jpg 回落 */
    }

    size_t cap = 32U;
    idx->names = (char *)lv_malloc(cap * UI_THUMB_NAME_MAX);
    if(idx->names == NULL) {
        lv_fs_dir_close(&dir);
        return false;
    }

    char entry[256];
    while(lv_fs_dir_read(&dir, entry, sizeof(entry)) == LV_FS_RES_OK) {
        if(entry[0] == '\0') break; /* 空串 = 枚举结束 */
        if(entry[0] == '.') continue; /* 跳过 "." / ".." 与隐藏文件 */
        if(idx->count >= UI_THUMB_INDEX_LIMIT) {
            idx->truncated = true;
            break;
        }
        if(idx->count == cap) {
            size_t new_cap = cap * 2U;
            if(new_cap > UI_THUMB_INDEX_LIMIT) new_cap = UI_THUMB_INDEX_LIMIT;
            char * grown = (char *)lv_realloc(idx->names, new_cap * UI_THUMB_NAME_MAX);
            if(grown == NULL) {
                idx->truncated = true; /* 扩容失败按截断处理：已收条目仍可用，未命中再兜底扫盘 */
                break;
            }
            idx->names = grown;
            cap = new_cap;
        }
        size_t elen = strlen(entry);
        if(elen >= UI_THUMB_NAME_MAX) continue; /* 超长文件名不入池（未置 truncated，resolve 时仅走 <dir>/<stem>.jpg 猜测路径） */
        char * dst = idx->names + idx->count * UI_THUMB_NAME_MAX;
        memcpy(dst, entry, elen + 1U);
        idx->count++;
    }
    lv_fs_dir_close(&dir);
    return true;
}

void ui_thumb_dir_index_free(ui_thumb_dir_index_t * idx)
{
    if(idx == NULL) return;
    if(idx->names != NULL) {
        lv_free(idx->names);
        idx->names = NULL;
    }
    idx->count = 0U;
    idx->truncated = false;
    idx->dir[0] = '\0';
}

/* 解析缩略图真实路径，三级策略：内存索引按 stem 匹配 -> 索引截断时单次兜底
 * 扫盘 -> 都未命中则猜测 "<dir>/<stem>.jpg"（主控生成的缩略图默认 jpg 命名）。 */
bool ui_thumb_resolve_path(const ui_thumb_dir_index_t * idx,
                           const char * media_file,
                           char * out_path,
                           size_t out_size)
{
    if(idx == NULL || idx->dir[0] == '\0' || media_file == NULL || media_file[0] == '\0' ||
       out_path == NULL || out_size == 0U) {
        return false;
    }

    const char * target = path_basename(media_file);
    for(size_t i = 0; i < idx->count; i++) {
        const char * candidate = idx->names + i * UI_THUMB_NAME_MAX;
        if(same_stem(candidate, target)) {
            int w = snprintf(out_path, out_size, "%s/%s", idx->dir, candidate);
            return w > 0 && (size_t)w < out_size;
        }
    }

    /* 若目录超过 512 项被截断且内存未命中，按单次兜底扫目录。 */
    if(idx->truncated) {
        lv_fs_dir_t dir;
        if(lv_fs_dir_open(&dir, idx->dir) == LV_FS_RES_OK) {
            char entry[256];
            while(lv_fs_dir_read(&dir, entry, sizeof(entry)) == LV_FS_RES_OK) {
                if(entry[0] == '\0') break;
                if(entry[0] == '.') continue;
                if(same_stem(entry, target)) {
                    int w = snprintf(out_path, out_size, "%s/%s", idx->dir, entry);
                    lv_fs_dir_close(&dir);
                    return w > 0 && (size_t)w < out_size;
                }
            }
            lv_fs_dir_close(&dir);
        }
    }

    const char * dot = strrchr(target, '.');
    size_t stem_len = (dot != NULL) ? (size_t)(dot - target) : strlen(target);
    int w = snprintf(out_path, out_size, "%s/%.*s.jpg", idx->dir, (int)stem_len, target);
    return w > 0 && (size_t)w < out_size;
}

/* TJPGD 输入回调：buff!=NULL 读 nbyte 字节；buff==NULL 是 TJPGD 约定的
 * 「跳过 nbyte 字节」语义（用 seek 实现），返回实际处理字节数，0 表示出错中止。 */
static size_t jpeg_input_cb(JDEC * jd, uint8_t * buff, size_t nbyte)
{
    jpeg_decode_ctx_t * ctx = (jpeg_decode_ctx_t *)jd->device;
    if(ctx == NULL) return 0U;

    if(buff != NULL) {
        uint32_t got = 0U;
        if(lv_fs_read(&ctx->file, buff, (uint32_t)nbyte, &got) != LV_FS_RES_OK) return 0U;
        return got;
    }
    return lv_fs_seek(&ctx->file, (uint32_t)nbyte, LV_FS_SEEK_CUR) == LV_FS_RES_OK ? nbyte : 0U;
}

/* TJPGD 输出回调：解码按 MCU 矩形块（rect）分块回调，这里把每块拷入整图
 * RGB888 缓冲的对应位置。rect 是闭区间（right/bottom 含端点），故 +1 求宽。
 * 返回 1 继续解码，0 中止。 */
static int jpeg_output_cb(JDEC * jd, void * bitmap, JRECT * rect)
{
    jpeg_decode_ctx_t * ctx = (jpeg_decode_ctx_t *)jd->device;
    if(ctx == NULL || ctx->buffer == NULL || bitmap == NULL) return 0;

    const uint32_t bpp = 3U;
    const uint8_t * src = (const uint8_t *)bitmap;
    uint32_t rect_w = (uint32_t)(rect->right - rect->left + 1U);

    for(uint32_t y = rect->top; y <= rect->bottom; y++) {
        if(y >= ctx->height) break;
        uint32_t row_off = y * ctx->width;
        for(uint32_t i = 0; i < rect_w; i++) {
            uint32_t x = rect->left + i;
            if(x >= ctx->width) break;
            uint8_t * dst = ctx->buffer + (row_off + x) * bpp;
            dst[0] = src[i * bpp + 0U];
            dst[1] = src[i * bpp + 1U];
            dst[2] = src[i * bpp + 2U];
        }
        src += rect_w * bpp;
    }
    return 1;
}

/* 解码 JPEG 到 ctx->buffer（RGB888），按目标框尺寸选 TJPGD 缩放档，避免整图原尺寸常驻内存。
 * 成功时 buffer 所有权交调用方；失败时内部已释放，ctx->buffer 保证为 NULL。 */
static bool decode_jpeg_rgb888(const char * lv_path, jpeg_decode_ctx_t * ctx,
                               int32_t dst_w, int32_t dst_h)
{
    memset(ctx, 0, sizeof(*ctx));
    if(lv_fs_open(&ctx->file, lv_path, LV_FS_MODE_RD) != LV_FS_RES_OK) return false;

    uint8_t * work = (uint8_t *)lv_malloc(UI_THUMB_WORKBUF_SIZE);
    JDEC * jd = (JDEC *)lv_malloc(sizeof(JDEC));
    if(work == NULL || jd == NULL) {
        lv_free(work);
        lv_free(jd);
        lv_fs_close(&ctx->file);
        return false;
    }

    bool ok = false;
    JRESULT rc = jd_prepare(jd, jpeg_input_cb, work, UI_THUMB_WORKBUF_SIZE, ctx);
    if(rc == JDR_OK) {
        uint8_t scale = (jd->width <= 8192U && jd->height <= 8192U)
                            ? pick_jpeg_scale(jd->width, jd->height, dst_w, dst_h) : 3U;
        ctx->width = ((uint32_t)jd->width + (1U << scale) - 1U) >> scale;
        ctx->height = ((uint32_t)jd->height + (1U << scale) - 1U) >> scale;
        uint64_t bytes64 = (uint64_t)ctx->width * ctx->height * 3U;
        uint32_t bytes = (uint32_t)bytes64;
        if(bytes64 == 0U || bytes64 > UI_THUMB_MAX_BYTES) {
            UI_LOG_WARN("[THUMB] image too large %ux%u path:%s", (unsigned)jd->width, (unsigned)jd->height, lv_path);
        } else {
            ctx->buffer = (uint8_t *)lv_malloc(bytes);
            if(ctx->buffer != NULL) {
                rc = jd_decomp(jd, jpeg_output_cb, scale); /* 输出回调坐标即缩放后坐标系 */
                if(rc == JDR_OK) {
                    ok = true;
                } else {
                    UI_LOG_WARN("[THUMB] jd_decomp failed rc:%d path:%s", (int)rc, lv_path);
                }
            }
        }
    } else {
        UI_LOG_WARN("[THUMB] jd_prepare failed rc:%d path:%s", (int)rc, lv_path);
    }

    lv_free(work);
    lv_free(jd);
    lv_fs_close(&ctx->file);

    if(!ok && ctx->buffer != NULL) {
        lv_free(ctx->buffer);
        ctx->buffer = NULL;
    }
    return ok;
}

/* 安全释放：必须先 lv_image_set_src(NULL) 解除控件对 dsc/pixels 的引用，
 * 再 free 像素 —— 顺序颠倒会让 LVGL 下一次重绘访问已释放缓冲（UAF）。 */
void ui_thumb_release(lv_obj_t * img_obj, ui_thumb_image_t * slot)
{
    if(img_obj != NULL && lv_obj_is_valid(img_obj)) {
        lv_image_set_src(img_obj, NULL);
        lv_obj_set_hidden(img_obj, true);
    }
    if(slot == NULL) return;
    if(slot->pixels != NULL) {
        lv_free(slot->pixels);
        slot->pixels = NULL;
    }
    memset(&slot->dsc, 0, sizeof(slot->dsc));
}

/* 解码并上屏：先 release 旧图（解绑+释放），再解码新图填充槽位 dsc 并绑定控件。
 * 失败时控件保持隐藏，槽位为空，可安全重试下一张。 */
bool ui_thumb_load_to_image(lv_obj_t * img_obj, ui_thumb_image_t * slot, const char * lv_path)
{
    if(img_obj == NULL || slot == NULL || lv_path == NULL || lv_path[0] == '\0') return false;
    ui_thumb_release(img_obj, slot);

    jpeg_decode_ctx_t ctx;
    lv_obj_update_layout(img_obj);
    if(!decode_jpeg_rgb888(lv_path, &ctx, lv_obj_get_width(img_obj), lv_obj_get_height(img_obj))) return false;

    slot->pixels = ctx.buffer;
    slot->dsc.header.magic = LV_IMAGE_HEADER_MAGIC; /* LVGL9 坑：运行时构造的 dsc 必须填 magic，否则 set_src 拒收 */
    slot->dsc.header.cf = LV_COLOR_FORMAT_RGB888;
    slot->dsc.header.w = ctx.width;
    slot->dsc.header.h = ctx.height;
    slot->dsc.header.stride = ctx.width * 3U; /* RGB888 每像素 3 字节，无行对齐填充 */
    slot->dsc.data_size = ctx.width * ctx.height * 3U;
    slot->dsc.data = ctx.buffer;

    lv_image_set_src(img_obj, &slot->dsc);
    lv_obj_set_hidden(img_obj, false);
    return true;
}
