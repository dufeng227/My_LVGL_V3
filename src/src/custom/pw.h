#ifndef PW_H
#define PW_H

#include <string.h>
#include <stdio.h>
#include "gui_guider.h"

#define PwCorrect "1234"

// --- 宏定义：给每个屏幕分配一个“位” ---
// 第0位控制 Screen 1.1 (Video)
#define FLAG_UPDATE_SCR_1_1 (1 << 0) // 二进制: 0000 0001
// 第1位控制 Screen 1.2 (检测)
#define FLAG_UPDATE_SCR_1_2 (1 << 1) // 二进制: 0000 0010
// 第2位控制 Screen 1.3 (AD9959)
#define FLAG_UPDATE_SCR_1_3 (1 << 2) // 二进制: 0000 0100
// 第3位控制 Screen 1.4 (Game)
#define FLAG_UPDATE_SCR_1_4 (1 << 3) // 二进制: 0000 1000
// 第4位控制 Screen 1.4 (Game)
#define FLAG_UPDATE_SCR_1_5 (1 << 4) // 二进制: 0001 0000

// --- 全局变量声明 ---
// 只需要这一个变量，就能管所有界面
extern volatile uint8_t Screen_Update_Flags;

extern char PwStr[20];

void remove_last_char(char *str);
void InputPw(uint32_t id, const char *str);

void create_gui(void);               // 创建GUI
void update_images(uint8_t MoveDir); // 更新图片
void UpdateScreen(uint8_t MoveDir);  // 更新屏幕
void update_screen_1_1(void);        // 屏幕1更新
void update_screen_1_2(void);        // 屏幕2更新
void update_screen_1_3(void);        // 屏幕3更新
void update_screen_1_4(void);        // 屏幕4更新

// 开机加载页
void StartLoadingScreen(void); // 启动加载页动画并在结束后跳转

// 调试
void Debug_Init_FlagLabel(void);   // 初始化调试标签
void Debug_Update_FlagLabel(void); // 刷新调试标签内容

#endif
