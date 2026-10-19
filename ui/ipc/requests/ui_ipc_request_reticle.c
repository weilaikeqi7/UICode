//
// Created by jinxing on 2026/2/11.
//

#include "ui_ipc_request_sender.h"
#include "ui_ipc_request_internal.h"
#include "lvgl.h"

static void log_dist_req_array(const char * tag, const UiRequestWeaponOperateShootDistance * req)
{
    if(req == NULL) return;

    LV_LOG_USER("[RETICLE][REQ][%s] video=%u weapon=%u distanceIndex=%u distanceValue=%u opType=%u syncMove=%u",
                tag,
                (unsigned) req->videoChannel,
                (unsigned) req->weaponIndex,
                (unsigned) req->distanceIndex,
                (unsigned) req->distanceValue,
                (unsigned) req->opType,
                (unsigned) req->syncMoveReticle);
}

ROE_S32 UiIpcSendSetReticleCommonConfigRequest(ROE_S32 msg_queue_id, UiRequestSetReticleCommonConfig * set_reticle_common_config)
{
    if(set_reticle_common_config == NULL) return ROE_FAILURE;

    LV_LOG_USER("[RETICLE][REQ][3.61 common] save=%d show=%d rotate=%d ballistic=%d",
                (int) set_reticle_common_config->saveFlag,
                (int) set_reticle_common_config->showReticle,
                (int) set_reticle_common_config->rotateReticle,
                (int) set_reticle_common_config->ballisticSolve);
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG,
                         set_reticle_common_config,
                         sizeof(UiRequestSetReticleCommonConfig),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponMarkConfigOperateRequest(ROE_S32 msg_queue_id, UiRequestWeaponMarkConfigOperate * weapon_mark_config_operate)
{
    if(weapon_mark_config_operate == NULL) return ROE_FAILURE;

    LV_LOG_USER("[RETICLE][REQ][3.62 weaponCfg] video=%u weapon=%u opType=%u",
                (unsigned) weapon_mark_config_operate->videoChannel,
                (unsigned) weapon_mark_config_operate->weaponIndex,
                (unsigned) weapon_mark_config_operate->opType);
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG,
                         weapon_mark_config_operate,
                         sizeof(UiRequestWeaponMarkConfigOperate),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetReticleStyleRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetReticleStyle * weapon_set_reticle_style)
{
    if(weapon_set_reticle_style == NULL) return ROE_FAILURE;

    LV_LOG_USER("[RETICLE][REQ][3.63 style] video=%u weapon=%u style=%u",
                (unsigned) weapon_set_reticle_style->videoChannel,
                (unsigned) weapon_set_reticle_style->weaponIndex,
                (unsigned) weapon_set_reticle_style->reticleTypeIndex);
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE,
                         weapon_set_reticle_style,
                         sizeof(UiRequestWeaponSetReticleStyle),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetReticleColorRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetReticleColor * weapon_set_reticle_color)
{
    if(weapon_set_reticle_color == NULL) return ROE_FAILURE;

    LV_LOG_USER("[RETICLE][REQ][3.64 color] video=%u weapon=%u color=%u",
                (unsigned) weapon_set_reticle_color->videoChannel,
                (unsigned) weapon_set_reticle_color->weaponIndex,
                (unsigned) weapon_set_reticle_color->reticleColorIndex);
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_RETICLE_COLOR,
                         weapon_set_reticle_color,
                         sizeof(UiRequestWeaponSetReticleColor),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetReticleBrightnessRequest(ROE_S32 msg_queue_id,
                                                   UiRequestWeaponSetReticleBrightness * weapon_set_brightness)
{
    if(weapon_set_brightness == NULL) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_RETICLE_LUMA,
                         weapon_set_brightness,
                         sizeof(UiRequestWeaponSetReticleBrightness),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetDefaultShootDistanceRequest(ROE_S32 msg_queue_id,
                                              UiRequestWeaponSetDefaultShootDistance * weapon_set_default_shoot_distance)
{
    if(weapon_set_default_shoot_distance == NULL) return ROE_FAILURE;

    LV_LOG_USER("[RETICLE][REQ][3.65 defaultDistance] video=%u weapon=%u distanceIndex=%u",
                (unsigned) weapon_set_default_shoot_distance->videoChannel,
                (unsigned) weapon_set_default_shoot_distance->weaponIndex,
                (unsigned) weapon_set_default_shoot_distance->defaultDistanceIndex);
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE,
                         weapon_set_default_shoot_distance,
                         sizeof(UiRequestWeaponSetDefaultShootDistance),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponOperateShootDistanceRequest(ROE_S32 msg_queue_id, UiRequestWeaponOperateShootDistance * weapon_set_shoot_distance)
{
    if(weapon_set_shoot_distance == NULL) return ROE_FAILURE;

    log_dist_req_array("3.66 distOp", weapon_set_shoot_distance);
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE,
                         weapon_set_shoot_distance,
                         sizeof(UiRequestWeaponOperateShootDistance),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetShootPositionRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetShootPosition * weapon_set_shoot_position)
{
    if(weapon_set_shoot_position == NULL) return ROE_FAILURE;

    LV_LOG_USER("[RETICLE][REQ][3.67 shootPos] video=%u weapon=%u distanceIndex=%u moveDir=%u",
                (unsigned) weapon_set_shoot_position->videoChannel,
                (unsigned) weapon_set_shoot_position->weaponIndex,
                (unsigned) weapon_set_shoot_position->distanceIndex,
                (unsigned) weapon_set_shoot_position->moveDir);
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION,
                         weapon_set_shoot_position,
                         sizeof(UiRequestWeaponSetShootPosition),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetShootZeroRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetShootZero * weapon_set_shoot_zero)
{
    if(weapon_set_shoot_zero == NULL) return ROE_FAILURE;

    LV_LOG_USER("[RETICLE][REQ][3.68 zero] video=%u weapon=%u distanceIndex=%u zeroType=%u",
                (unsigned) weapon_set_shoot_zero->videoChannel,
                (unsigned) weapon_set_shoot_zero->weaponIndex,
                (unsigned) weapon_set_shoot_zero->distanceIndex,
                (unsigned) weapon_set_shoot_zero->zeroType);
    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO,
                         weapon_set_shoot_zero,
                         sizeof(UiRequestWeaponSetShootZero),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSaveConfigRequest(ROE_S32 msg_queue_id)
{
    LV_LOG_USER("[RETICLE][REQ][3.69 save] send");
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_WEAPON_SAVE_CONFIG, ROE_NULL, 0, ROE_NULL);
}
