#include "stm32h7xx.h"   
#include "Menu.h"
#include "math.h"
#include "Delay.h"





float q=3.449575;


void Menu_RunMainMenu(void)
{
	static struct Option_Class Menu_StartOptionList[] = {
		{"<<<"},		
		{"设置", Menu_RunSettingMenu,},  
		{"频率谱", },  
		{"相位谱", Menu_RunSettingMenu,},  
		{"幅度谱", },  
		{"AM调制", Menu_RunSettingMenu,},  
		{"FM调制", },  
		{"扫频%f", Menu_RunSettingMenu,&q},  
		{"基波", Menu_RunSettingMenu,},  
		{"载波", Menu_RunSettingMenu,},  
		{"调制波", Menu_RunSettingMenu,},  

		{"..."}};
	Menu_RunMenu(Menu_StartOptionList);
}





/**********************************************************/














