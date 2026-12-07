#ifndef __CHAT_ROBOT_H_
#define __CHAT_ROBOT_H_
#include <Arduino.h>
#include "src/custom/custom.h"
void robot_win_load(SCREEN_LOAD_STAUS loadstatus);

// 鱼缸页作为 AI 会话宿主：进页确保引擎/任务就绪（无 WiFi 返回 false），
// 离页走与机器人页相同的资源回收。MCP 喂食等在鱼缸页对话中实时生效。
bool chat_fishtank_enter(void);
void chat_fishtank_leave(void);

#endif