#ifndef UI_H
#define UI_H

#include "spreadsheet.h"

// Initialize UI
void ui_init(void);

// Cleanup UI
void ui_cleanup(void);

// Draw the spreadsheet
void ui_draw(Spreadsheet* sheet);

// Handle input
int ui_handle_input(Spreadsheet* sheet);

// Show status message
void ui_status(const char* message);

// Edit cell content
void ui_edit_cell(Spreadsheet* sheet);

// Get screen dimensions
void ui_get_size(int* rows, int* cols);

// Command mode (VIM-style)
void ui_command_mode(Spreadsheet* sheet);

// Show help
void ui_show_help(void);

// Search dialog
void ui_search(Spreadsheet* sheet);

// Show settings menu
void ui_settings_menu(Spreadsheet* sheet);

// Show main menu
void ui_main_menu(Spreadsheet* sheet);

// Show help menu
void ui_help_menu(void);

#endif // UI_H


