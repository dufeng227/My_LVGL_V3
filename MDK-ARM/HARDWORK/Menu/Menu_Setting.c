#include "Menu.h"
#include "lcd_rgb.h"
struct Option_Class Menu_SettingOptionList[];

void Set_CursorStyle(void)
{
	if (Menu_Global.CursorStyle == tiangle)
	{
		Menu_Global.CursorStyle = mouse;
		Menu_SettingOptionList[1].String = "光标风格[鼠标]";
	}
	else if (Menu_Global.CursorStyle == mouse)
	{
		Menu_Global.CursorStyle = frame;
		Menu_SettingOptionList[1].String = "光标风格[矩形]";
	}
	else if (Menu_Global.CursorStyle ==frame)
	{
		Menu_Global.CursorStyle = ball;
		Menu_SettingOptionList[1].String = "光标风格[球形]";
	}
	else
	{
		Menu_Global.CursorStyle = tiangle;
		Menu_SettingOptionList[1].String = "光标风格[四角]";
	}
	
//	else
//	{
//		Menu_Global.CursorStyle = reverse;
//		Menu_SettingOptionList[1].String = "光标风格[反相]";
//	}
}

void Set_animation_speed(void)
{
	static int8_t State = 0;

	if (State == 0)
	{
		Menu_Global.Cursor_ActSpeed = 0.2;
		Menu_Global.Slide_ActSpeed = 4;
		Menu_SettingOptionList[2].String = "动画速度[快]";
		State++;
	}
	else if (State == 1)
	{
		Menu_Global.Cursor_ActSpeed = 1;
		Menu_Global.Slide_ActSpeed = 16;
		Menu_SettingOptionList[2].String = "动画速度[关]";
		State++;
	}
	else if (State == 2)
	{
		Menu_Global.Cursor_ActSpeed = 0.1;
		Menu_Global.Slide_ActSpeed = 1.26;
		Menu_SettingOptionList[2].String = "动画速度[慢]";
		State++;
	}
	else
	{
		Menu_Global.Cursor_ActSpeed = 0.15;
		Menu_Global.Slide_ActSpeed = 2;
		Menu_SettingOptionList[2].String = "动画速度[中]";
		State = 0;
	}
}


void Set_Background_Color(void)
{
	
	
	if (Global_Back_Ground_Color == DARK_GREY)
	{
		Global_Back_Ground_Color = LCD_WHITE;
		LCD_SetBackColor(LCD_WHITE);
		Menu_SettingOptionList[3].String = "菜单背景色[纯白色]";
	}
	else if (Global_Back_Ground_Color == LCD_WHITE)
	{
		Global_Back_Ground_Color = LCD_BLACK;
		LCD_SetBackColor(LCD_BLACK);
		Menu_SettingOptionList[3].String = "菜单背景色[纯黑色]";
	}
	else if (Global_Back_Ground_Color ==LCD_BLACK)
	{
		Global_Back_Ground_Color = LCD_BLUE;
		LCD_SetBackColor(LCD_BLUE);
		Menu_SettingOptionList[3].String = "菜单背景色[纯蓝色]";
	}
	else if (Global_Back_Ground_Color ==LCD_BLUE)
	{
		Global_Back_Ground_Color = LCD_GREEN;
		LCD_SetBackColor(LCD_GREEN);
		Menu_SettingOptionList[3].String = "菜单背景色[纯绿色]";
	}
	else if (Global_Back_Ground_Color ==LCD_GREEN)
	{
		Global_Back_Ground_Color = LCD_RED;
		LCD_SetBackColor(LCD_RED);
		Menu_SettingOptionList[3].String = "菜单背景色[纯红色]";
	}	
	else if (Global_Back_Ground_Color ==LCD_RED)
	{
		Global_Back_Ground_Color = LCD_CYAN;
		LCD_SetBackColor(LCD_CYAN);
		Menu_SettingOptionList[3].String = "菜单背景色[蓝绿色]";
	}	
	else if (Global_Back_Ground_Color ==LCD_CYAN)
	{
		Global_Back_Ground_Color = LCD_MAGENTA;
		LCD_SetBackColor(LCD_MAGENTA);
		Menu_SettingOptionList[3].String = "菜单背景色[紫红色]";
	}	
	else if (Global_Back_Ground_Color ==LCD_MAGENTA)
	{
		Global_Back_Ground_Color = LCD_YELLOW;
		LCD_SetBackColor(LCD_YELLOW);
		Menu_SettingOptionList[3].String = "菜单背景色[黄色]";
	}	
	else if (Global_Back_Ground_Color==LCD_YELLOW)
	{
		Global_Back_Ground_Color = LCD_GREY;
		LCD_SetBackColor(LCD_GREY);
		Menu_SettingOptionList[3].String = "菜单背景色[灰色]";
	}
	else if (Global_Back_Ground_Color ==LCD_GREY)
	{
		Global_Back_Ground_Color = LIGHT_BLUE;
	  LCD_SetBackColor(LIGHT_BLUE);
		Menu_SettingOptionList[3].String = "菜单背景色[亮蓝色]";
	}
	else if (Global_Back_Ground_Color ==LIGHT_BLUE)
	{
		Global_Back_Ground_Color = LIGHT_GREEN;
		LCD_SetBackColor(LIGHT_GREEN);
		Menu_SettingOptionList[3].String = "菜单背景色[亮绿色]";
	}	
	else if (Global_Back_Ground_Color ==LIGHT_GREEN)
	{
		Global_Back_Ground_Color = LIGHT_RED;
		LCD_SetBackColor(LIGHT_RED);
		Menu_SettingOptionList[3].String = "菜单背景色[亮红色]";
	}
	else if (Global_Back_Ground_Color ==LIGHT_RED)
	{
		Global_Back_Ground_Color = LIGHT_CYAN;
		LCD_SetBackColor(LIGHT_CYAN);
		Menu_SettingOptionList[3].String = "菜单背景色[亮蓝绿色]";
	}	
	else if (Global_Back_Ground_Color ==LIGHT_CYAN)
	{
		Global_Back_Ground_Color = LIGHT_MAGENTA;
		LCD_SetBackColor(LIGHT_MAGENTA);
		Menu_SettingOptionList[3].String = "菜单背景色[亮紫红色]";
	}
	else if (Global_Back_Ground_Color==LIGHT_MAGENTA)
	{
		Global_Back_Ground_Color = LIGHT_YELLOW;
		LCD_SetBackColor(LIGHT_YELLOW);
		Menu_SettingOptionList[3].String = "菜单背景色[亮黄色]";
	}
	else if (Global_Back_Ground_Color ==LIGHT_YELLOW)
	{
		Global_Back_Ground_Color = LIGHT_GREY;
		LCD_SetBackColor(LIGHT_GREY);
		Menu_SettingOptionList[3].String = "菜单背景色[亮灰色]";
	}
	else if (Global_Back_Ground_Color ==LIGHT_GREY)
	{
		Global_Back_Ground_Color = DARK_BLUE;
		LCD_SetBackColor(DARK_BLUE);
		Menu_SettingOptionList[3].String = "菜单背景色[暗蓝色]";
	}
	else if (Global_Back_Ground_Color ==DARK_BLUE)
	{
		Global_Back_Ground_Color = DARK_GREEN;
		LCD_SetBackColor(DARK_GREEN);
		Menu_SettingOptionList[3].String = "菜单背景色[暗绿色]";
	}
	else if (Global_Back_Ground_Color ==DARK_GREEN)
	{
		Global_Back_Ground_Color= DARK_RED;
		LCD_SetBackColor(DARK_RED);
		Menu_SettingOptionList[3].String = "菜单背景色[暗红色]";
	}	
	else if (Global_Back_Ground_Color ==DARK_RED)
	{
		Global_Back_Ground_Color = DARK_CYAN;
		LCD_SetBackColor(DARK_CYAN);
		Menu_SettingOptionList[3].String = "菜单背景色[暗蓝绿色]";
	}
	else if (Global_Back_Ground_Color ==DARK_CYAN)
	{
		Global_Back_Ground_Color = DARK_MAGENTA;
		LCD_SetBackColor(DARK_MAGENTA);
		Menu_SettingOptionList[3].String = "菜单背景色[暗紫红色]";
	}
	else if (Global_Back_Ground_Color ==DARK_MAGENTA)
	{
		Global_Back_Ground_Color = DARK_YELLOW;
		LCD_SetBackColor(DARK_YELLOW);
		Menu_SettingOptionList[3].String = "菜单背景色[暗黄色]";
	}
	
	else  
	{
		Global_Back_Ground_Color = DARK_GREY;
    LCD_SetBackColor(DARK_GREY);
		Menu_SettingOptionList[3].String = "菜单背景色[暗灰色]";
	}			

}

void Set_Paintbrush_Color(void)
{
	if (Global_Paintbrush_Color == DARK_YELLOW )
	{
		Global_Paintbrush_Color  = DARK_GREY;
		LCD_SetColor(DARK_GREY);
		Menu_SettingOptionList[4].String = "画笔颜色[暗灰色]";
	}		
	
  else	if (Global_Paintbrush_Color  == DARK_GREY)
	{
		Global_Paintbrush_Color  = LCD_WHITE;
		LCD_SetColor(LCD_WHITE);
		Menu_SettingOptionList[4].String = "画笔颜色[纯白色]";
	}
	else if (Global_Paintbrush_Color  == LCD_WHITE)
	{
		Global_Paintbrush_Color  = LCD_BLACK;
		LCD_SetColor(LCD_BLACK);
		Menu_SettingOptionList[4].String = "画笔颜色[纯黑色]";
	}
	else if (Global_Paintbrush_Color  ==LCD_BLACK)
	{
		Global_Paintbrush_Color  = LCD_BLUE;
		LCD_SetColor(LCD_BLUE);
		Menu_SettingOptionList[4].String = "画笔颜色[纯蓝色]";
	}
	else if (Global_Paintbrush_Color  ==LCD_BLUE)
	{
		Global_Paintbrush_Color  = LCD_GREEN;
		LCD_SetColor(LCD_GREEN);
		Menu_SettingOptionList[4].String = "画笔颜色[纯绿色]";
	}
	else if (Global_Paintbrush_Color  ==LCD_GREEN)
	{
		Global_Paintbrush_Color  = LCD_RED;
		LCD_SetColor(LCD_RED);
		Menu_SettingOptionList[4].String = "画笔颜色[纯红色]";
	}	
	else if (Global_Paintbrush_Color  ==LCD_RED)
	{
		Global_Paintbrush_Color  = LCD_CYAN;
		LCD_SetColor(LCD_CYAN);
		Menu_SettingOptionList[4].String = "画笔颜色[蓝绿色]";
	}	
	else if (Global_Paintbrush_Color  ==LCD_CYAN)
	{
		Global_Paintbrush_Color  = LCD_MAGENTA;
		LCD_SetColor(LCD_MAGENTA);
		Menu_SettingOptionList[4].String = "画笔颜色[紫红色]";
	}	
	else if (Global_Paintbrush_Color  ==LCD_MAGENTA)
	{
		Global_Paintbrush_Color  = LCD_YELLOW;
		LCD_SetColor(LCD_YELLOW);
		Menu_SettingOptionList[4].String = "画笔颜色[黄色]";
	}	
	else if (Global_Paintbrush_Color  ==LCD_YELLOW)
	{
		Global_Paintbrush_Color  = LCD_GREY;
		LCD_SetColor(LCD_GREY);
		Menu_SettingOptionList[4].String = "画笔颜色[灰色]";
	}
	else if (Global_Paintbrush_Color  ==LCD_GREY)
	{
		Global_Paintbrush_Color  = LIGHT_BLUE;
		LCD_SetColor(LIGHT_BLUE);
		Menu_SettingOptionList[4].String = "画笔颜色[亮蓝色]";
	}
	else if (Global_Paintbrush_Color  ==LIGHT_BLUE)
	{
		Global_Paintbrush_Color  = LIGHT_GREEN;
		LCD_SetColor(LIGHT_GREEN);
		Menu_SettingOptionList[4].String = "画笔颜色[亮绿色]";
	}	
	else if (Global_Paintbrush_Color  ==LIGHT_GREEN)
	{
		Global_Paintbrush_Color  = LIGHT_RED;
		LCD_SetColor(LIGHT_RED);
		Menu_SettingOptionList[4].String = "画笔颜色[亮红色]";
	}
	else if (Global_Paintbrush_Color  ==LIGHT_RED)
	{
		Global_Paintbrush_Color  = LIGHT_CYAN;
		LCD_SetColor(LIGHT_CYAN);
		Menu_SettingOptionList[4].String = "画笔颜色[亮蓝绿色]";
	}	
	else if (Global_Paintbrush_Color  ==LIGHT_CYAN)
	{
		Global_Paintbrush_Color  = LIGHT_MAGENTA;
		LCD_SetColor(LIGHT_MAGENTA);
		Menu_SettingOptionList[4].String = "画笔颜色[亮紫红色]";
	}
	else if (Global_Paintbrush_Color  ==LIGHT_MAGENTA)
	{
		Global_Paintbrush_Color  = LIGHT_YELLOW;
		LCD_SetColor(LIGHT_YELLOW);
		Menu_SettingOptionList[4].String = "画笔颜色[亮黄色]";
	}
	else if (Global_Paintbrush_Color ==LIGHT_YELLOW)
	{
		Global_Paintbrush_Color = LIGHT_GREY;
		LCD_SetColor(LIGHT_GREY);
		Menu_SettingOptionList[4].String = "画笔颜色[亮灰色]";
	}
	else if (Global_Paintbrush_Color ==LIGHT_GREY)
	{
		Global_Paintbrush_Color = DARK_BLUE;
		LCD_SetColor(DARK_BLUE);
		Menu_SettingOptionList[4].String = "画笔颜色[暗蓝色]";
	}
	else if (Global_Paintbrush_Color ==DARK_BLUE)
	{
		Global_Paintbrush_Color = DARK_GREEN;
		LCD_SetColor(DARK_GREEN);
		Menu_SettingOptionList[4].String = "画笔颜色[暗绿色]";
	}
	else if (Global_Paintbrush_Color ==DARK_GREEN)
	{
		Global_Paintbrush_Color = DARK_RED;
		LCD_SetColor(DARK_RED);
		Menu_SettingOptionList[4].String = "画笔颜色[暗红色]";
	}
	else if (Global_Paintbrush_Color ==DARK_RED)
	{
		Global_Paintbrush_Color = DARK_CYAN;
		LCD_SetColor(DARK_CYAN);
		Menu_SettingOptionList[4].String = "画笔颜色[暗蓝绿色]";
	}
	else if (Global_Paintbrush_Color ==DARK_CYAN)
	{
		Global_Paintbrush_Color= DARK_MAGENTA;
		LCD_SetColor(DARK_MAGENTA);
		Menu_SettingOptionList[4].String = "画笔颜色[暗紫红色]";
	}
	else 
	{
		Global_Paintbrush_Color = DARK_YELLOW;
		LCD_SetColor(DARK_YELLOW);
		Menu_SettingOptionList[4].String = "画笔颜色[暗黄色]";
	}
		

}

void Menu_RunSettingMenu(void)
{
	Menu_RunMenu(Menu_SettingOptionList);
}

struct Option_Class Menu_SettingOptionList[] = {
	{"<<<"},
	{"光标风格[矩形]", Set_CursorStyle},
	{"动画速度[中]", Set_animation_speed},
	{"菜单背景色[纯黑色]", Set_Background_Color},
	{"画笔颜色[亮蓝色]", Set_Paintbrush_Color},	
	{".."}
};
