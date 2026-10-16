//
// 顶层菜单数据表 + 初始状态
//
// 三页（contpage1/2/3）共用这一张表，按每页 MENU_TOP_ROWS_PER_PAGE 行自动
// 切分。要「加一行 / 插一行 / 调顺序」，只改本表（并按需在 menu_model.h
// 里加一个 MENU_ID_xxx）。
//

#include "menu_pages.h"
#include "menu_builder.h"
#include "ui.h"
#include "reticle_model.h"
#include "menu_event_internal.h"

/* 20 行循环列表（顺序 = 原 page1 → page2 → page3）。 */
static const menu_row_desc_t kTopRows[] = {
    /* ---- 第一页 ---- */
    { IMAGES_PATH "LRF.png",        "OFF",       MENU_ROW_LABEL_ENTER,  MENU_ID_LRF,
      "LRF",                ui_event_rowlrf },
    { IMAGES_PATH "ImageMode.png",  "White Hot", MENU_ROW_LABEL_ENTER,  MENU_ID_IMGMODE,
      "Image Mode",         ui_event_rowimagemode },
    { IMAGES_PATH "Brightness.png", NULL,        MENU_ROW_LABEL,        MENU_ID_BRIGHT,
      "Brightness",         ui_event_rowbrightness },
    { IMAGES_PATH "Contrast.png",   NULL,        MENU_ROW_LABEL,        MENU_ID_CONTRAST,
      "Contrast",           ui_event_rowcontrast },
    { IMAGES_PATH "Sharpness.png",  NULL,        MENU_ROW_LABEL,        MENU_ID_SHARP,
      "Sharpness",          ui_event_rowsharpness },
    { IMAGES_PATH "Extend.png",     NULL,        MENU_ROW_SWITCH,       MENU_ID_EXPAND,
      "Extend",             ui_event_rowexpansion },
    { IMAGES_PATH "PIP.png",        NULL,        MENU_ROW_SWITCH,       MENU_ID_PIP,
      "PIP",                ui_event_rowpip },
    /* ---- 第二页 ---- */
    { IMAGES_PATH "Wi-Fi.png",      NULL,        MENU_ROW_SWITCH,       MENU_ID_WIFI,
      "Wi-Fi",              ui_event_rowwifi },
    { IMAGES_PATH "Tilt.png",       NULL,        MENU_ROW_SWITCH,       MENU_ID_TILT,
      "Tilt",               ui_event_rowtilt },
    { IMAGES_PATH "Compass.png",    NULL,        MENU_ROW_SWITCH,       MENU_ID_COMPASS,
      "Compass",            ui_event_rowcompass },
    { IMAGES_PATH "Reticle.png",    NULL,        MENU_ROW_ENTER,        MENU_ID_RETICLE,
      "Reticle",            ui_event_rowreticle },
    { IMAGES_PATH "Ballistic.png",  NULL,        MENU_ROW_SWITCH,       MENU_ID_BALLISTIC,
      "Ballistic",          ui_event_rowballistic },
    { IMAGES_PATH "Microphone.png", NULL,        MENU_ROW_SWITCH,       MENU_ID_MIC,
      "Microphone",         ui_event_rowmic },
    { IMAGES_PATH "RAVRecording.png", NULL,      MENU_ROW_SWITCH,       MENU_ID_RAV,
      "RAV Recording",      ui_event_rowrav },
    /* ---- 第三页 ---- */
    { IMAGES_PATH "StandbyTimer.png", NULL,      MENU_ROW_ENTER,        MENU_ID_STANDBY,
      "Standby Timer",      ui_event_rowstandby },
    { IMAGES_PATH "CompassCalibration.png", NULL, MENU_ROW_ENTER,       MENU_ID_CCALIB,
      "Compass Calibration", ui_event_rowcompasscalibration },
    { IMAGES_PATH "DeadPixelRepair.png", NULL,   MENU_ROW_ENTER,        MENU_ID_DEADPIXEL,
      "Dead Pixel Repair",  ui_event_rowdeadpixel },
    { IMAGES_PATH "StatusBar.png",  NULL,        MENU_ROW_SWITCH,       MENU_ID_STATUSBAR,
      "Status Bar",         ui_event_rowstatusbar },
    { IMAGES_PATH "PlayBack.png",   NULL,        MENU_ROW_ENTER,        MENU_ID_PLAYBACK,
      "Playback",           ui_event_rowdeletefile },
    { IMAGES_PATH "Setting.png",    NULL,        MENU_ROW_ENTER,        MENU_ID_SETTING,
      "Setting",            ui_event_rowsetting },
};

static const menu_page_desc_t kTopMenu = {
    kTopRows,
    (uint16_t)(sizeof(kTopRows) / sizeof(kTopRows[0])),
};

const menu_page_desc_t * menu_top_menu(void)
{
    return &kTopMenu;
}

/* 把构建出的行控件回填到既有 ui_row* 全局变量。 */
void menu_bind_row_global(uint8_t id, lv_obj_t * row)
{
    switch(id) {
    case MENU_ID_LRF:       ui_rowlrf = row; break;
    case MENU_ID_IMGMODE:   ui_rowimagemode = row; break;
    case MENU_ID_BRIGHT:    ui_rowbrightness = row; break;
    case MENU_ID_CONTRAST:  ui_rowcontrast = row; break;
    case MENU_ID_SHARP:     ui_rowsharpness = row; break;
    case MENU_ID_EXPAND:    ui_rowexpansion = row; break;
    case MENU_ID_PIP:       ui_rowpip = row; break;
    case MENU_ID_WIFI:      ui_rowwifi = row; break;
    case MENU_ID_TILT:      ui_rowtilt = row; break;
    case MENU_ID_COMPASS:   ui_rowcompass = row; break;
    case MENU_ID_RETICLE:   ui_rowreticle = row; break;
    case MENU_ID_BALLISTIC: ui_rowballistic = row; break;
    case MENU_ID_MIC:       ui_rowmic = row; break;
    case MENU_ID_RAV:       ui_rowrav = row; break;
    case MENU_ID_STANDBY:   ui_rowstandby = row; break;
    case MENU_ID_CCALIB:    ui_rowcompasscalibration = row; break;
    case MENU_ID_DEADPIXEL: ui_rowdeadpixel = row; break;
    case MENU_ID_STATUSBAR: ui_rowstatusbar = row; break;
    case MENU_ID_PLAYBACK:  ui_rowdeletefile = row; break;
    case MENU_ID_SETTING:   ui_rowsetting = row; break;
    default: break;
    }
}

/* 构建后应用初始状态（原先写在各 ui_row*_create 之后的初始化代码）。 */
void menu_top_apply_initial_state(void)
{
    /* 亮度 / 对比度 / 锐度 数值 */
    char buf[16];
    lv_snprintf(buf, sizeof(buf), "%d", (int)Brightness);
    menu_row_set_item(MENU_ID_BRIGHT, buf);
    lv_snprintf(buf, sizeof(buf), "%d", (int)Contrast);
    menu_row_set_item(MENU_ID_CONTRAST, buf);
    lv_snprintf(buf, sizeof(buf), "%d", (int)Sharpness);
    menu_row_set_item(MENU_ID_SHARP, buf);

    /* 默认开启的开关 */
    menu_row_refresh_switch(MENU_ID_STATUSBAR, true);

    /* Tilt：开启时同步勾选并显示俯仰/横滚条 */
    if(g_tilt == ON) {
        menu_row_refresh_switch(MENU_ID_TILT, true);
        lv_obj_set_hidden(ui_controll, false);
        lv_obj_set_hidden(ui_contpitch, false);
    }

    /* Compass：开启时同步勾选并显示偏航条 */
    if(g_compass == ON) {
        menu_row_refresh_switch(MENU_ID_COMPASS, true);
        lv_obj_set_hidden(ui_contyaw, false);
    }
}
