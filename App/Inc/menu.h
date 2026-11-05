#ifndef MENU_H
#define MENU_H

#include <stdint.h>
#include "program_run.h"
#include "programs.h"

// Define the total number of menu items
#define NUM_ITEMS PROGRAM_COUNT

#define MENU_SCREEN_MENU 0
#define MENU_SCREEN_SETTINGS 1
#define MENU_SCREEN_ITEM 2

// Function prototype to render the menu
void Menu_Init();
void Menu_DrawProgramsScreen(int item_selected);
void Menu_DrawProgramSettingsScreen(ProgramId_t program,
                                    uint8_t selected_setting,
                                    uint8_t editing, uint8_t draft_option,
                                    MachineSettingsGroup_t machine_group);
void Menu_DrawItemScreen(int item_selected);
void Menu_SendUpdate(uint8_t screen, int item, uint8_t selected_setting,
                     uint8_t editing, uint8_t draft_option,
                     MachineSettingsGroup_t machine_group);
void Menu_RequestRedraw(void);
void Menu_Process(void);

#endif // MENU_H