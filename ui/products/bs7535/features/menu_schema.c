/*
 * menu_schema.c —— BS7535 方案A 全菜单结构、DeviceAbility 运行期裁剪与文案装配单一真源。
 *
 * 功能语义以真实 rg26a 主控与 9341 协议为准；本文件只描述行顺序、稳定 cmd_id 与显示值。
 */
#include "ui/products/bs7535/features/menu_schema.h"
#include "ui/base/log.h"
#include "ui/products/bs7535/features/capture_ctrl.h"
#include "ui/base/log.h"
#include "ui/kit/i18n.h"
#include "ui/base/log.h"

#include <stdio.h>
#include <string.h>

static void add_row(bs_page_model_t * m, uint16_t id, bs_icon_id_t icon, bs_row_kind_t kind,
                    const char * label, const char * val, bool sw)
{
    if(m == NULL) return;
    if(m->item_count >= BS_DRAWER_MAX_ROWS) {
        UI_LOG_WARN("[BS][MENU] row dropped (max %u): %s", (unsigned)BS_DRAWER_MAX_ROWS, label ? label : "");
        return;
    }
    bs_drawer_item_t * r = &m->items[m->item_count++];
    r->cmd_id = id;
    r->icon = icon;
    r->kind = kind;
    r->sw_checked = sw;
    r->indented = false;
    snprintf(r->label, sizeof(r->label), "%s", label ? label : "");
    snprintf(r->value, sizeof(r->value), "%s", val ? val : "");
}

static void add_sub_row(bs_page_model_t * m, uint16_t id, bs_row_kind_t kind,
                        const char * label, const char * val, bool sw)
{
    add_row(m, id, BS_ICON_NONE, kind, label, val, sw);
    if(m != NULL && m->item_count > 0U) {
        m->items[m->item_count - 1U].indented = true;
    }
}

static const char * on_off_str(bool v)
{
    return ui_i18n_text(v ? "on" : "off");
}

static void fmt_minutes(int16_t sec, char * buf, size_t cap)
{
    if(sec <= 0) {
        snprintf(buf, cap, "%s", ui_i18n_text("never"));
    } else {
        snprintf(buf, cap, "%dm", (int)(sec / 60));
    }
}

void bs_menu_build_page_model(const bs_state_t * st, bs_menu_page_t page, bs_page_model_t * out)
{
    if(st == NULL || out == NULL) return;
    memset(out, 0, sizeof(*out));
    out->parent_page = BS_PAGE_L1;

    char vbuf[64];
    const bs_reticle_gun_t * gun = bs_reticle_cur_gun_const(&st->reticle);

    switch(page) {
        case BS_PAGE_L1: {
            out->icon = BS_ICON_GEAR;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("l1Title"));
            snprintf(out->tag, sizeof(out->tag), "L1");
            out->parent_page = BS_PAGE_LIVE;

            /* cmd_id 固定，运行期能力裁剪不改变后续路由。
             * 顺序：01 观察 / 02 可见光 / 03 红外 / 04 罗盘 / 05 拍照与录像(cmd 10) /
             *       06 分划板 / 07 系统 / 08 伪彩 / 09 回放 / 10 测距 / 11 显示。 */
            add_row(out, 0, BS_ICON_EYE, BS_ROW_SUBMENU, ui_i18n_text("l1Observe"),
                    ui_i18n_text(st->main_mode == 0U ? "visible" : (st->main_mode == 1U ? "infrared" : "fusion")), false);
            if(st->ability.camera > 0U) {
                add_row(out, 1, BS_ICON_SUN, BS_ROW_SUBMENU, ui_i18n_text("l1VisIsp"), "", false);
            }
            if(st->ability.infrared > 0U) {
                add_row(out, 2, BS_ICON_FLAME, BS_ROW_SUBMENU, ui_i18n_text("l1IrIsp"), "", false);
            }
            if(st->ability.compass > 0U) {
                add_row(out, 3, BS_ICON_COMPASS, BS_ROW_SUBMENU, ui_i18n_text("l1Compass"),
                        on_off_str(st->compass_on), false);
            }
            add_row(out, 10, BS_ICON_CAMERA, BS_ROW_SUBMENU, ui_i18n_text("l1Capture"), "", false);
            add_row(out, 4, BS_ICON_TARGET, BS_ROW_SUBMENU, ui_i18n_text("l1Reticle"),
                    on_off_str(st->reticle.visible), false);
            add_row(out, 5, BS_ICON_GEAR, BS_ROW_SUBMENU, ui_i18n_text("l1System"), "", false);
            if(st->ability.infrared > 0U) {
                add_row(out, 6, BS_ICON_PALETTE, BS_ROW_SUBMENU, ui_i18n_text("l1Pseudo"),
                        ui_i18n_text(bs_pseudo_color_key(st->pseudo_color)), false);
            }
            add_row(out, 7, BS_ICON_PLAYBACK, BS_ROW_SUBMENU, ui_i18n_text("l1Playback"), "", false);
            if(st->ability.range_finder > 0U) {
                add_row(out, 8, BS_ICON_RULER, BS_ROW_SUBMENU, ui_i18n_text("l1Lrf"),
                        on_off_str(st->lrf_power_on), false);
            }
            add_row(out, 9, BS_ICON_DISPLAY, BS_ROW_SUBMENU, ui_i18n_text("l1Display"), "", false);
            break;
        }

        case BS_PAGE_OBSERVE: {
            out->icon = BS_ICON_EYE;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleObserve"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");

            add_row(out, 0, BS_ICON_EYE, BS_ROW_VALUE, ui_i18n_text("dayNight"),
                    ui_i18n_text(st->vis_day_night == 0U ? "day" : "night"), false);
            add_row(out, 1, BS_ICON_DISPLAY, BS_ROW_VALUE, ui_i18n_text("mainScreenMode"),
                    ui_i18n_text(st->main_mode == 0U ? "visible" : (st->main_mode == 1U ? "infrared" : "fusion")), false);
            add_row(out, 2, BS_ICON_TARGET, BS_ROW_TOGGLE, ui_i18n_text("targetRecog"), "", st->recognition_on);
            break;
        }

        case BS_PAGE_PSEUDO: {
            out->icon = BS_ICON_PALETTE;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titlePseudo"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");
            add_row(out, 0, BS_ICON_PALETTE, BS_ROW_VALUE, ui_i18n_text("pseudoMode"),
                    ui_i18n_text(bs_pseudo_color_key(st->pseudo_color)), false);
            break;
        }

        case BS_PAGE_VIS_ISP: {
            out->icon = BS_ICON_SUN;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleVisIsp"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");

            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->vis_brightness);
            add_row(out, 0, BS_ICON_SUN, BS_ROW_VALUE, ui_i18n_text("brightness"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->vis_contrast);
            add_row(out, 1, BS_ICON_CONTRAST, BS_ROW_VALUE, ui_i18n_text("contrast"), vbuf, false);
            add_row(out, 2, BS_ICON_EYE, BS_ROW_TOGGLE, ui_i18n_text("fogSwitch"), "", st->fog_on);
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->fog_intensity);
            add_row(out, 3, BS_ICON_CONTRAST, BS_ROW_VALUE, ui_i18n_text("fogIntensity"), vbuf, false);
            add_row(out, 7, BS_ICON_CONTRAST, BS_ROW_VALUE, ui_i18n_text("visEnhance"),
                    ui_i18n_text(st->vis_enhance_auto ? "auto" : "manual"), false);
            if(!st->vis_enhance_auto) {
                snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->vis_enhance_strength);
                add_sub_row(out, 8, BS_ROW_VALUE, ui_i18n_text("visEnhanceStrength"), vbuf, false);
            }
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->vis_saturation);
            add_row(out, 4, BS_ICON_PALETTE, BS_ROW_VALUE, ui_i18n_text("saturation"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->vis_hue);
            add_row(out, 5, BS_ICON_PALETTE, BS_ROW_VALUE, ui_i18n_text("hue"), vbuf, false);
            add_row(out, 6, BS_ICON_GEAR, BS_ROW_SUBMENU, ui_i18n_text("visExpEntry"), "", false);
            break;
        }

        case BS_PAGE_VIS_EXP: {
            out->icon = BS_ICON_SUN;
            out->parent_page = BS_PAGE_VIS_ISP;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleVisExp"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L3 · LOCK" : "L3");

            add_row(out, 0, BS_ICON_GEAR, BS_ROW_TOGGLE, ui_i18n_text("aeSwitch"), "", st->ae_auto);
            if(st->ae_auto) {
                const char * auto_txt = ui_i18n_text("auto");
                add_row(out, 1, BS_ICON_CLOCK, BS_ROW_INFO, ui_i18n_text("expTime"), auto_txt, false);
                add_row(out, 2, BS_ICON_SUN, BS_ROW_INFO, ui_i18n_text("ispDgain"), auto_txt, false);
                add_row(out, 3, BS_ICON_SUN, BS_ROW_INFO, ui_i18n_text("sensorDgain"), auto_txt, false);
                add_row(out, 4, BS_ICON_SUN, BS_ROW_INFO, ui_i18n_text("sensorAgain"), auto_txt, false);
            } else {
                add_row(out, 10, BS_ICON_CLOCK, BS_ROW_TOGGLE, ui_i18n_text("expTimeAuto"), "", st->exp_time_auto);
                if(!st->exp_time_auto) {
                    snprintf(vbuf, sizeof(vbuf), "%u ms", (unsigned)(st->exposure_us / 1000U));
                    add_sub_row(out, 1, BS_ROW_VALUE, ui_i18n_text("expTime"), vbuf, false);
                }
                add_row(out, 11, BS_ICON_SUN, BS_ROW_TOGGLE, ui_i18n_text("ispDgainAuto"), "", st->isp_dgain_auto);
                if(!st->isp_dgain_auto) {
                    snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->isp_dgain);
                    add_sub_row(out, 2, BS_ROW_VALUE, ui_i18n_text("ispDgain"), vbuf, false);
                }
                add_row(out, 12, BS_ICON_SUN, BS_ROW_TOGGLE, ui_i18n_text("sensorDgainAuto"), "", st->sensor_dgain_auto);
                if(!st->sensor_dgain_auto) {
                    snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->sensor_dgain);
                    add_sub_row(out, 3, BS_ROW_VALUE, ui_i18n_text("sensorDgain"), vbuf, false);
                }
                add_row(out, 13, BS_ICON_SUN, BS_ROW_TOGGLE, ui_i18n_text("sensorAgainAuto"), "", st->sensor_again_auto);
                if(!st->sensor_again_auto) {
                    snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->sensor_again);
                    add_sub_row(out, 4, BS_ROW_VALUE, ui_i18n_text("sensorAgain"), vbuf, false);
                }
            }
            break;
        }

        case BS_PAGE_IR_ISP: {
            out->icon = BS_ICON_FLAME;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleIrIsp"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");

            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->ir_brightness);
            add_row(out, 0, BS_ICON_SUN, BS_ROW_VALUE, ui_i18n_text("brightness"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->ir_contrast);
            add_row(out, 1, BS_ICON_CONTRAST, BS_ROW_VALUE, ui_i18n_text("contrast"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->ir_enhance);
            add_row(out, 2, BS_ICON_FLAME, BS_ROW_VALUE, ui_i18n_text("irEnhance"), vbuf, false);
            add_row(out, 3, BS_ICON_TARGET, BS_ROW_TOGGLE, ui_i18n_text("hotTrack"), "", st->hot_track_on);
            if(st->ir_cap.manual_bp) {
                add_row(out, 4, BS_ICON_TARGET, BS_ROW_SUBMENU, ui_i18n_text("irBadPixelEntry"), "", false);
            }
            if(st->ir_cap.manual_nuc) {
                add_row(out, 5, BS_ICON_SHIELD, BS_ROW_SUBMENU, ui_i18n_text("irNucEntry"), "", false);
            }
            break;
        }

        case BS_PAGE_IR_NUC: {
            out->icon = BS_ICON_SHIELD;
            out->parent_page = BS_PAGE_IR_ISP;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleIrNuc"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L3 · LOCK" : "L3");

            add_row(out, 0, BS_ICON_REFRESH, BS_ROW_VALUE, ui_i18n_text("nucMode"),
                    ui_i18n_text(bs_nuc_mode_key(st->nuc_mode)), false);
            add_row(out, 1, BS_ICON_REFRESH, BS_ROW_ACTION, ui_i18n_text("nucRun"), ui_i18n_text("apply"), false);
            break;
        }

        case BS_PAGE_IR_BADPIXEL: {
            out->icon = BS_ICON_TARGET;
            out->parent_page = BS_PAGE_IR_ISP;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleIrBadPixel"));
            snprintf(out->tag, sizeof(out->tag), "L3");

            add_row(out, 0, BS_ICON_TARGET, BS_ROW_TOGGLE, ui_i18n_text("bpEnable"), "", st->manual_bp_active);
            add_row(out, 1, BS_ICON_TARGET, BS_ROW_ACTION, ui_i18n_text("bpCenter"), ui_i18n_text("apply"), false);
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->bad_pixel_threshold);
            add_row(out, 2, BS_ICON_CONTRAST, BS_ROW_VALUE, ui_i18n_text("bpThreshold"), vbuf, false);
            add_row(out, 3, BS_ICON_ARROW_R, BS_ROW_VALUE, ui_i18n_text("bpMoveX"), "← →", false);
            add_row(out, 4, BS_ICON_ARROW_R, BS_ROW_VALUE, ui_i18n_text("bpMoveY"), "↑ ↓", false);
            add_row(out, 5, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("bpRemove"), ui_i18n_text("confirm"), false);
            add_row(out, 6, BS_ICON_RESET, BS_ROW_ACTION, ui_i18n_text("bpUndo"), ui_i18n_text("reset"), false);
            add_row(out, 7, BS_ICON_TRASH, BS_ROW_DANGER, ui_i18n_text("bpClear"), ui_i18n_text("clear"), false);
            break;
        }

        case BS_PAGE_RETICLE_L2: {
            out->icon = BS_ICON_TARGET;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleReticle"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");

            add_row(out, 0, BS_ICON_TARGET, BS_ROW_TOGGLE, ui_i18n_text("retShow"), "", st->reticle.visible);
            add_row(out, 1, BS_ICON_REFRESH, BS_ROW_TOGGLE, ui_i18n_text("retRotate"), "", st->reticle.rotate);
            snprintf(vbuf, sizeof(vbuf), "G%u", (unsigned)st->reticle.cur_gun + 1U);
            add_row(out, 2, BS_ICON_TARGET, BS_ROW_VALUE, ui_i18n_text("retWeapon"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "S%u", gun ? (unsigned)gun->style : 1U);
            add_row(out, 3, BS_ICON_RETICLE_RING, BS_ROW_VALUE, ui_i18n_text("retStyle"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "C%u", gun ? (unsigned)gun->color : 1U);
            add_row(out, 4, BS_ICON_PALETTE, BS_ROW_VALUE, ui_i18n_text("retColor"), vbuf, false);
            add_row(out, 5, BS_ICON_SUN, BS_ROW_TOGGLE, ui_i18n_text("retLumaAuto"), "", st->reticle.luma_adaptive);
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->reticle.manual_luma);
            add_row(out, 6, BS_ICON_SUN, BS_ROW_VALUE, ui_i18n_text("retLumaManual"), vbuf, false);
            add_row(out, 7, BS_ICON_TARGET, BS_ROW_TOGGLE, ui_i18n_text("retBallistic"), "", st->reticle.ballistic);
            add_row(out, 8, BS_ICON_RULER, BS_ROW_SUBMENU, ui_i18n_text("retDistMgr"), "", false);
            add_row(out, 9, BS_ICON_RESET, BS_ROW_DANGER, ui_i18n_text("retResetWeapon"), ui_i18n_text("reset"), false);
            add_row(out, 10, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("retSaveCfg"), ui_i18n_text("write"), false);
            break;
        }

        case BS_PAGE_RETICLE_DIST: {
            out->icon = BS_ICON_RULER;
            out->parent_page = BS_PAGE_RETICLE_L2;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleRetDist"));
            snprintf(out->tag, sizeof(out->tag), "L3");

            if(!st->reticle.dist_stage2_actions && gun != NULL) {
                for(uint8_t i = 0; i < gun->count && i < BS_RETICLE_MAX_DIST_ITEMS &&
                                  i < (BS_DRAWER_MAX_ROWS - 1U); i++) {
                    bool is_def = (gun->items[i].tag_idx == gun->default_idx);
                    snprintf(vbuf, sizeof(vbuf), "%u m %s",
                             (unsigned)gun->items[i].dist, is_def ? "★" : "");
                    add_row(out, (uint16_t)(100U + gun->items[i].tag_idx),
                            BS_ICON_RULER, BS_ROW_SUBMENU, vbuf,
                            is_def ? ui_i18n_text("confirm") : "", false);
                }
                add_row(out, 1, BS_ICON_TARGET, BS_ROW_ACTION, ui_i18n_text("retAddDist"),
                        ui_i18n_text("apply"), false);
            } else {
                add_row(out, 10, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("retSetDefault"),
                        ui_i18n_text("confirm"), false);
                add_row(out, 11, BS_ICON_TARGET, BS_ROW_SUBMENU, ui_i18n_text("retEnterCalib"), "", false);
                add_row(out, 12, BS_ICON_RULER, BS_ROW_ACTION, ui_i18n_text("retModDist"),
                        ui_i18n_text("apply"), false);
                add_row(out, 13, BS_ICON_TRASH, BS_ROW_DANGER, ui_i18n_text("retDelDist"),
                        ui_i18n_text("delete"), false);
            }
            break;
        }

        case BS_PAGE_RETICLE_CALIB: {
            out->icon = BS_ICON_TARGET;
            out->parent_page = BS_PAGE_RETICLE_DIST;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleRetCalib"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L4 · LOCK" : "L4");

            int16_t rx = 0, ry = 0;
            if(gun != NULL) {
                for(uint8_t i = 0; i < gun->count; i++) {
                    if(gun->items[i].tag_idx == st->reticle.active_dist_tag) {
                        rx = gun->items[i].zero.rel_x;
                        ry = gun->items[i].zero.rel_y;
                        break;
                    }
                }
            }
            snprintf(vbuf, sizeof(vbuf), "%d", (int)rx);
            add_row(out, 0, BS_ICON_ARROW_R, BS_ROW_VALUE, ui_i18n_text("retMoveX"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%d", (int)ry);
            add_row(out, 1, BS_ICON_TARGET, BS_ROW_VALUE, ui_i18n_text("retMoveY"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "x%.*f", (int)st->zoom_precision, (double)st->zoom_value);
            add_row(out, 2, BS_ICON_CONTRAST, BS_ROW_VALUE, ui_i18n_text("digitalZoom"), vbuf, false);
            add_row(out, 3, BS_ICON_FREEZE, BS_ROW_TOGGLE, ui_i18n_text("retFreeze"), "", st->freeze_on);
            add_row(out, 4, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("retSaveCalib"), ui_i18n_text("save"), false);
            add_row(out, 5, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("retZeroRel"), ui_i18n_text("write"), false);
            add_row(out, 6, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("retZeroAbs"), ui_i18n_text("write"), false);
            break;
        }

        case BS_PAGE_LRF: {
            out->icon = BS_ICON_RULER;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleLrf"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");

            add_row(out, 0, BS_ICON_RULER, BS_ROW_TOGGLE, ui_i18n_text("lrfPower"), "", st->lrf_power_on);
            add_row(out, 1, BS_ICON_TARGET, BS_ROW_VALUE, ui_i18n_text("lrfFreq"),
                    ui_i18n_text(st->lrf_freq == 0U ? "single" : "continuous"), false);
            if(st->lrf_duration == 0) snprintf(vbuf, sizeof(vbuf), "%s", ui_i18n_text("single"));
            else if(st->lrf_duration < 0) snprintf(vbuf, sizeof(vbuf), "%s", ui_i18n_text("always"));
            else snprintf(vbuf, sizeof(vbuf), "%d min", (int)st->lrf_duration);
            add_row(out, 2, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("lrfDuration"), vbuf, false);
            break;
        }

        case BS_PAGE_COMPASS: {
            out->icon = BS_ICON_COMPASS;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleCompass"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");

            add_row(out, 0, BS_ICON_COMPASS, BS_ROW_TOGGLE, ui_i18n_text("compassShow"), "", st->compass_on);
            snprintf(vbuf, sizeof(vbuf), "%+.2f°", (double)st->declination.editing_deg);
            add_row(out, 1, BS_ICON_RULER, BS_ROW_VALUE, ui_i18n_text("declination"), vbuf, false);
            if(st->compass_cap.manual_cal) {
                add_row(out, 2, BS_ICON_REFRESH, BS_ROW_SUBMENU, ui_i18n_text("compassCalStart"), "", false);
            }
            add_row(out, 3, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("compassSave"), ui_i18n_text("save"), false);
            break;
        }

        case BS_PAGE_COMPASS_CAL: {
            out->icon = BS_ICON_COMPASS;
            out->parent_page = BS_PAGE_COMPASS;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("calibTitle"));
            snprintf(out->tag, sizeof(out->tag), "L3");
            break;
        }

        case BS_PAGE_DISPLAY: {
            out->icon = BS_ICON_DISPLAY;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleDisplay"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");

            add_row(out, 0, BS_ICON_PIP, BS_ROW_TOGGLE, ui_i18n_text("pipSwitch"), "", st->pip_on);
            if(st->ability.extend_display > 0U) {
                add_row(out, 1, BS_ICON_DISPLAY, BS_ROW_TOGGLE, ui_i18n_text("extendCvbs"), "", st->extend_on);
            }
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->main_brightness);
            add_row(out, 2, BS_ICON_SUN, BS_ROW_VALUE, ui_i18n_text("mainLuma"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%u", (unsigned)st->main_contrast);
            add_row(out, 3, BS_ICON_CONTRAST, BS_ROW_VALUE, ui_i18n_text("mainContrast"), vbuf, false);
            add_row(out, 4, BS_ICON_PIP, BS_ROW_VALUE, ui_i18n_text("pipSource"),
                    ui_i18n_text(st->pip_mode == 0U ? "visible" : (st->pip_mode == 1U ? "infrared" : "fusion")), false);
            add_row(out, 5, BS_ICON_FREEZE, BS_ROW_TOGGLE, ui_i18n_text("retFreeze"), "", st->freeze_on);
            add_row(out, 6, BS_ICON_CLOCK, BS_ROW_TOGGLE, ui_i18n_text("osdTime"), "", st->osd_datetime_on);
            snprintf(vbuf, sizeof(vbuf), "x%.*f", (int)st->zoom_precision, (double)st->zoom_value);
            add_row(out, 7, BS_ICON_CONTRAST, BS_ROW_VALUE, ui_i18n_text("digitalZoom"), vbuf, false);
            add_row(out, 8, BS_ICON_COMPASS, BS_ROW_TOGGLE, ui_i18n_text("tiltShow"), "", st->tilt_on);
            break;
        }

        case BS_PAGE_SYSTEM: {
            out->icon = BS_ICON_GEAR;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleSystem"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L2 · LOCK" : "L2");

            /* "language" 取自语言包自身的 language = ... 词条。
             * 注意：早期 i18n.c 把该键当纯元数据跳过，只有内置包存在该语言
             * （zh/en）时才碰巧可用；俄语无内置包 -> 键缺失 -> 回退中文。
             * 引擎已改为只跳过 langId/langType，此处可直接用 "language"。 */
            add_row(out, 0, BS_ICON_INFO, BS_ROW_VALUE, ui_i18n_text("language"),
                    ui_i18n_text("langName"), false);
            add_row(out, 1, BS_ICON_CLOCK, BS_ROW_SUBMENU, ui_i18n_text("dateTimeEntry"), "", false);
            add_row(out, 2, BS_ICON_WIFI, BS_ROW_SUBMENU, ui_i18n_text("wirelessEntry"), "", false);
            add_row(out, 3, BS_ICON_RECORD, BS_ROW_SUBMENU, ui_i18n_text("mediaCfgEntry"), "", false);
            add_row(out, 4, BS_ICON_TRASH, BS_ROW_DANGER, ui_i18n_text("formatSd"), ui_i18n_text("clear"), false);
            add_row(out, 5, BS_ICON_RESET, BS_ROW_DANGER, ui_i18n_text("factoryReset"), ui_i18n_text("reset"), false);
            add_row(out, 6, BS_ICON_INFO, BS_ROW_SUBMENU, ui_i18n_text("systemInfoEntry"), "", false);
            break;
        }

        case BS_PAGE_DATETIME: {
            out->icon = BS_ICON_CLOCK;
            out->parent_page = BS_PAGE_SYSTEM;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleDatetime"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L3 · LOCK" : "L3");

            snprintf(vbuf, sizeof(vbuf), "%04d", (int)st->edit_dt.year);
            add_row(out, 0, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("dtYear"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%02d", (int)st->edit_dt.month);
            add_row(out, 1, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("dtMonth"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%02d", (int)st->edit_dt.day);
            add_row(out, 2, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("dtDay"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%02d", (int)st->edit_dt.hour);
            add_row(out, 3, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("dtHour"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%02d", (int)st->edit_dt.minute);
            add_row(out, 4, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("dtMinute"), vbuf, false);
            snprintf(vbuf, sizeof(vbuf), "%02d", (int)st->edit_dt.second);
            add_row(out, 5, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("dtSecond"), vbuf, false);
            fmt_minutes(st->standby_sec, vbuf, sizeof(vbuf));
            add_row(out, 6, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("standbyTime"), vbuf, false);
            fmt_minutes(st->shutdown_sec, vbuf, sizeof(vbuf));
            add_row(out, 7, BS_ICON_CLOCK, BS_ROW_VALUE, ui_i18n_text("shutdownTime"), vbuf, false);
            add_row(out, 8, BS_ICON_RULER, BS_ROW_VALUE, ui_i18n_text("distanceUnit"),
                    ui_i18n_text(st->distance_unit == 0U ? "unitMeter" : "unitYard"), false);
            add_row(out, 9, BS_ICON_INFO, BS_ROW_VALUE, ui_i18n_text("batteryDisplay"),
                    ui_i18n_text(st->battery_display_mode == 0U ? "batteryIcon" : "batteryPercent"), false);
            add_row(out, 10, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("saveCommon"), ui_i18n_text("save"), false);
            break;
        }

        case BS_PAGE_WIRELESS: {
            out->icon = BS_ICON_WIFI;
            out->parent_page = BS_PAGE_SYSTEM;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleWireless"));
            snprintf(out->tag, sizeof(out->tag), "L3");

            if(st->ability.wifi > 0U) {
                add_row(out, 0, BS_ICON_WIFI, BS_ROW_TOGGLE, ui_i18n_text("wifiSwitch"), "", st->wifi_on);
            }
            if(st->ability.ble > 0U) {
                add_row(out, 1, BS_ICON_BT, BS_ROW_TOGGLE, ui_i18n_text("btSwitch"), "", st->bt_on);
            }
            if(st->ability.sle > 0U) {
                add_row(out, 2, BS_ICON_SLE, BS_ROW_TOGGLE, ui_i18n_text("sleSwitch"), "", st->sle_on);
            }
            break;
        }

        case BS_PAGE_MEDIA_CFG: {
            out->icon = BS_ICON_RECORD;
            out->parent_page = BS_PAGE_SYSTEM;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleMediaCfg"));
            snprintf(out->tag, sizeof(out->tag), st->lock_edit ? "L3 · LOCK" : "L3");

            /* 客户意见 124：去掉连拍张数/单段最长录像/RAV 预录时长三项。
             * 拍照与录像已移到一级菜单「05 拍照与录像」（底栏操作项），本页不再保留这两行。
             * 本页仅剩：后坐力预录、麦克风录音（有音频输入能力时）、保存媒体设置。
             * cmd_id 保持 2 / 4 / 5 不变，不因行数减少而重排。 */
            add_row(out, 2, BS_ICON_RECORD, BS_ROW_TOGGLE, ui_i18n_text("ravSwitch"), "", st->rav_on);
            if(st->ability.audio_in > 0U) {
                add_row(out, 4, BS_ICON_MIC, BS_ROW_TOGGLE, ui_i18n_text("micSwitch"), "", st->mic_on);
            }
            add_row(out, 5, BS_ICON_SAVE, BS_ROW_ACTION, ui_i18n_text("saveMedia"), ui_i18n_text("save"), false);
            break;
        }

        case BS_PAGE_CAPTURE:
            /* 无抽屉行：操作项显示在底栏，由 bs_capture_ctrl 处理按键。 */
            out->icon = BS_ICON_CAMERA;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleCapture"));
            snprintf(out->tag, sizeof(out->tag), "L2");
            break;

        case BS_PAGE_SYSTEM_INFO: {
            out->icon = BS_ICON_INFO;
            out->parent_page = BS_PAGE_SYSTEM;
            snprintf(out->title, sizeof(out->title), "%s", ui_i18n_text("titleSystemInfo"));
            snprintf(out->tag, sizeof(out->tag), "L3");

            add_row(out, 0, BS_ICON_INFO, BS_ROW_INFO, ui_i18n_text("sysModel"), "BS7535", false);
            snprintf(vbuf, sizeof(vbuf), "%.63s", st->app_version[0] ? st->app_version : "--");
            add_row(out, 1, BS_ICON_INFO, BS_ROW_INFO, ui_i18n_text("sysVersion"), vbuf, false);
            for(uint8_t i = 0; i < BS_SELF_TEST_ITEMS; i++) {
                const char * result_key = st->self_test_items[i] == 1U ? "pass" :
                                          (st->self_test_items[i] == 2U ? "fail" : "testing");
                snprintf(vbuf, sizeof(vbuf), "%s", ui_i18n_text(result_key));
                static const char * const k_self_test_keys[BS_SELF_TEST_ITEMS] = {
                    "stCam", "stIr", "stSd", "stWifi", "stLrf", "stCompass"
                };
                add_row(out, (uint16_t)(10U + i), BS_ICON_INFO, BS_ROW_INFO,
                        ui_i18n_text(k_self_test_keys[i]), vbuf, false);
            }
            break;
        }

        default:
            break;
    }
}

bool bs_menu_dispatch_enter(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id,
                            bs_row_kind_t kind, bool entering_lock)
{
    if(ctx == NULL) return false;
    (void)kind;
    switch(page) {
        case BS_PAGE_L1:
        case BS_PAGE_OBSERVE:
        case BS_PAGE_PSEUDO:
        case BS_PAGE_VIS_ISP:
        case BS_PAGE_VIS_EXP:
        case BS_PAGE_LRF:
        case BS_PAGE_DISPLAY:
            bs_isp_lrf_exec(ctx, page, cmd_id, false, 0, entering_lock, false);
            return true;

        case BS_PAGE_IR_ISP:
        case BS_PAGE_IR_NUC:
        case BS_PAGE_IR_BADPIXEL:
        case BS_PAGE_COMPASS:
            bs_ir_compass_exec(ctx, page, cmd_id, false, 0, entering_lock, false);
            return true;

        case BS_PAGE_SYSTEM:
        case BS_PAGE_DATETIME:
        case BS_PAGE_WIRELESS:
        case BS_PAGE_MEDIA_CFG:
        case BS_PAGE_SYSTEM_INFO:
            bs_settings_exec(ctx, page, cmd_id, false, 0, entering_lock, false);
            return true;

        case BS_PAGE_CAPTURE:
            bs_capture_exec(ctx, cmd_id, false, 0);
            return true;

        case BS_PAGE_RETICLE_L2:
        case BS_PAGE_RETICLE_DIST:
        case BS_PAGE_RETICLE_CALIB:
            return bs_reticle_exec(ctx, page, cmd_id, false, 0, entering_lock);

        default:
            return false;
    }
}

void bs_menu_dispatch_step(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id, int delta)
{
    if(ctx == NULL) return;
    switch(page) {
        case BS_PAGE_OBSERVE:
        case BS_PAGE_PSEUDO:
        case BS_PAGE_VIS_ISP:
        case BS_PAGE_VIS_EXP:
        case BS_PAGE_LRF:
        case BS_PAGE_DISPLAY:
            bs_isp_lrf_exec(ctx, page, cmd_id, true, delta, false, false);
            break;

        case BS_PAGE_IR_ISP:
        case BS_PAGE_IR_NUC:
        case BS_PAGE_IR_BADPIXEL:
        case BS_PAGE_COMPASS:
            bs_ir_compass_exec(ctx, page, cmd_id, true, delta, false, false);
            break;

        case BS_PAGE_SYSTEM:
        case BS_PAGE_DATETIME:
        case BS_PAGE_WIRELESS:
        case BS_PAGE_MEDIA_CFG:
        case BS_PAGE_SYSTEM_INFO:
            bs_settings_exec(ctx, page, cmd_id, true, delta, false, false);
            break;

        case BS_PAGE_RETICLE_L2:
        case BS_PAGE_RETICLE_DIST:
        case BS_PAGE_RETICLE_CALIB:
            (void)bs_reticle_exec(ctx, page, cmd_id, true, delta, false);
            break;

        default:
            break;
    }
}

void bs_menu_dispatch_cancel_lock(bs_app_ctx_t * ctx, bs_menu_page_t page, uint16_t cmd_id)
{
    if(ctx == NULL) return;
    if(page == BS_PAGE_COMPASS) {
        bs_ir_compass_exec(ctx, page, cmd_id, false, 0, false, true);
    } else if(page == BS_PAGE_DATETIME || page == BS_PAGE_MEDIA_CFG) {
        bs_settings_exec(ctx, page, cmd_id, false, 0, false, true);
    } else if(page == BS_PAGE_PSEUDO) {
        bs_isp_lrf_exec(ctx, page, cmd_id, false, 0, false, true);
    }
}
