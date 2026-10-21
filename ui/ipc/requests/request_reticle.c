//
// Created by jinxing on 2026/2/11.
//

#include "request_sender.h"
#include "request_internal.h"
#include "lvgl.h"

ROE_S32 UiIpcSendSetReticleCommonConfigRequest(ROE_S32 msg_queue_id, UiRequestSetReticleCommonConfig * set_reticle_common_config)
{
    if(set_reticle_common_config == NULL) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_SET_RETICLE_COMMON_CONFIG,
                         set_reticle_common_config,
                         sizeof(UiRequestSetReticleCommonConfig),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponMarkConfigOperateRequest(ROE_S32 msg_queue_id, UiRequestWeaponMarkConfigOperate * weapon_mark_config_operate)
{
    if(weapon_mark_config_operate == NULL) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_OPERATE_MARK_CONFIG,
                         weapon_mark_config_operate,
                         sizeof(UiRequestWeaponMarkConfigOperate),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetReticleStyleRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetReticleStyle * weapon_set_reticle_style)
{
    if(weapon_set_reticle_style == NULL) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_RETICLE_STYLE,
                         weapon_set_reticle_style,
                         sizeof(UiRequestWeaponSetReticleStyle),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetReticleColorRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetReticleColor * weapon_set_reticle_color)
{
    if(weapon_set_reticle_color == NULL) return ROE_FAILURE;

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

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_DEFAULT_SHOOT_DISTANCE,
                         weapon_set_default_shoot_distance,
                         sizeof(UiRequestWeaponSetDefaultShootDistance),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponOperateShootDistanceRequest(ROE_S32 msg_queue_id, UiRequestWeaponOperateShootDistance * weapon_set_shoot_distance)
{
    if(weapon_set_shoot_distance == NULL) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_OPERATE_SHOOT_DISTANCE,
                         weapon_set_shoot_distance,
                         sizeof(UiRequestWeaponOperateShootDistance),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetShootPositionRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetShootPosition * weapon_set_shoot_position)
{
    if(weapon_set_shoot_position == NULL) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_SHOOT_POSITION,
                         weapon_set_shoot_position,
                         sizeof(UiRequestWeaponSetShootPosition),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSetShootZeroRequest(ROE_S32 msg_queue_id, UiRequestWeaponSetShootZero * weapon_set_shoot_zero)
{
    if(weapon_set_shoot_zero == NULL) return ROE_FAILURE;

    return UiIpcSendRequest(msg_queue_id,
                         MSG_4_REQ_RES_WEAPON_SET_SHOOT_ZERO,
                         weapon_set_shoot_zero,
                         sizeof(UiRequestWeaponSetShootZero),
                         ROE_NULL);
}

ROE_S32 UiIpcSendWeaponSaveConfigRequest(ROE_S32 msg_queue_id)
{
    return UiIpcSendRequest(msg_queue_id, MSG_4_REQ_RES_WEAPON_SAVE_CONFIG, ROE_NULL, 0, ROE_NULL);
}
