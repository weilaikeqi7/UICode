/*
 * video_underlay.h —— BS7535 Windows 模拟器视频底层。
 *
 * 真机视频由硬件图层提供；Windows 模拟器用一组确定性 LVGL 对象替代，
 * 以便透明 OSD 在开发和自动化过程中仍能透出视频内容。
 */
#ifndef BS7535_VIDEO_UNDERLAY_H
#define BS7535_VIDEO_UNDERLAY_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 手动启动时可开启动画；host bridge/自动化模式保持静止。 */
void bs_video_underlay_set_animated(bool animated);

/* 在 lv_layer_bottom() 上创建/销毁 VideoUnderlay_Sim。 */
void bs_video_underlay_init(void);
void bs_video_underlay_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* BS7535_VIDEO_UNDERLAY_H */
