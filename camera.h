#ifndef __CAMERA_H__
#define __CAMERA_H__

#include "Arduino.h"
#include "src/custom/custom.h"   // SCREEN_LOAD_STAUS

/* 拍照页（screen_camera）
 * cont_photo：照片浏览（img_photo + 左右切换按钮）
 * cont_camera：拍照（代码创建"拍照"按钮）
 *
 * 拍照走 Usb_camera（UVC host，与机器人页共用单例）：
 * JPEG 存到 SD 卡 /camera/capNNNN.jpg，LVGL 用 "S:/camera/..." 路径显示。
 * 拍照在独立任务里做（首次枚举摄像头约 5 秒，不能卡 LVGL 线程），
 * 完成后由 LVGL 定时器回主线程刷新列表、显示新照片并滑到浏览视图。
 */

// 在 screen_load_register 注册表里挂到 camera_screen_load（main.cpp）
void camera_win_load(SCREEN_LOAD_STAUS status);

#endif /* __CAMERA_H__ */
