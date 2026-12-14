#ifndef __FISHTANK_H_
#define __FISHTANK_H_

#include "src/custom/custom.h"

// 赛博鱼缸独立页面（渲染层见 fishtank.cpp）：
//   分层 sprite 渲染 + 简化 boids 游动 + 每条鱼的饥饿属性；
//   点击屏幕手动投喂；本页不启用小智 AI，也不向 AI 暴露任何鱼缸工具。
// 思路参考 CYD Aquarium(AGPL) 与 pocket-tank(MIT)，未拷贝任何源码。

// 页面加载/卸载回调（注册进 screen_load，LVGL 线程调用）：
// LOADED 启动游动定时器；UNLOAD 停止定时器并解绑控件指针（对象随 screen 删除）
void fishtank_screen_load(SCREEN_LOAD_STAUS loadStatus);

#endif  // __FISHTANK_H_
