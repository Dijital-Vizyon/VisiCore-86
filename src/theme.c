#include "theme.h"
#include <ncurses.h>
#include <string.h>

static ThemeType current_theme = THEME_RETRO_GREEN;

static Theme themes[THEME_COUNT] = {
    // THEME_RETRO_GREEN
    {
        .text_fg = COLOR_GREEN,
        .text_bg = COLOR_BLACK,
        .header_fg = COLOR_YELLOW,
        .header_bg = COLOR_BLACK,
        .cursor_fg = COLOR_BLACK,
        .cursor_bg = COLOR_GREEN,
        .status_fg = COLOR_WHITE,
        .status_bg = COLOR_BLACK,
        .name = "Retro Green"
    },
    // THEME_RETRO_AMBER
    {
        .text_fg = COLOR_YELLOW,
        .text_bg = COLOR_BLACK,
        .header_fg = COLOR_YELLOW,
        .header_bg = COLOR_BLACK,
        .cursor_fg = COLOR_BLACK,
        .cursor_bg = COLOR_YELLOW,
        .status_fg = COLOR_WHITE,
        .status_bg = COLOR_BLACK,
        .name = "Retro Amber"
    },
    // THEME_MONOCHROME
    {
        .text_fg = COLOR_WHITE,
        .text_bg = COLOR_BLACK,
        .header_fg = COLOR_WHITE,
        .header_bg = COLOR_BLACK,
        .cursor_fg = COLOR_BLACK,
        .cursor_bg = COLOR_WHITE,
        .status_fg = COLOR_WHITE,
        .status_bg = COLOR_BLACK,
        .name = "Monochrome"
    },
    // THEME_BLUE
    {
        .text_fg = COLOR_CYAN,
        .text_bg = COLOR_BLUE,
        .header_fg = COLOR_WHITE,
        .header_bg = COLOR_BLUE,
        .cursor_fg = COLOR_BLACK,
        .cursor_bg = COLOR_CYAN,
        .status_fg = COLOR_WHITE,
        .status_bg = COLOR_BLUE,
        .name = "Blue"
    },
    // THEME_CYAN
    {
        .text_fg = COLOR_CYAN,
        .text_bg = COLOR_BLACK,
        .header_fg = COLOR_WHITE,
        .header_bg = COLOR_BLACK,
        .cursor_fg = COLOR_BLACK,
        .cursor_bg = COLOR_CYAN,
        .status_fg = COLOR_WHITE,
        .status_bg = COLOR_BLACK,
        .name = "Cyan"
    }
};

ThemeType theme_get_current(void) {
    return current_theme;
}

void theme_set(ThemeType theme) {
    if (theme >= 0 && theme < THEME_COUNT) {
        current_theme = theme;
        theme_init();
    }
}

const Theme* theme_get(ThemeType theme) {
    if (theme >= 0 && theme < THEME_COUNT) {
        return &themes[theme];
    }
    return &themes[THEME_RETRO_GREEN];
}

void theme_init(void) {
    if (!has_colors()) return;
    
    const Theme* t = theme_get(current_theme);
    
    // Initialize color pairs
    init_pair(1, t->text_fg, t->text_bg);        // Text
    init_pair(2, t->header_fg, t->header_bg);    // Headers
    init_pair(3, t->status_fg, t->status_bg);     // Status
    init_pair(4, t->cursor_fg, t->cursor_bg);    // Cursor (reversed)
    init_pair(5, COLOR_RED, COLOR_BLACK);        // Error/Warning
    init_pair(6, COLOR_GREEN, COLOR_BLACK);      // Success
}

