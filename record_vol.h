#ifndef __RECORD_VOL_H_
#define __RECORD_VOL_H_

#include "src/custom/custom.h"

// 录音功能页（实现见 record_vol.cpp）：
//   UI 控件由 GUI Guider 生成（setup_scr_screen_record_vol.c），本模块实现逻辑：
//   custom.h 中的 volume_recording/volume_stop/volume_acc/volume_dec/record_list。
//   录音经 ES8311 麦克风采集写入 SD 卡 /record/*.wav（16k 16bit mono），
//   频谱画在 cont_wave；录音列表在 list_records，可点播放、右侧删除。
//   volume_acc/dec 调整播放倍速（x0.5/x1/x1.5/x2）。
//
// 页面加载/卸载回调（注册进 screen_load，LVGL 线程调用）：
void record_vol_screen_load(SCREEN_LOAD_STAUS loadStatus);

#endif  // __RECORD_VOL_H_
