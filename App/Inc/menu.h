#ifndef MENU_H
#define MENU_H

#include <stdint.h>

// Define the total number of menu items
#define NUM_ITEMS 3

// Function prototype to render the menu
void Menu_Init();
void Menu_Draw(int item_selected);
void Menu_DrawItemScreen(int item_selected);
void Menu_SendUpdate(uint8_t screen, int item);
void Menu_RequestRedraw(void);
void Menu_Process(void);

#endif // MENU_H