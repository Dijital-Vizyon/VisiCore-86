#ifndef THEME_H
#define THEME_H

typedef enum {
    THEME_RETRO_GREEN,      // Original green/amber
    THEME_RETRO_AMBER,      // Amber on black
    THEME_MONOCHROME,       // White on black
    THEME_BLUE,             // Blue theme
    THEME_CYAN,             // Cyan theme
    THEME_COUNT
} ThemeType;

typedef struct {
    int text_fg;
    int text_bg;
    int header_fg;
    int header_bg;
    int cursor_fg;
    int cursor_bg;
    int status_fg;
    int status_bg;
    const char* name;
} Theme;

// Get current theme
ThemeType theme_get_current(void);

// Set theme
void theme_set(ThemeType theme);

// Get theme colors
const Theme* theme_get(ThemeType theme);

// Initialize themes
void theme_init(void);

#endif // THEME_H

