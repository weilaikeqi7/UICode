/*
 * attitude_view.c —— ZK1756 姿态刻度视图的 LVGL 构建/刷新实现。
 *
 * 三套刻度各有实现技巧：Yaw 用 lv_scale 水平模式 + 动态 range 做 ±45° 滑动
 * 窗口；Roll 用超大直径整圆刻度只露左缘弧，靠 rotation 反向旋转；Pitch 用
 * 超长竖直刻度条在小容器内按角度平移裁剪。
 * 交互关系：zk_ipc_bridge.c 的姿态通知 → zk_attitude_update；显隐由
 *           video_ctrl（开关控制）与 menu_view（菜单开合避让）经 set_*_visible 控制。
 *           本文件不发 IPC、不读 state。
 * 生命周期：init 建树并实测 pitch 像素/度；deinit 只 reset 归属结构体的
 *           lv_style_t（控件随 main_screen 销毁）。
 */
#include "ui/products/zk1756/views/attitude_view.h"
#include "ui/base/image_path.h"
#include "ui/products/zk1756/resources/font_table.h"
#include "ui/products/zk1756/views/components.h"
#include "ui/products/zk1756/views/layout_metrics.h"
#include "ui/products/zk1756/views/theme_tokens.h"

#include <string.h>

#define ZK_AZI_WINDOW_DEG     45.0f /* 罗盘窗口半宽：中心 ±45°，共 90° 视野 */
/*
 * Roll 刻度安装偏角（10°）：LVGL 圆刻度 0° 位于 3 点钟方向（顺时针增大），
 * k_roll_labels 中 "0" 处于第 17 个主刻度（17 × 10° = 170°），
 * 再加 10° 旋转即正好对准 9 点钟（180°）的左缘指示箭头。
 */
#define ZK_ROLL_ZERO_ROTATION 10

/* 八方位字母，按 45° 扇区索引 */
static const char * const k_dir8[8] = {
    "N", "NE", "E", "SE", "S", "SW", "W", "NW"
};

/* Roll 标签表：181 刻度=2°/格，major every 5=10° 一主刻度；
 * 空白串占位使主刻度隔位才标数（每 20°），前导空格用于标签视觉对齐 */
static const char * k_roll_labels[] = {
    "     ", "   -160", "     ", "   -140", "     ", "   -120", "     ", "   -100", "     ", "   -80",
    "     ", "   -60",  "     ", "   -40",  "     ", "   -20",  "     ", "   0",    "     ", "   20",
    "     ", "   40",   "     ", "   60",   "     ", "   80",   "     ", "   100",  "     ", "   120",
    "     ", "   140",  "     ", "   160",  "     ", "   180",  NULL
};

/* Pitch 标签表：91 刻度=2°/格，major every 5=10°；同样以空白串隔位标数（每 20°） */
static const char * k_pitch_labels[] = {
    "     ", "-80  ", "     ", "-60  ", "     ", "-40  ", "     ",
    "-20  ", "     ", "0  ",   "     ", "20  ",  "     ", "40  ",
    "     ", "60  ",  "     ", "80  ",  "     ", NULL
};

/* 归一化到 [0,360)，容忍负角与多圈角 */
static float normalize_deg_360(float angle)
{
    while(angle < 0.0f) angle += 360.0f;
    while(angle >= 360.0f) angle -= 360.0f;
    return angle;
}

/* 角度 → 最近八方位字母：+22.5 再除 45 实现四舍五入到扇区；
 * &7 把 360° 边界算出的 idx 8 回卷到 0（N） */
static const char * azimuth_from_deg(float deg)
{
    float angle = normalize_deg_360(deg);
    int idx = (int)((angle + 22.5f) / 45.0f) & 7;
    return k_dir8[idx];
}

/* Roll/Pitch 读数框统一造型：青底半透明 + 描边，宽随内容自适应 */
static void style_degree_box(lv_obj_t * box)
{
    lv_obj_set_size(box, LV_SIZE_CONTENT, ZK_ATT_LABEL_H);
    lv_obj_set_style_radius(box, ZK_ATT_BOX_RADIUS, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(ZK_COLOR_ACCENT_CYAN), 0);
    lv_obj_set_style_bg_opa(box, ZK_OPA_ATT_BOX_BG, 0);
    lv_obj_set_style_border_color(box, lv_color_hex(ZK_COLOR_ATT_BORDER), 0);
    lv_obj_set_style_border_opa(box, 255, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_pad_all(box, ZK_ATT_BOX_PAD, 0);
}

void zk_attitude_view_init(zk_attitude_view_t * v, lv_obj_t * main_screen)
{
    if(v == NULL || main_screen == NULL) return;
    memset(v, 0, sizeof(*v));

    /* ---- 1. 顶部罗盘 Yaw ---- */
    v->yaw_box = zk_panel_create(main_screen);
    lv_obj_set_size(v->yaw_box, ZK_ATT_YAW_W, ZK_ATT_YAW_H);
    lv_obj_align(v->yaw_box, LV_ALIGN_TOP_MID, 0, 0);

    v->yaw_arrow = lv_image_create(v->yaw_box);
    lv_image_set_src(v->yaw_arrow, IMAGES_PATH "arrowyawimage.png");
    lv_obj_align(v->yaw_arrow, LV_ALIGN_TOP_MID, 0, ZK_ATT_YAW_ARROW_Y);

    v->yaw_scale_box = zk_panel_create(v->yaw_box);
    lv_obj_set_size(v->yaw_scale_box, lv_pct(100), lv_pct(100));
    lv_obj_align(v->yaw_scale_box, LV_ALIGN_TOP_LEFT, 0, 0);

    v->yaw_scale = lv_scale_create(v->yaw_scale_box);
    lv_obj_set_size(v->yaw_scale, ZK_ATT_YAW_SCALE_W, ZK_ATT_YAW_H);
    lv_obj_align(v->yaw_scale, LV_ALIGN_TOP_MID, 0, 0);
    lv_scale_set_mode(v->yaw_scale, LV_SCALE_MODE_HORIZONTAL_BOTTOM);
    /* range 随姿态动态改为 [center-45, center+45]，实现窗口滑动 */
    lv_scale_set_range(v->yaw_scale, -(int32_t)ZK_AZI_WINDOW_DEG, (int32_t)ZK_AZI_WINDOW_DEG);
    /* 只留左/中/右 3 个主刻度，对应 yaw_labels 三个方位字母 */
    lv_scale_set_total_tick_count(v->yaw_scale, 3);
    lv_scale_set_major_tick_every(v->yaw_scale, 1);
    lv_scale_set_label_show(v->yaw_scale, true);

    lv_style_init(&v->yaw_ind_style);
    lv_style_set_text_font(&v->yaw_ind_style, zk_fonts()->semibold_18);
    lv_style_set_text_color(&v->yaw_ind_style, lv_color_hex(ZK_COLOR_TEXT_WHITE));
    lv_style_set_line_color(&v->yaw_ind_style, lv_color_hex(ZK_COLOR_TEXT_WHITE));
    lv_style_set_line_opa(&v->yaw_ind_style, LV_OPA_COVER);
    lv_style_set_length(&v->yaw_ind_style, ZK_ATT_YAW_TICK_LEN);
    lv_style_set_line_width(&v->yaw_ind_style, ZK_ATT_YAW_TICK_W);
    lv_obj_add_style(v->yaw_scale, &v->yaw_ind_style, LV_PART_INDICATOR);

    lv_style_init(&v->yaw_minor_style);
    lv_style_set_line_color(&v->yaw_minor_style, lv_color_hex(ZK_COLOR_TEXT_WHITE));
    lv_style_set_line_opa(&v->yaw_minor_style, LV_OPA_COVER);
    /* 次刻度长度/线宽置 0：隐藏次刻度但保留主刻度布局 */
    lv_style_set_length(&v->yaw_minor_style, 0);
    lv_style_set_line_width(&v->yaw_minor_style, 0);
    lv_obj_add_style(v->yaw_scale, &v->yaw_minor_style, LV_PART_ITEMS);

    lv_style_init(&v->yaw_main_style);
    /* 水平模式无底弧，仅保留与老工程一致的清理样式；竖直主轴线宽在 pitch_scale 用 line_width=0 隐藏 */
    lv_style_set_arc_width(&v->yaw_main_style, 0);
    lv_obj_add_style(v->yaw_scale, &v->yaw_main_style, LV_PART_MAIN);

    v->yaw_labels[0] = "NW";
    v->yaw_labels[1] = "N";
    v->yaw_labels[2] = "NE";
    v->yaw_labels[3] = NULL;
    lv_scale_set_text_src(v->yaw_scale, v->yaw_labels);
    /* 箭头先于刻度创建，提到最前避免被后建的 scale 盖住 */
    lv_obj_move_foreground(v->yaw_arrow);

    /* ---- 2. 左侧横滚 Roll ---- */
    v->roll_box = zk_panel_create(main_screen);
    lv_obj_set_size(v->roll_box, ZK_ATT_ROLL_W, ZK_ATT_ROLL_H);
    lv_obj_align(v->roll_box, LV_ALIGN_LEFT_MID, ZK_ATT_ROLL_X, 0);

    v->roll_scale_box = zk_panel_create(v->roll_box);
    lv_obj_set_size(v->roll_scale_box, ZK_ATT_ROLL_SCALE_BOX_W, ZK_ATT_ROLL_SCALE_BOX_H);
    lv_obj_align(v->roll_scale_box, LV_ALIGN_TOP_RIGHT, 0, 0);

    v->roll_label_box = zk_panel_create(v->roll_box);
    style_degree_box(v->roll_label_box);
    /* 对齐底部左侧（老 ui_panel_create 默认 LV_ALIGN_BOTTOM_LEFT），避免压住上端刻度、与右侧 Pitch 对称 */
    lv_obj_align(v->roll_label_box, LV_ALIGN_BOTTOM_LEFT, ZK_ATT_ROLL_LABEL_X, 0);

    v->roll_label = lv_label_create(v->roll_label_box);
    lv_obj_center(v->roll_label);
    lv_label_set_text(v->roll_label, "0°");
    lv_obj_set_style_text_color(v->roll_label, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(v->roll_label, zk_fonts()->semibold_18, 0);

    v->roll_arrow = lv_image_create(v->roll_box);
    lv_image_set_src(v->roll_arrow, IMAGES_PATH "arrowrollimage.png");
    lv_obj_set_align(v->roll_arrow, LV_ALIGN_LEFT_MID);

    v->roll_scale = lv_scale_create(v->roll_scale_box);
    /* 直径远超容器的整圆刻度：容器只露出左缘一段弧，近似直线刻度带；
     * 旋转整圆即可让不同角度对准左缘箭头，无需重排刻度 */
    lv_obj_set_size(v->roll_scale, ZK_ATT_ROLL_ARC_D, ZK_ATT_ROLL_ARC_D);
    lv_obj_set_align(v->roll_scale, LV_ALIGN_LEFT_MID);
    lv_scale_set_mode(v->roll_scale, LV_SCALE_MODE_ROUND_INNER);
    /* 181 刻度铺满 360° = 2°/格；每 5 格一主刻度 = 10° */
    lv_scale_set_total_tick_count(v->roll_scale, 181);
    lv_scale_set_major_tick_every(v->roll_scale, 5);
    lv_scale_set_label_show(v->roll_scale, true);
    lv_scale_set_text_src(v->roll_scale, k_roll_labels);

    lv_style_init(&v->roll_ind_style);
    lv_style_set_text_font(&v->roll_ind_style, zk_fonts()->semibold_18);
    lv_style_set_text_color(&v->roll_ind_style, lv_color_hex(ZK_COLOR_TEXT_WHITE));
    lv_style_set_line_color(&v->roll_ind_style, lv_color_hex(ZK_COLOR_ACCENT_CYAN));
    lv_style_set_line_opa(&v->roll_ind_style, LV_OPA_COVER);
    lv_style_set_length(&v->roll_ind_style, ZK_ATT_TICK_MAJOR);
    lv_style_set_line_width(&v->roll_ind_style, 2);
    lv_obj_add_style(v->roll_scale, &v->roll_ind_style, LV_PART_INDICATOR);

    lv_style_init(&v->roll_minor_style);
    lv_style_set_line_color(&v->roll_minor_style, lv_color_hex(ZK_COLOR_TEXT_WHITE));
    lv_style_set_line_opa(&v->roll_minor_style, LV_OPA_COVER);
    lv_style_set_length(&v->roll_minor_style, ZK_ATT_TICK_MINOR);
    lv_style_set_line_width(&v->roll_minor_style, 2);
    lv_obj_add_style(v->roll_scale, &v->roll_minor_style, LV_PART_ITEMS);

    lv_style_init(&v->roll_main_style);
    /* arc_width 0：去掉整圆底弧，只留刻度与标签 */
    lv_style_set_arc_width(&v->roll_main_style, 0);
    lv_obj_add_style(v->roll_scale, &v->roll_main_style, LV_PART_MAIN);

    lv_scale_set_angle_range(v->roll_scale, 360);
    /* 初始旋转 +10°：LVGL 0° 在 3 点钟，主刻度下标 17("0") 为 170°，+10° 恰好对准 9 点钟(180°)左缘箭头（update 时再减 roll） */
    lv_scale_set_rotation(v->roll_scale, ZK_ROLL_ZERO_ROTATION);
    lv_obj_align_to(v->roll_arrow, v->roll_scale, LV_ALIGN_OUT_LEFT_MID, ZK_ATT_ROLL_ARROW_DX, 0);

    /* ---- 3. 右侧俯仰 Pitch ---- */
    v->pitch_box = zk_panel_create(main_screen);
    lv_obj_set_size(v->pitch_box, ZK_ATT_PITCH_W, ZK_ATT_PITCH_H);
    lv_obj_align(v->pitch_box, LV_ALIGN_RIGHT_MID, ZK_ATT_PITCH_X, 0);

    v->pitch_scale_box = zk_panel_create(v->pitch_box);
    lv_obj_set_size(v->pitch_scale_box, lv_pct(100), ZK_ATT_PITCH_SCALE_BOX_H);
    lv_obj_align(v->pitch_scale_box, LV_ALIGN_TOP_MID, 0, 0);

    v->pitch_label_box = zk_panel_create(v->pitch_box);
    style_degree_box(v->pitch_label_box);
    lv_obj_align(v->pitch_label_box, LV_ALIGN_BOTTOM_MID, 0, 0);

    v->pitch_label = lv_label_create(v->pitch_label_box);
    lv_obj_center(v->pitch_label);
    lv_label_set_text(v->pitch_label, "0°");
    lv_obj_set_style_text_color(v->pitch_label, lv_color_hex(ZK_COLOR_TEXT_WHITE), 0);
    lv_obj_set_style_text_font(v->pitch_label, zk_fonts()->semibold_18, 0);

    v->pitch_arrow = lv_image_create(v->pitch_box);
    lv_image_set_src(v->pitch_arrow, IMAGES_PATH "arrowpitchimage.png");
    lv_obj_set_align(v->pitch_arrow, LV_ALIGN_RIGHT_MID);

    v->pitch_scale = lv_scale_create(v->pitch_scale_box);
    /* 刻度条高 ZK_ATT_PITCH_SCALE_H 远超容器：update 时整体平移，
     * 由 scale_box 裁剪出当前角度附近的一段，实现滚动效果 */
    lv_obj_set_size(v->pitch_scale, ZK_ATT_PITCH_SCALE_W, ZK_ATT_PITCH_SCALE_H);
    lv_scale_set_mode(v->pitch_scale, LV_SCALE_MODE_VERTICAL_LEFT);
    lv_obj_set_align(v->pitch_scale, LV_ALIGN_CENTER);
    /* -90..90 共 91 刻度 = 2°/格；每 5 格一主刻度 = 10° */
    lv_scale_set_range(v->pitch_scale, -90, 90);
    lv_scale_set_total_tick_count(v->pitch_scale, 91);
    lv_scale_set_major_tick_every(v->pitch_scale, 5);
    lv_scale_set_label_show(v->pitch_scale, true);
    lv_scale_set_text_src(v->pitch_scale, k_pitch_labels);

    lv_style_init(&v->pitch_ind_style);
    lv_style_set_text_font(&v->pitch_ind_style, zk_fonts()->semibold_18);
    lv_style_set_text_color(&v->pitch_ind_style, lv_color_hex(ZK_COLOR_TEXT_WHITE));
    lv_style_set_line_color(&v->pitch_ind_style, lv_color_hex(ZK_COLOR_ACCENT_CYAN));
    lv_style_set_line_opa(&v->pitch_ind_style, LV_OPA_COVER);
    lv_style_set_length(&v->pitch_ind_style, ZK_ATT_TICK_MAJOR);
    lv_style_set_line_width(&v->pitch_ind_style, 2);
    lv_obj_add_style(v->pitch_scale, &v->pitch_ind_style, LV_PART_INDICATOR);

    lv_style_init(&v->pitch_minor_style);
    lv_style_set_line_color(&v->pitch_minor_style, lv_color_hex(ZK_COLOR_TEXT_WHITE));
    lv_style_set_line_opa(&v->pitch_minor_style, LV_OPA_COVER);
    lv_style_set_length(&v->pitch_minor_style, ZK_ATT_TICK_MINOR);
    lv_style_set_line_width(&v->pitch_minor_style, 2);
    lv_obj_add_style(v->pitch_scale, &v->pitch_minor_style, LV_PART_ITEMS);

    lv_style_init(&v->pitch_main_style);
    /* line_width 0：去掉竖直刻度的主轴线，只留刻度与标签 */
    lv_style_set_line_width(&v->pitch_main_style, 0);
    lv_obj_add_style(v->pitch_scale, &v->pitch_main_style, LV_PART_MAIN);

    lv_obj_align_to(v->pitch_arrow, v->pitch_scale, LV_ALIGN_OUT_RIGHT_MID, ZK_ATT_PITCH_ARROW_DX, 0);
    /* 先强制结算布局再取实际高度：换算像素/度供 update 平移用（180° 全量程） */
    lv_obj_update_layout(v->pitch_scale);
    int32_t h = lv_obj_get_height(v->pitch_scale);
    v->pitch_px_per_deg = (h > 0) ? ((float)h / 180.0f) : 0.0f;
    v->pitch_initialized = true;
    v->styles_inited = true;
}

void zk_attitude_view_deinit(zk_attitude_view_t * v)
{
    if(v == NULL) return;
    /* 控件随 main_screen 销毁；这里只需 reset 结构体持有的样式，防止重复 init 泄漏 */
    if(v->styles_inited) {
        lv_style_reset(&v->yaw_ind_style);
        lv_style_reset(&v->yaw_minor_style);
        lv_style_reset(&v->yaw_main_style);
        lv_style_reset(&v->roll_ind_style);
        lv_style_reset(&v->roll_minor_style);
        lv_style_reset(&v->roll_main_style);
        lv_style_reset(&v->pitch_ind_style);
        lv_style_reset(&v->pitch_minor_style);
        lv_style_reset(&v->pitch_main_style);
        v->styles_inited = false;
    }
    memset(v, 0, sizeof(*v));
}

/* 姿态刷新：Yaw 滑窗 / Roll 旋转 / Pitch 平移三条路径互不影响，各自判空 */
void zk_attitude_update(zk_attitude_view_t * v, float yaw_deg, float roll_deg, float pitch_deg)
{
    if(v == NULL) return;

    /* Yaw */
    if(v->yaw_scale != NULL) {
        float raw = normalize_deg_360(yaw_deg);
        if(!v->yaw_initialized) {
            v->yaw_unwrapped = raw;
            v->last_yaw_raw = raw;
            v->yaw_initialized = true;
        } else {
            /* 解卷绕：相邻差值超 ±180 视为跨 0/360 圈，折算成短弧差再累加，
             * 得到连续角，避免窗口在正北处瞬移 360° */
            float diff = raw - v->last_yaw_raw;
            if(diff > 180.0f) diff -= 360.0f;
            if(diff < -180.0f) diff += 360.0f;
            v->yaw_unwrapped += diff;
            v->last_yaw_raw = raw;
        }
        float center = v->yaw_unwrapped;
        lv_scale_set_range(v->yaw_scale,
                           (int32_t)(center - ZK_AZI_WINDOW_DEG),
                           (int32_t)(center + ZK_AZI_WINDOW_DEG));
        /* 三个主刻度标签按窗口左/中/右角度重算方位字母 */
        v->yaw_labels[0] = azimuth_from_deg(center - ZK_AZI_WINDOW_DEG);
        v->yaw_labels[1] = azimuth_from_deg(center);
        v->yaw_labels[2] = azimuth_from_deg(center + ZK_AZI_WINDOW_DEG);
        v->yaw_labels[3] = NULL;
        lv_scale_set_text_src(v->yaw_scale, v->yaw_labels);
        lv_obj_invalidate(v->yaw_scale);
    }

    /* Roll */
    if(v->roll_scale != NULL) {
        if(roll_deg > 180.0f) roll_deg = 180.0f;
        if(roll_deg < -180.0f) roll_deg = -180.0f;
        /* 反向旋转整圆：rotation = 安装偏角 - roll，使当前 roll 刻度转到左缘箭头处 */
        lv_scale_set_rotation(v->roll_scale, ZK_ROLL_ZERO_ROTATION - (int32_t)roll_deg);
        if(v->roll_label != NULL) {
            lv_label_set_text_fmt(v->roll_label, "%.2f°", (double)roll_deg);
        }
    }

    /* Pitch */
    if(v->pitch_scale != NULL && v->pitch_initialized && v->pitch_px_per_deg > 0.0f) {
        if(pitch_deg > 90.0f) pitch_deg = 90.0f;
        if(pitch_deg < -90.0f) pitch_deg = -90.0f;
        /* 长刻度条按 y = pitch * 像素/度 平移（pitch>0 向下移把上半区正刻度对准中位箭头，pitch<0 向上移把下半区负刻度对准箭头），容器裁剪露出当前角度段 */
        lv_obj_set_y(v->pitch_scale, (int32_t)(pitch_deg * v->pitch_px_per_deg));
        if(v->pitch_label != NULL) {
            lv_label_set_text_fmt(v->pitch_label, "%.2f°", (double)pitch_deg);
        }
    }
}

void zk_attitude_set_compass_visible(zk_attitude_view_t * v, bool visible)
{
    if(v == NULL || v->yaw_box == NULL) return;
    lv_obj_set_hidden(v->yaw_box, !visible);
}

/* 倾斜显隐：Pitch 在右侧不受菜单影响；Roll 在左侧与层叠菜单重叠，
 * 菜单打开时即使开关为开也强制隐藏（避让） */
void zk_attitude_set_tilt_visible(zk_attitude_view_t * v, bool visible, bool menu_open)
{
    if(v == NULL) return;
    if(v->pitch_box != NULL) lv_obj_set_hidden(v->pitch_box, !visible);
    if(v->roll_box != NULL) lv_obj_set_hidden(v->roll_box, !(visible && !menu_open));
}

void zk_attitude_set_roll_visible(zk_attitude_view_t * v, bool visible)
{
    if(v == NULL || v->roll_box == NULL) return;
    lv_obj_set_hidden(v->roll_box, !visible);
}
