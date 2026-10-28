#ifndef PLAYBACK_MOCK_H
#define PLAYBACK_MOCK_H

#ifdef __cplusplus
extern "C" {
#endif

/* 仅 Windows 模拟器：生成假缩略图并直接打开播放页。 */
void playback_mock_enter(void);

#ifdef __cplusplus
}
#endif

#endif
