#ifndef __MENU_H
#define __MENU_H
#include <stdio.h>
#include <stdarg.h>
#include "stm32h7xx.h"// Device header
#include <string.h>
#include "Key.h"

/*中文字符字节宽度*/
#define OLED_CHN_CHAR_WIDTH			3		//UTF-8编码格式给3，GB2312编码格式给2

/*字模基本单元*/
typedef struct 
{
	uint8_t Data[32];						//字模数据
	char Index[OLED_CHN_CHAR_WIDTH + 1];	//汉字索引
} ChineseCell_t;

/*字模基本单元*/
typedef struct 
{
	uint8_t Data[128];						//字模数据
	char Index[OLED_CHN_CHAR_WIDTH + 1];	//汉字索引
} Chinese_32_Cell_t;

struct Option_Class
{
	char *String;		// 选项名字
	void (*func)(void); // 函数指针
	float *Variable;	// 可选变量
	uint8_t StrLen;		// 由于中文占三个字节,用strlen计算名字长度不再准确,故需额外储存名字长度
};

enum CursorStyle
{
	
	reverse,
	ball,
	mouse,
	frame,
	tiangle,
};

extern uint32_t  Global_Back_Ground_Color;
extern uint32_t  Global_Paintbrush_Color;

enum Back_Ground_Color
{
 	BLCD_WHITE     ,	// 纯白色
 	BLCD_BLACK     ,	// 纯黑色

 	BLCD_BLUE      ,	//	纯蓝色
 	BLCD_GREEN     ,   //	纯绿色
 	BLCD_RED       ,   //	纯红色
 	BLCD_CYAN      ,   //	蓝绿色
 	BLCD_MAGENTA   ,   //	紫红色
 	BLCD_YELLOW    ,   //	黄色
 	BLCD_GREY      ,   //	灰色

 	BLIGHT_BLUE    ,   //	亮蓝色
 	BLIGHT_GREEN   ,   //	亮绿色
 	BLIGHT_RED     ,   //	亮红色
 	BLIGHT_CYAN    ,   //	亮蓝绿色
 	BLIGHT_MAGENTA ,   //	亮紫红色
 	BLIGHT_YELLOW  ,   //	亮黄色
 	BLIGHT_GREY    ,   //	亮灰色

 	BDARK_BLUE     ,   //	暗蓝色
 	BDARK_GREEN    ,   //	暗绿色
 	BDARK_RED      ,   //	暗红色
 	BDARK_CYAN     ,   //	暗蓝绿色
 	BDARK_MAGENTA  ,   //	暗紫红色
 	BDARK_YELLOW   ,   //	暗黄色
 	BDARK_GREY     ,   //	暗灰色
};

enum Paintbrush_Color
{
 	PLCD_WHITE     ,	// 纯白色
 	PLCD_BLACK     ,	// 纯黑色

 	PLCD_BLUE      ,	//	纯蓝色
 	PLCD_GREEN     ,   //	纯绿色
 	PLCD_RED       ,   //	纯红色
 	PLCD_CYAN      ,   //	蓝绿色
 	PLCD_MAGENTA   ,   //	紫红色
 	PLCD_YELLOW    ,   //	黄色
 	PLCD_GREY      ,   //	灰色

 	PLIGHT_BLUE    ,   //	亮蓝色
 	PLIGHT_GREEN   ,   //	亮绿色
 	PLIGHT_RED     ,   //	亮红色
 	PLIGHT_CYAN    ,   //	亮蓝绿色
 	PLIGHT_MAGENTA ,   //	亮紫红色
 	PLIGHT_YELLOW  ,   //	亮黄色
 	PLIGHT_GREY    ,   //	亮灰色

 	PDARK_BLUE     ,   //	暗蓝色
 	PDARK_GREEN    ,   //	暗绿色
 	PDARK_RED      ,   //	暗红色
 	PDARK_CYAN     ,   //	暗蓝绿色
 	PDARK_MAGENTA  ,   //	暗紫红色
 	PDARK_YELLOW   ,   //	暗黄色
 	PDARK_GREY     ,   //	暗灰色
};

struct MenuProperty
{
	float Cursor_Actual_X;		  // 当前光标位置X
	float Cursor_Actual_Y;		  // 当前光标位置Y
	float Cursor_Actual_W;		  // 当前光标尺寸宽
	float Cursor_Actual_H;		  // 当前光标尺寸高
	
 enum Back_Ground_Color Back_Ground_Color;	
 enum Paintbrush_Color	Paintbrush_Color;
	 
	enum CursorStyle CursorStyle; // 光标风格;
	float Cursor_ActSpeed;		  // 光标动画速度系数;
	float Slide_ActSpeed;		  // 滚动动画速度系数;
	int16_t Font_Width;			  // 字体宽度
	int16_t Font_Height;			  // 字体宽度
	int16_t Line_Height;			  // 行高
	int16_t Layout_Margin;		  // 页边距

	int16_t Window_X;				// 窗口位置X
	int16_t Window_Y;                // 窗口位置Y
	uint16_t Window_W;               // 窗口宽度
	uint16_t Window_H;               // 窗口高度
};

extern struct MenuProperty Menu_Global;

void Menu_RunMenu(struct Option_Class *MU);//菜单运行核心逻辑函数
/**********************************************************/
/**********************菜单链表函数**************************/


void Menu_RunMainMenu(void);//主菜单
void Menu_RunSettingMenu(void);//设置菜单





/**********************************************************/
/*********************菜单滚动函数**********************/


int8_t Menu_RollEvent(void);
int8_t Menu_EnterEvent(void);
int8_t Menu_BackEvent(void);
/**********************************************************/
uint8_t Menu_GetOptionStrLen(char *String);
uint8_t Menu_PrintfOptionStr(
uint16_t X,
uint16_t Y, 
uint16_t Width,
uint16_t Height,
uint8_t FontSize, 
char *format, ...);
/**********************************************************/
float Menu_CurveMigration(  //平滑偏移函数
	float Actual_Value,
	float Target_Value, 
		float Act_Speed);

void  Menu_ShowCursor( //菜单平滑显示光标函数
	float Target_Cur_X, 
	float Target_Cur_Y, 
		float Target_Cur_W, 
			float Target_Cur_H, 
				enum CursorStyle CurStyle, 
					float Cur_Act_Speed);
/**********************************************************/
/********************菜单显示函数************************/				
				
void Menu_ShowWallpaper(const uint8_t *Wallpaper);//显示壁纸函数

void LCD_MyShowChinese(      // 汉字单字打印函数
	int16_t X, 
	int16_t Y, 
char *Hanzi,
	uint8_t FontSize); 
void LCD_ShowString(         // 中英文打印函数
	uint16_t X,
uint16_t Y,
char *String,
	uint8_t FontSize); 
uint16_t LCD_ShowStringArea(  // 区域打印函数
uint16_t X, 
uint16_t Y, 
uint16_t Width,
uint16_t Height,
char *String, 
	uint8_t FontSize); 
uint8_t Menu_GetOptionStrLen_fl(char *String);//获取字符串长度函数
#endif
