//
// Created by 19108 on 25-7-26.
//

#ifndef UI_MENUCONTENT_H
#define UI_MENUCONTENT_H

#include "ui.h"

enum item_state { NAVIGATION_STATE, SELECT_STATE };

typedef struct {
    uint32_t current_items;     // 当前菜单项数目
    uint32_t current_index;     // 当前菜单项索引
    uint8_t current_item_state; // 当前菜单项状态 (NAVIGATION/SELECT)
    uint8_t current_menu_state; // 当前菜单选项
} MenuState;

typedef struct {
    const char* des[10]; // 选项描述数组（直接内置）
    int count;           // 选项数量
    int index;           // 当前选中索引
} Item;

typedef struct {
    Item dayNight;     // 日夜切换
    Item fusionMode;   // 融合模式切换
    Item detectSwitch; // 识别开关
} ImageModeMenu;

typedef struct {
    int8_t brightness; // 亮度调整
    int8_t contrast;   // 对比度
    Item fogSwitch;    //透雾开关
    int8_t fogStrength; //透雾强度
} VisibleParamMenu;

typedef struct {
    int8_t brightness; // 亮度调整
    int8_t contrast;   // 对比度
} InfraredParamMenu;

typedef struct {
    Item power;      // 开关
    Item mode;       // 模式
    Item coordinate; // 坐标系
} GpsMenu;

typedef struct {
    Item power;
    int total;
    int ui_int;
    int ui_frac;
    bool neg_zero;
} CompassMenu;

typedef struct {
    Item language;
    Item wifi;
} SetMenu;

typedef struct {
    Item pseudo;
    int pre_index;
} PseudoMenu;

typedef struct {
    Item power;
    Item frequency;
    Item duration;
} RangeMenu;

typedef struct {
    Item pipPower;
    Item expPower;
    Item zoom;         // 放大倍率
    int8_t brightness; // 亮度调整
    int8_t contrast;   // 对比度
} DisplayMenu;

typedef struct {
    Item up;
    Item down;
    Item left;
    Item right;
    int horizontal;
    int vertical;
} Holder;

typedef struct {
    uint32_t bpnum;
    uint32_t threshold_min;
    uint32_t threshold;
    uint32_t threshold_max;
} BadPoint;

extern MenuState menu_state;
extern ImageModeMenu imageModeMenu;
extern VisibleParamMenu visibleParamMenu;
extern InfraredParamMenu infraredParamMenu;
extern CompassMenu compassMenu;
extern SetMenu setMenu;
extern PseudoMenu pseudoMenu;
extern RangeMenu rangeMenu;
extern DisplayMenu display;

void ui_MenuContent_1(void);
void ui_MenuContent_2(void);
void ui_MenuContent_3(void);
void ui_MenuContent_3_1(void);
void ui_MenuContent_4(void);
void ui_MenuContent_5(void);
void ui_MenuContent_6(void);
void ui_MenuContent_7(void);
void ui_MenuContent_8(void);
void ui_MenuContent_9(void);
void ui_MenuContent_11(void);
void ui_MenuContent_12(void);
void ui_MenuContent_13(void);
void ui_MenuContent_14(void);
void group_add_menu_item(void);

#endif //UI_MENUCONTENT_H
