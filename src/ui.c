#include "ui.h"
#include "fileio.h"
#include "theme.h"
#include <ncurses.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define STATUS_HEIGHT 2
#define HEADER_HEIGHT 2

static WINDOW* main_win = NULL;
static WINDOW* status_win = NULL;
static int screen_rows = 0;
static int screen_cols = 0;
static bool vim_mode = false;

void ui_init(void) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    
    // Enable colors if available
    if (has_colors()) {
        start_color();
        theme_init();
    }
    
    getmaxyx(stdscr, screen_rows, screen_cols);
    
    // Create main window
    main_win = newwin(screen_rows - STATUS_HEIGHT, screen_cols, 0, 0);
    status_win = newwin(STATUS_HEIGHT, screen_cols, screen_rows - STATUS_HEIGHT, 0);
    
    refresh();
}

void ui_cleanup(void) {
    if (main_win) delwin(main_win);
    if (status_win) delwin(status_win);
    endwin();
}

void ui_get_size(int* rows, int* cols) {
    if (rows) *rows = screen_rows - STATUS_HEIGHT - HEADER_HEIGHT;
    if (cols) *cols = screen_cols;
}

void ui_draw(Spreadsheet* sheet) {
    if (!sheet || !main_win) return;
    
    int win_rows, win_cols;
    getmaxyx(main_win, win_rows, win_cols);
    
    werase(main_win);
    werase(status_win);
    
    // Draw column headers
    wmove(main_win, 0, 0);
    wattron(main_win, COLOR_PAIR(2) | A_BOLD);
    wprintw(main_win, "   ");
    for (int c = sheet->view_start_col; c < sheet->view_start_col + (win_cols - 4) / 8 && c < sheet->num_cols; c++) {
        char col_letter[8];
        col_to_letter(c, col_letter, sizeof(col_letter));
        wprintw(main_win, "%-7s", col_letter);
    }
    wattroff(main_win, COLOR_PAIR(2) | A_BOLD);
    
    // Draw row numbers and cells
    int visible_rows = win_rows - HEADER_HEIGHT;
    for (int r = 0; r < visible_rows && (r + sheet->view_start_row) < sheet->num_rows; r++) {
        int actual_row = r + sheet->view_start_row;
        
        // Row number
        wmove(main_win, r + HEADER_HEIGHT, 0);
        wattron(main_win, COLOR_PAIR(2) | A_BOLD);
        wprintw(main_win, "%3d ", actual_row + 1);
        wattroff(main_win, COLOR_PAIR(2) | A_BOLD);
        
        // Cells
        for (int c = 0; c < (win_cols - 4) / 8 && (c + sheet->view_start_col) < sheet->num_cols; c++) {
            int actual_col = c + sheet->view_start_col;
            Cell* cell = spreadsheet_get_cell(sheet, actual_row, actual_col);
            
            int x = 4 + c * 8;
            wmove(main_win, r + HEADER_HEIGHT, x);
            
            // Highlight current cell with better visibility
            if (actual_row == sheet->cursor_row && actual_col == sheet->cursor_col) {
                wattron(main_win, COLOR_PAIR(4) | A_BOLD | A_REVERSE);
                // Draw a box around the cell for better visibility
                waddch(main_win, '[');
                if (cell && cell->content[0] != '\0') {
                    if (cell->is_formula) {
                        char display[6];
                        snprintf(display, sizeof(display), "%.2f", cell->numeric_value);
                        wprintw(main_win, "%-5s", display);
                    } else {
                        char display[6];
                        strncpy(display, cell->content, 5);
                        display[5] = '\0';
                        wprintw(main_win, "%-5s", display);
                    }
                } else {
                    wprintw(main_win, "     ");
                }
                waddch(main_win, ']');
                wattroff(main_win, COLOR_PAIR(4) | A_BOLD | A_REVERSE);
            } else {
                wattron(main_win, COLOR_PAIR(1));
                if (cell && cell->content[0] != '\0') {
                    if (cell->is_formula) {
                        char display[7];
                        snprintf(display, sizeof(display), "%.2f", cell->numeric_value);
                        wprintw(main_win, "%-7s", display);
                    } else {
                        char display[8];
                        strncpy(display, cell->content, 7);
                        display[7] = '\0';
                        wprintw(main_win, "%-7s", display);
                    }
                } else {
                    wprintw(main_win, "%-7s", "");
                }
                wattroff(main_win, COLOR_PAIR(1));
            }
        }
    }
    
    // Draw separator line
    wmove(main_win, HEADER_HEIGHT - 1, 0);
    wattron(main_win, COLOR_PAIR(2));
    for (int i = 0; i < win_cols; i++) {
        waddch(main_win, '-');
    }
    wattroff(main_win, COLOR_PAIR(2));
    
    // Status bar
    wattron(status_win, COLOR_PAIR(3) | A_REVERSE);
    char status[256];
    char col_letter[8];
    col_to_letter(sheet->cursor_col, col_letter, sizeof(col_letter));
    const char* filename = spreadsheet_get_filename(sheet);
    snprintf(status, sizeof(status), " Cell: %s%d | Row: %d/%d Col: %d/%d | %s%s%s | F10:Menu F2:Settings F1:Help",
             col_letter, sheet->cursor_row + 1,
             sheet->cursor_row + 1, sheet->num_rows,
             sheet->cursor_col + 1, sheet->num_cols,
             filename[0] ? filename : "Untitled",
             sheet->modified ? " [MODIFIED]" : "",
             vim_mode ? " [VIM]" : "");
    
    wprintw(status_win, "%-*s", win_cols, status);
    wattroff(status_win, COLOR_PAIR(3) | A_REVERSE);
    
    wrefresh(main_win);
    wrefresh(status_win);
}

void ui_status(const char* message) {
    if (!status_win || !message) return;
    
    wattron(status_win, COLOR_PAIR(3) | A_REVERSE);
    wmove(status_win, 1, 0);
    wprintw(status_win, "%-*s", screen_cols, message);
    wattroff(status_win, COLOR_PAIR(3) | A_REVERSE);
    wrefresh(status_win);
}

void ui_edit_cell(Spreadsheet* sheet) {
    if (!sheet) return;
    
    Cell* cell = spreadsheet_get_current_cell(sheet);
    char input[MAX_CELL_CONTENT];
    
    if (cell) {
        strncpy(input, cell->content, MAX_CELL_CONTENT - 1);
        input[MAX_CELL_CONTENT - 1] = '\0';
    } else {
        input[0] = '\0';
    }
    
    echo();
    curs_set(1);
    
    // Show input prompt
    ui_status("Enter cell content (press Enter to finish, Esc to cancel):");
    
    // Create input window
    WINDOW* input_win = newwin(3, screen_cols, screen_rows - 3, 0);
    wbkgd(input_win, COLOR_PAIR(3));
    box(input_win, 0, 0);
    mvwprintw(input_win, 0, 2, " Edit Cell ");
    wrefresh(input_win);
    
    // Get input
    wmove(input_win, 1, 2);
    wgetnstr(input_win, input, MAX_CELL_CONTENT - 1);
    
    delwin(input_win);
    noecho();
    curs_set(0);
    
    // Update cell
    if (input[0] != '\0') {
        spreadsheet_set_cell(sheet, sheet->cursor_row, sheet->cursor_col, input);
        spreadsheet_recalculate(sheet);
    }
    
    ui_status("");
}

void ui_command_mode(Spreadsheet* sheet) {
    if (!sheet) return;
    
    echo();
    curs_set(1);
    
    WINDOW* cmd_win = newwin(3, screen_cols, screen_rows - 3, 0);
    wbkgd(cmd_win, COLOR_PAIR(2));
    box(cmd_win, 0, 0);
    mvwprintw(cmd_win, 0, 2, " Command Mode ");
    wmove(cmd_win, 1, 2);
    wprintw(cmd_win, ":");
    wrefresh(cmd_win);
    
    char command[256];
    wgetnstr(cmd_win, command, sizeof(command) - 1);
    
    delwin(cmd_win);
    noecho();
    curs_set(0);
    
    // Parse command
    if (strncmp(command, "w", 1) == 0 || strncmp(command, "write", 5) == 0) {
        // Save
        char* filename = strchr(command, ' ');
        if (filename) {
            filename++;
            if (spreadsheet_save(sheet, filename)) {
                ui_status("Saved successfully");
            } else {
                ui_status("Error: Failed to save");
            }
        } else {
            const char* current_file = spreadsheet_get_filename(sheet);
            if (current_file[0] != '\0') {
                if (spreadsheet_save(sheet, current_file)) {
                    ui_status("Saved successfully");
                } else {
                    ui_status("Error: Failed to save");
                }
            } else {
                ui_status("Error: No filename specified");
            }
        }
    } else if (strncmp(command, "q", 1) == 0 || strncmp(command, "quit", 4) == 0) {
        // Quit (handled by return value)
    } else if (strncmp(command, "wq", 2) == 0) {
        // Save and quit
        const char* current_file = spreadsheet_get_filename(sheet);
        if (current_file[0] != '\0') {
            spreadsheet_save(sheet, current_file);
        }
    } else if (strncmp(command, "e ", 2) == 0 || strncmp(command, "edit ", 5) == 0) {
        // Edit/Open file
        char* filename = strchr(command, ' ');
        if (filename) {
            filename++;
            if (spreadsheet_load(sheet, filename)) {
                ui_status("Loaded successfully");
            } else {
                ui_status("Error: Failed to load");
            }
        }
    } else if (strncmp(command, "export ", 7) == 0) {
        // Export to CSV
        char* filename = command + 7;
        if (spreadsheet_export_csv(sheet, filename)) {
            ui_status("Exported to CSV successfully");
        } else {
            ui_status("Error: Failed to export");
        }
    } else if (strcmp(command, "help") == 0 || strcmp(command, "h") == 0) {
        ui_show_help();
    } else if (command[0] != '\0') {
        char msg[256];
        snprintf(msg, sizeof(msg), "Unknown command: %s", command);
        ui_status(msg);
    }
}

void ui_search(Spreadsheet* sheet) {
    if (!sheet) return;
    
    echo();
    curs_set(1);
    
    WINDOW* search_win = newwin(3, screen_cols, screen_rows - 3, 0);
    wbkgd(search_win, COLOR_PAIR(2));
    box(search_win, 0, 0);
    mvwprintw(search_win, 0, 2, " Search ");
    wmove(search_win, 1, 2);
    wprintw(search_win, "/");
    wrefresh(search_win);
    
    char search_text[256];
    wgetnstr(search_win, search_text, sizeof(search_text) - 1);
    
    delwin(search_win);
    noecho();
    curs_set(0);
    
    if (search_text[0] != '\0') {
        int found_row, found_col;
        int start_row = sheet->cursor_row;
        int start_col = sheet->cursor_col + 1;
        
        if (spreadsheet_find(sheet, search_text, &found_row, &found_col, start_row, start_col)) {
            sheet->cursor_row = found_row;
            sheet->cursor_col = found_col;
            // Adjust view
            if (found_row < sheet->view_start_row) {
                sheet->view_start_row = found_row;
            }
            if (found_col < sheet->view_start_col) {
                sheet->view_start_col = found_col;
            }
            char msg[256];
            snprintf(msg, sizeof(msg), "Found: %s", search_text);
            ui_status(msg);
        } else {
            // Try from beginning
            if (spreadsheet_find(sheet, search_text, &found_row, &found_col, 0, 0)) {
                sheet->cursor_row = found_row;
                sheet->cursor_col = found_col;
                sheet->view_start_row = found_row;
                sheet->view_start_col = found_col;
                char msg[256];
                snprintf(msg, sizeof(msg), "Found: %s (wrapped)", search_text);
                ui_status(msg);
            } else {
                char msg[256];
                snprintf(msg, sizeof(msg), "Not found: %s", search_text);
                ui_status(msg);
            }
        }
    }
}

void ui_show_help(void) {
    ui_help_menu();
}

void ui_settings_menu(Spreadsheet* sheet __attribute__((unused))) {
    int selected = 0;
    int max_items = THEME_COUNT + 1; // Themes + Back
    
    while (1) {
        WINDOW* menu_win = newwin(15, 50, (screen_rows - 15) / 2, (screen_cols - 50) / 2);
        wbkgd(menu_win, COLOR_PAIR(3));
        box(menu_win, 0, 0);
        mvwprintw(menu_win, 0, 2, " Settings ");
        
        int y = 2;
        mvwprintw(menu_win, y++, 4, "Theme Selection:");
        y++;
        
        for (int i = 0; i < THEME_COUNT; i++) {
            const Theme* theme = theme_get(i);
            bool is_current = (theme_get_current() == (ThemeType)i);
            
            if (selected == i) {
                wattron(menu_win, COLOR_PAIR(4) | A_REVERSE);
            } else if (is_current) {
                wattron(menu_win, COLOR_PAIR(2) | A_BOLD);
            }
            
            char line[64];
            snprintf(line, sizeof(line), "%s %s", is_current ? "[*]" : "[ ]", theme->name);
            mvwprintw(menu_win, y++, 6, "%s", line);
            
            wattroff(menu_win, COLOR_PAIR(4) | COLOR_PAIR(2) | A_REVERSE | A_BOLD);
        }
        
        y++;
        if (selected == THEME_COUNT) {
            wattron(menu_win, COLOR_PAIR(4) | A_REVERSE);
        }
        mvwprintw(menu_win, y++, 4, "Back");
        wattroff(menu_win, COLOR_PAIR(4) | A_REVERSE);
        
        mvwprintw(menu_win, 13, 2, "Arrow keys: Navigate | Enter: Select | ESC: Cancel");
        
        wrefresh(menu_win);
        
        int ch = getch();
        switch (ch) {
            case KEY_UP:
                selected = (selected - 1 + max_items) % max_items;
                break;
            case KEY_DOWN:
                selected = (selected + 1) % max_items;
                break;
            case '\n':
            case '\r':
            case KEY_ENTER:
                if (selected < THEME_COUNT) {
                    theme_set((ThemeType)selected);
                    ui_status("Theme changed");
                    delwin(menu_win);
                    return;
                } else if (selected == THEME_COUNT) {
                    delwin(menu_win);
                    return;
                }
                break;
            case 27: // ESC
                delwin(menu_win);
                return;
        }
        
        delwin(menu_win);
    }
}

void ui_main_menu(Spreadsheet* sheet) {
    const char* menu_items[] = {
        "New File",
        "Open File",
        "Save File",
        "Save As...",
        "Export to CSV",
        "---",
        "Settings",
        "Help",
        "---",
        "Quit"
    };
    int num_items = sizeof(menu_items) / sizeof(menu_items[0]);
    int selected = 0;
    
    while (1) {
        WINDOW* menu_win = newwin(15, 40, (screen_rows - 15) / 2, (screen_cols - 40) / 2);
        wbkgd(menu_win, COLOR_PAIR(3));
        box(menu_win, 0, 0);
        mvwprintw(menu_win, 0, 2, " Main Menu ");
        
        int y = 2;
        for (int i = 0; i < num_items; i++) {
            if (strcmp(menu_items[i], "---") == 0) {
                y++;
                continue;
            }
            
            if (selected == i) {
                wattron(menu_win, COLOR_PAIR(4) | A_REVERSE);
            }
            
            mvwprintw(menu_win, y++, 4, "%s", menu_items[i]);
            wattroff(menu_win, COLOR_PAIR(4) | A_REVERSE);
        }
        
        mvwprintw(menu_win, 13, 2, "Arrow keys: Navigate | Enter: Select");
        
        wrefresh(menu_win);
        
        int ch = getch();
        switch (ch) {
            case KEY_UP:
                do {
                    selected = (selected - 1 + num_items) % num_items;
                } while (strcmp(menu_items[selected], "---") == 0);
                break;
            case KEY_DOWN:
                do {
                    selected = (selected + 1) % num_items;
                } while (strcmp(menu_items[selected], "---") == 0);
                break;
            case '\n':
            case '\r':
            case KEY_ENTER:
                delwin(menu_win);
                switch (selected) {
                    case 0: // New File
                        if (sheet->modified) {
                            ui_status("Unsaved changes! Use Save first");
                        } else {
                            memset(sheet->cells, 0, sizeof(sheet->cells));
                            sheet->modified = false;
                            sheet->filename[0] = '\0';
                            ui_status("New file created");
                        }
                        return;
                    case 1: // Open File
                        {
                            ui_status("Enter filename to load: ");
                            echo();
                            curs_set(1);
                            char load_filename[512];
                            wgetnstr(stdscr, load_filename, sizeof(load_filename) - 1);
                            noecho();
                            curs_set(0);
                            if (load_filename[0] != '\0') {
                                if (spreadsheet_load(sheet, load_filename)) {
                                    ui_status("Loaded successfully");
                                } else {
                                    ui_status("Error: Failed to load");
                                }
                            }
                        }
                        return;
                    case 2: // Save File
                        {
                            const char* filename = spreadsheet_get_filename(sheet);
                            if (filename[0] == '\0') {
                                ui_status("Enter filename to save: ");
                                echo();
                                curs_set(1);
                                char save_filename[512];
                                wgetnstr(stdscr, save_filename, sizeof(save_filename) - 1);
                                noecho();
                                curs_set(0);
                                if (save_filename[0] != '\0') {
                                    if (spreadsheet_save(sheet, save_filename)) {
                                        ui_status("Saved successfully");
                                    } else {
                                        ui_status("Error: Failed to save");
                                    }
                                }
                            } else {
                                if (spreadsheet_save(sheet, filename)) {
                                    ui_status("Saved successfully");
                                } else {
                                    ui_status("Error: Failed to save");
                                }
                            }
                        }
                        return;
                    case 3: // Save As
                        {
                            ui_status("Enter filename to save: ");
                            echo();
                            curs_set(1);
                            char save_filename[512];
                            wgetnstr(stdscr, save_filename, sizeof(save_filename) - 1);
                            noecho();
                            curs_set(0);
                            if (save_filename[0] != '\0') {
                                if (spreadsheet_save(sheet, save_filename)) {
                                    ui_status("Saved successfully");
                                } else {
                                    ui_status("Error: Failed to save");
                                }
                            }
                        }
                        return;
                    case 4: // Export CSV
                        {
                            ui_status("Enter CSV filename: ");
                            echo();
                            curs_set(1);
                            char csv_filename[512];
                            wgetnstr(stdscr, csv_filename, sizeof(csv_filename) - 1);
                            noecho();
                            curs_set(0);
                            if (csv_filename[0] != '\0') {
                                if (spreadsheet_export_csv(sheet, csv_filename)) {
                                    ui_status("Exported to CSV successfully");
                                } else {
                                    ui_status("Error: Failed to export");
                                }
                            }
                        }
                        return;
                    case 6: // Settings
                        ui_settings_menu(sheet);
                        return;
                    case 7: // Help
                        ui_help_menu();
                        return;
                    case 9: // Quit
                        if (sheet->modified) {
                            ui_status("Unsaved changes! Use Save first");
                        } else {
                            return;
                        }
                        return;
                }
                return;
            case 27: // ESC
                delwin(menu_win);
                return;
        }
        
        delwin(menu_win);
    }
}

void ui_help_menu(void) {
    WINDOW* help_win = newwin(screen_rows - 4, screen_cols - 4, 2, 2);
    wbkgd(help_win, COLOR_PAIR(3));
    box(help_win, 0, 0);
    mvwprintw(help_win, 0, 2, " VisiCore-86 Help ");
    
    int y = 1;
    wattron(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 2, "Navigation:");
    wattroff(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 4, "Arrow Keys / hjkl (VIM) - Move cursor");
    mvwprintw(help_win, y++, 4, "Enter / = / i (VIM) - Edit cell");
    mvwprintw(help_win, y++, 4, "F10 or 'm' - Main Menu");
    mvwprintw(help_win, y++, 4, "F2 or 's' - Settings");
    mvwprintw(help_win, y++, 4, "F1 or '?' - Help");
    y++;
    
    wattron(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 2, "VIM Mode (Press ESC to toggle):");
    wattroff(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 4, "h/j/k/l - Left/Down/Up/Right");
    mvwprintw(help_win, y++, 4, "i - Insert mode (edit cell)");
    mvwprintw(help_win, y++, 4, "a - Append mode");
    mvwprintw(help_win, y++, 4, "x - Delete cell");
    mvwprintw(help_win, y++, 4, "d - Delete and copy to clipboard");
    mvwprintw(help_win, y++, 4, "y - Yank (copy)");
    mvwprintw(help_win, y++, 4, "p - Paste");
    mvwprintw(help_win, y++, 4, ": - Command mode");
    mvwprintw(help_win, y++, 4, "/ - Search");
    y++;
    
    wattron(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 2, "Commands:");
    wattroff(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 4, ":w [file] - Save");
    mvwprintw(help_win, y++, 4, ":e [file] - Open");
    mvwprintw(help_win, y++, 4, ":q - Quit");
    mvwprintw(help_win, y++, 4, ":wq - Save and quit");
    mvwprintw(help_win, y++, 4, ":export file.csv - Export to CSV");
    y++;
    
    wattron(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 2, "Shortcuts:");
    wattroff(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 4, "Ctrl+S - Save");
    mvwprintw(help_win, y++, 4, "Ctrl+O - Open");
    mvwprintw(help_win, y++, 4, "Ctrl+Q - Quit");
    mvwprintw(help_win, y++, 4, "c - Copy");
    mvwprintw(help_win, y++, 4, "v - Paste");
    mvwprintw(help_win, y++, 4, "f - Find");
    y++;
    
    wattron(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 2, "Formulas:");
    wattroff(help_win, COLOR_PAIR(2) | A_BOLD);
    mvwprintw(help_win, y++, 4, "=A1+B2 - Basic arithmetic");
    mvwprintw(help_win, y++, 4, "=SUM(A1:B5) - Sum range");
    mvwprintw(help_win, y++, 4, "=AVG(A1:B5) - Average");
    mvwprintw(help_win, y++, 4, "=MIN(A1:B5) - Minimum");
    mvwprintw(help_win, y++, 4, "=MAX(A1:B5) - Maximum");
    mvwprintw(help_win, y++, 4, "=COUNT(A1:B5) - Count cells");
    
    mvwprintw(help_win, screen_rows - 7, 2, "Press any key to close...");
    wrefresh(help_win);
    getch();
    delwin(help_win);
}

int ui_handle_input(Spreadsheet* sheet) {
    if (!sheet) return 0;
    
    int ch = getch();
    
    // VIM-style keybindings
    if (vim_mode || ch == 'h' || ch == 'j' || ch == 'k' || ch == 'l') {
        switch (ch) {
            case 'h':
                spreadsheet_move_cursor(sheet, 0, -1);
                if (sheet->cursor_col < sheet->view_start_col) {
                    sheet->view_start_col = sheet->cursor_col;
                }
                return 1;
            case 'j':
                spreadsheet_move_cursor(sheet, 1, 0);
                if (sheet->cursor_row >= sheet->view_start_row + screen_rows - STATUS_HEIGHT - HEADER_HEIGHT) {
                    sheet->view_start_row = sheet->cursor_row - (screen_rows - STATUS_HEIGHT - HEADER_HEIGHT) + 1;
                }
                return 1;
            case 'k':
                spreadsheet_move_cursor(sheet, -1, 0);
                if (sheet->cursor_row < sheet->view_start_row) {
                    sheet->view_start_row = sheet->cursor_row;
                }
                return 1;
            case 'l':
                spreadsheet_move_cursor(sheet, 0, 1);
                if (sheet->cursor_col >= sheet->view_start_col + (screen_cols - 4) / 8) {
                    sheet->view_start_col = sheet->cursor_col - (screen_cols - 4) / 8 + 1;
                }
                return 1;
            case 'i': // Insert mode
                vim_mode = false;
                ui_edit_cell(sheet);
                vim_mode = true;
                return 1;
            case 'a': // Append mode
                vim_mode = false;
                spreadsheet_move_cursor(sheet, 0, 1);
                ui_edit_cell(sheet);
                vim_mode = true;
                return 1;
            case 'x': // Delete character
                spreadsheet_clear_cell(sheet, sheet->cursor_row, sheet->cursor_col);
                spreadsheet_recalculate(sheet);
                return 1;
            case 'd': // Delete (copy to clipboard)
                {
                    Cell* cell = spreadsheet_get_current_cell(sheet);
                    if (cell) {
                        strncpy(sheet->clipboard_content, cell->content, MAX_CELL_CONTENT - 1);
                        sheet->clipboard_row = sheet->cursor_row;
                        sheet->clipboard_col = sheet->cursor_col;
                        spreadsheet_clear_cell(sheet, sheet->cursor_row, sheet->cursor_col);
                        spreadsheet_recalculate(sheet);
                        ui_status("Deleted (in clipboard)");
                    }
                }
                return 1;
            case 'y': // Yank (copy)
                {
                    Cell* cell = spreadsheet_get_current_cell(sheet);
                    if (cell) {
                        strncpy(sheet->clipboard_content, cell->content, MAX_CELL_CONTENT - 1);
                        sheet->clipboard_row = sheet->cursor_row;
                        sheet->clipboard_col = sheet->cursor_col;
                        ui_status("Yanked");
                    }
                }
                return 1;
            case 'p': // Paste
                if (sheet->clipboard_content[0] != '\0') {
                    spreadsheet_set_cell(sheet, sheet->cursor_row, sheet->cursor_col, sheet->clipboard_content);
                    spreadsheet_recalculate(sheet);
                    ui_status("Pasted");
                }
                return 1;
            case ':': // Command mode
                ui_command_mode(sheet);
                return 1;
            case '/': // Search
                ui_search(sheet);
                return 1;
            case '?': // Help
                ui_show_help();
                return 1;
            case 27: // ESC - exit VIM mode
                vim_mode = false;
                ui_status("Normal mode");
                return 1;
        }
    }
    
    // Standard keybindings
    switch (ch) {
        case KEY_UP:
            spreadsheet_move_cursor(sheet, -1, 0);
            if (sheet->cursor_row < sheet->view_start_row) {
                sheet->view_start_row = sheet->cursor_row;
            }
            return 1;
            
        case KEY_DOWN:
            spreadsheet_move_cursor(sheet, 1, 0);
            if (sheet->cursor_row >= sheet->view_start_row + screen_rows - STATUS_HEIGHT - HEADER_HEIGHT) {
                sheet->view_start_row = sheet->cursor_row - (screen_rows - STATUS_HEIGHT - HEADER_HEIGHT) + 1;
            }
            return 1;
            
        case KEY_LEFT:
            spreadsheet_move_cursor(sheet, 0, -1);
            if (sheet->cursor_col < sheet->view_start_col) {
                sheet->view_start_col = sheet->cursor_col;
            }
            return 1;
            
        case KEY_RIGHT:
            spreadsheet_move_cursor(sheet, 0, 1);
            if (sheet->cursor_col >= sheet->view_start_col + (screen_cols - 4) / 8) {
                sheet->view_start_col = sheet->cursor_col - (screen_cols - 4) / 8 + 1;
            }
            return 1;
            
        case '\n':
        case '\r':
        case KEY_ENTER:
            ui_edit_cell(sheet);
            return 1;
            
        case '=':
            ui_edit_cell(sheet);
            return 1;
            
        case 'c': // Copy (non-VIM)
        case 'C':
            {
                Cell* cell = spreadsheet_get_current_cell(sheet);
                if (cell) {
                    strncpy(sheet->clipboard_content, cell->content, MAX_CELL_CONTENT - 1);
                    sheet->clipboard_row = sheet->cursor_row;
                    sheet->clipboard_col = sheet->cursor_col;
                    ui_status("Copied");
                }
            }
            return 1;
            
        case 'v': // Paste (non-VIM)
        case 'V':
            if (sheet->clipboard_content[0] != '\0') {
                spreadsheet_set_cell(sheet, sheet->cursor_row, sheet->cursor_col, sheet->clipboard_content);
                spreadsheet_recalculate(sheet);
                ui_status("Pasted");
            }
            return 1;
            
        case 'f': // Find/Search
        case 'F':
            ui_search(sheet);
            return 1;
            
        case 19: // Ctrl+S - Save
            {
                const char* filename = spreadsheet_get_filename(sheet);
                if (filename[0] == '\0') {
                    ui_status("Enter filename to save: ");
                    echo();
                    curs_set(1);
                    char save_filename[512];
                    wgetnstr(stdscr, save_filename, sizeof(save_filename) - 1);
                    noecho();
                    curs_set(0);
                    if (save_filename[0] != '\0') {
                        if (spreadsheet_save(sheet, save_filename)) {
                            ui_status("Saved successfully");
                        } else {
                            ui_status("Error: Failed to save");
                        }
                    }
                } else {
                    if (spreadsheet_save(sheet, filename)) {
                        ui_status("Saved successfully");
                    } else {
                        ui_status("Error: Failed to save");
                    }
                }
            }
            return 1;
            
        case 15: // Ctrl+O - Open
            {
                ui_status("Enter filename to load: ");
                echo();
                curs_set(1);
                char load_filename[512];
                wgetnstr(stdscr, load_filename, sizeof(load_filename) - 1);
                noecho();
                curs_set(0);
                if (load_filename[0] != '\0') {
                    if (spreadsheet_load(sheet, load_filename)) {
                        ui_status("Loaded successfully");
                    } else {
                        ui_status("Error: Failed to load");
                    }
                }
            }
            return 1;
            
        case 17: // Ctrl+Q - Quit
            if (sheet->modified) {
                ui_status("Unsaved changes! Press Ctrl+Q again to quit without saving");
                int ch2 = getch();
                if (ch2 != 17) return 1;
            }
            return 0;
            
        case 27: // ESC
            if (!vim_mode) {
                vim_mode = true;
                ui_status("VIM mode enabled (press ? for help)");
            } else {
                vim_mode = false;
                ui_status("Normal mode");
            }
            return 1;
            
        case KEY_F(1): // F1 - Help
            ui_help_menu();
            return 1;
            
        case KEY_F(10): // F10 - Main Menu
        case 'm': // m - Menu
        case 'M':
            ui_main_menu(sheet);
            return 1;
            
        case KEY_F(2): // F2 - Settings
        case 's': // s - Settings
        case 'S':
            ui_settings_menu(sheet);
            return 1;
    }
    
    return 1;
}

