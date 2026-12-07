#ifndef __FISHTANK_H_
#define __FISHTANK_H_

#include "src/custom/custom.h"

// 赛博鱼缸独立页面（渲染层见 fishtank.cpp）：
//   分层 sprite 渲染 + 简化 boids 游动 + 每条鱼的饥饿属性；
//   云端 AI 通过 MCP 工具投喂/查状态，充当地端规则之外的"鱼脑"。
// 思路参考 CYD Aquarium(AGPL) 与 pocket-tank(MIT)，未拷贝任何源码。

// 页面加载/卸载回调（注册进 screen_load，LVGL 线程调用）：
// LOADED 启动游动定时器；UNLOAD 停止定时器并解绑控件指针（对象随 screen 删除）
void fishtank_screen_load(SCREEN_LOAD_STAUS loadStatus);

// AI 撒鱼食：任意线程可调（MCP 线程置标志，LVGL 定时器里生效）
void fishtank_request_feed(void);

// 鱼缸状态快照（任意线程可调），返回一句话供 AI 播报
void fishtank_status_text(char *buf, int buf_len);

#endif  // __FISHTANK_H_
