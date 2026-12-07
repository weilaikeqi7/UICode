"""Reticle & ballistic calibration capability plugin (supports 4..20 guns x 20 distances)."""

from __future__ import annotations

from typing import Any

from .base import CapabilityPlugin, ctrl


def make_default_reticle_profiles(gun_count: int = 4):
    presets = [
        (1, 1, 1, [100, 200, 300, 500]),
        (2, 2, 1, [150, 300, 600]),
        (3, 3, 2, [100, 250, 400]),
        (4, 4, 1, [200, 500, 800]),
    ]
    weapons = [
        {
            "style": style,
            "color": color,
            "default_dist_idx": def_idx,
            "items": [{"dist": d, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0} for d in dists],
        }
        for style, color, def_idx, dists in presets
    ]
    return {
        "gun_count": int(gun_count or 4),
        "style_count": 6,
        "color_count": 5,
        "visible": 1,
        "rotate": 0,
        "luma_auto": 0,
        "manual_luma": 60,
        "ballistic": 1,
        "default_weapon": 1,
        "cur_weapon": 1,
        "max_dist_count": 20,
        "weapons": weapons,
    }


class ReticleCapability(CapabilityPlugin):
    cap_id = "reticle"
    title = "弹道分划与校枪"
    tab_id = "tab_ir_reticle"
    tab_label = "红外/分划"
    keywords = "分划 弹道 武器 校枪 零位 射击距离 reticle ballistic"
    handled_requests = (
        "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG",
        "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG",
        "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE",
        "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR",
        "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA",
        "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG",
        "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE",
        "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE",
        "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION",
        "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO",
    )

    def init_state(self, state: dict[str, Any], defaults: dict[str, Any]) -> None:
        self.twin.reticle = make_default_reticle_profiles(gun_count=int(defaults.get("reticle_guns", 4) or 4))

    def cur_weapon(self, w_idx1=None):
        ret = self.twin.reticle
        weapons = ret["weapons"]
        idx1 = max(1, min(20, int(w_idx1 or ret["cur_weapon"])))
        while len(weapons) < idx1:
            weapons.append({
                "style": 1, "color": 1, "default_dist_idx": 1,
                "items": [{"dist": d, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0} for d in (100, 200, 300)],
            })
        return idx1, weapons[idx1 - 1]

    def handle_request(self, msg_name: str, fields: dict[str, Any]) -> str | None:
        ret = self.twin.reticle
        if msg_name == "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG":
            if int(fields.get("showReticle", -1)) >= 0:
                ret["visible"] = int(fields["showReticle"])
            if int(fields.get("rotateReticle", -1)) >= 0:
                ret["rotate"] = int(fields["rotateReticle"])
            if int(fields.get("brightnessBall", -1)) >= 0:
                ret["luma_auto"] = int(fields["brightnessBall"])
            if int(fields.get("ballisticSolve", -1)) >= 0:
                ret["ballistic"] = int(fields["ballisticSolve"])
            return "更新分划全局配置 vis=%d rot=%d bal=%d" % (ret["visible"], ret["rotate"], ret["ballistic"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG":
            op = int(fields.get("opType", 0))
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            if op == 1:
                ret["cur_weapon"] = w_idx
            elif op == 2:
                gun["style"], gun["color"], gun["default_dist_idx"] = 1, 1, 1
                gun["items"] = [{"dist": d, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0} for d in (100, 200, 300)]
            return "武器配置 op=%d G%d" % (op, w_idx)

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            gun["style"] = int(fields.get("reticleTypeIndex", 1))
            return "G%d 样式 S%d" % (w_idx, gun["style"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            gun["color"] = int(fields.get("reticleColorIndex", 1))
            return "G%d 颜色 C%d" % (w_idx, gun["color"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA":
            ret["manual_luma"] = int(fields.get("brightness", ret.get("manual_luma", 60)))
            return "分划亮度=%d%%" % ret["manual_luma"]

        if msg_name == "MSG_4_REQ_RES_WEAPON_SAVE_CONFIG":
            ret["default_weapon"] = ret["cur_weapon"]
            return "保存分划默认枪 G%d" % ret["default_weapon"]

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(fields.get("defaultDistanceIndex", 1))))
            gun["default_dist_idx"] = d_idx
            return "G%d 默认距离 #%d" % (w_idx, d_idx)

        if msg_name == "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE":
            op = int(fields.get("opType", 0))
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            d_idx = int(fields.get("distanceIndex", 1))
            d_val = int(fields.get("distanceValue", 100))
            items = gun["items"]
            if op == 1 and len(items) < 20:
                items.append({"dist": d_val, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0})
            elif op == 2 and len(items) > 1 and 1 <= d_idx <= len(items):
                items.pop(d_idx - 1)
                gun["default_dist_idx"] = max(1, min(len(items), gun["default_dist_idx"]))
            elif op == 3 and 1 <= d_idx <= len(items):
                items[d_idx - 1]["dist"] = d_val
            return "距离操作 op=%d G%d (共%d档)" % (op, w_idx, len(items))

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(fields.get("distanceIndex", 1))))
            it = gun["items"][d_idx - 1]
            mv = int(fields.get("moveDir", 0))
            if mv == 1:
                it["rel_y"] += 2; it["abs_y"] += 2
            elif mv == 2:
                it["rel_y"] -= 2; it["abs_y"] -= 2
            elif mv == 3:
                it["rel_x"] -= 2; it["abs_x"] -= 2
            elif mv == 4:
                it["rel_x"] += 2; it["abs_x"] += 2
            return "校枪移动 G%d #%d -> (%d,%d)" % (w_idx, d_idx, it["rel_x"], it["rel_y"])

        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(fields.get("distanceIndex", 1))))
            it = gun["items"][d_idx - 1]
            it["rel_x"] = it["rel_y"] = 0
            if int(fields.get("zeroType", 0)) == 1:
                it["abs_x"] = it["abs_y"] = 0
            return "校枪归零 G%d #%d" % (w_idx, d_idx)

        return None

    def build_reply(self, msg_name: str, fields: dict[str, Any], res: int, res_u8: int) -> bool:
        ret = self.twin.reticle
        if msg_name == "MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG":
            self.twin.send_response_struct(msg_name, "UiResponseSetReticleCommonConfig", {
                "result": res_u8,
                "currentShowReticle": ret["visible"], "currentRotateReticle": ret["rotate"],
                "currentBrightnessBall": ret["luma_auto"], "currentBallisticSolve": ret["ballistic"],
            })
            return True
        if msg_name == "MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            dists = [it["dist"] for it in gun["items"][:20]]
            padded = dists + [0] * (20 - len(dists))
            self.twin.send_response_struct(msg_name, "UiResponseWeaponMarkConfigOperate", {
                "result": res_u8, "videoChannel": 0, "defaultWeaponIndex": int(ret["default_weapon"]),
                "weaponIndex": w_idx, "reticleTypeIndex": int(gun["style"]), "reticleColorIndex": int(gun["color"]),
                "shootDistanceCount": len(dists), "defaultDistanceIndex": int(gun["default_dist_idx"]),
                "shootDistances": padded,
            })
            return True
        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            self.twin.send_response_struct(msg_name, "UiResponseWeaponSetReticleStyle", {
                "result": res_u8, "videoChannel": 0, "weaponIndex": w_idx, "reticleTypeIndex": int(gun["style"]),
            })
            return True
        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            self.twin.send_response_struct(msg_name, "UiResponseWeaponSetReticleColor", {
                "result": res_u8, "videoChannel": 0, "weaponIndex": w_idx, "reticleColorIndex": int(gun["color"]),
            })
            return True
        if msg_name == "MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE":
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(fields.get("defaultDistanceIndex", 1))))
            it = gun["items"][d_idx - 1]
            self.twin.send_response_struct(msg_name, "UiResponseWeaponSetDefaultShootDistance", {
                "result": res_u8, "videoChannel": 0, "weaponIndex": w_idx, "defaultDistanceIndex": d_idx,
                "defaultDistance": int(it["dist"]), "defaultAbsX": int(it["abs_x"]),
                "defaultAbsY": int(it["abs_y"]), "defaultRelX": int(it["rel_x"]), "defaultRelY": int(it["rel_y"]),
            })
            return True
        if msg_name == "MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE":
            op = int(fields.get("opType", 0))
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            items = gun["items"]
            dists = [it["dist"] for it in items[:20]]
            padded = dists + [0] * (20 - len(dists))
            ret_idx = len(items) if op == 1 else max(1, min(len(items), int(fields.get("distanceIndex", 1))))
            it = items[ret_idx - 1] if items else {"dist": 100, "abs_x": 0, "abs_y": 0, "rel_x": 0, "rel_y": 0}
            self.twin.send_response_struct(msg_name, "UiResponseWeaponOperateShootDistance", {
                "result": res_u8, "videoChannel": 0, "weaponIndex": w_idx, "distanceIndex": ret_idx,
                "distanceValue": int(it["dist"]), "absX": int(it["abs_x"]), "absY": int(it["abs_y"]),
                "relX": int(it["rel_x"]), "relY": int(it["rel_y"]), "shootDistanceCount": len(dists),
                "defaultDistanceIndex": int(gun["default_dist_idx"]), "shootDistances": padded,
            })
            return True
        if msg_name in ("MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION", "MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO"):
            w_idx, gun = self.cur_weapon(fields.get("weaponIndex", 1))
            d_idx = max(1, min(len(gun["items"]), int(fields.get("distanceIndex", 1))))
            it = gun["items"][d_idx - 1]
            cls = "UiResponseWeaponSetShootPosition" if msg_name == "MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION" else "UiResponseWeaponSetShootZero"
            self.twin.send_response_struct(msg_name, cls, {
                "result": res_u8, "videoChannel": 0, "weaponIndex": w_idx, "distanceIndex": d_idx,
                "distanceValue": int(it["dist"]), "absX": int(it["abs_x"]), "absY": int(it["abs_y"]),
                "relX": int(it["rel_x"]), "relY": int(it["rel_y"]),
            })
            return True
        return False

    def ui_groups(self) -> list[dict[str, Any]]:
        kw = self.keywords
        return [{
            "id": "grp_reticle",
            "label": "射击分划总体配置 (ReticleOverallInfo)",
            "description": "下发 MSG_4_NOTIFY_RETICLE_OVERALL_INFO：同步枪型数量、样式、颜色与默认射击距离，并在下方查看分划状态 JSON",
            "tab_id": self.tab_id,
            "tab_label": self.tab_label,
            "keywords": kw,
            "controls": [
                ctrl("send_reticle_overall_btn", "button", "下发当前分划总体信息", role="primary", keywords=kw,
                     action=[{"op": "reticle_overall"}]),
                ctrl("reset_reticle_btn", "button", "重置默认枪型分划并下发", keywords=kw,
                     action=[{"op": "model", "method": "reset_reticle_profiles"}, {"op": "reticle_overall"}]),
                ctrl("reticle_json", "text", "分划状态快照", default="", source="reticle", keywords=kw),
            ],
        }]
