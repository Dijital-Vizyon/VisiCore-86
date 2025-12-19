#ifndef SPREADSHEET_H
#define SPREADSHEET_H

#include <stdbool.h>
#include <stdint.h>

#define MAX_ROWS 10000
#define MAX_COLS 1000
#define MAX_CELL_CONTENT 256

// Cell structure
typedef struct {
    char content[MAX_CELL_CONTENT];
    bool is_formula;
    double numeric_value;
    bool is_dirty;  // Needs recalculation
} Cell;

// Spreadsheet structure
typedef struct {
    Cell cells[MAX_ROWS][MAX_COLS];
    int cursor_row;
    int cursor_col;
    int view_start_row;
    int view_start_col;
    int num_rows;
    int num_cols;
    bool modified;
    char filename[512];
    // Copy/paste buffer
    char clipboard_content[MAX_CELL_CONTENT];
    int clipboard_row;
    int clipboard_col;
} Spreadsheet;

// Initialize spreadsheet
Spreadsheet* spreadsheet_init(void);

// Cleanup spreadsheet
void spreadsheet_free(Spreadsheet* sheet);

// Get cell at position
Cell* spreadsheet_get_cell(Spreadsheet* sheet, int row, int col);

// Set cell content
void spreadsheet_set_cell(Spreadsheet* sheet, int row, int col, const char* content);

// Move cursor
void spreadsheet_move_cursor(Spreadsheet* sheet, int delta_row, int delta_col);

// Get current cell
Cell* spreadsheet_get_current_cell(Spreadsheet* sheet);

// Recalculate all formulas
void spreadsheet_recalculate(Spreadsheet* sheet);

// Convert column number to letter (0 -> A, 25 -> Z, 26 -> AA, etc.)
void col_to_letter(int col, char* buffer, int buffer_size);

// Parse cell reference (e.g., "A1" -> row=0, col=0)
bool parse_cell_ref(const char* ref, int* row, int* col);

// Parse cell range (e.g., "A1:B5" -> start_row, start_col, end_row, end_col)
bool parse_cell_range(const char* range, int* start_row, int* start_col, int* end_row, int* end_col);

// Copy cell content
void spreadsheet_copy_cell(Spreadsheet* sheet, int src_row, int src_col, int dst_row, int dst_col);

// Copy range of cells
void spreadsheet_copy_range(Spreadsheet* sheet, int src_start_row, int src_start_col, 
                           int src_end_row, int src_end_col, int dst_start_row, int dst_start_col);

// Clear cell
void spreadsheet_clear_cell(Spreadsheet* sheet, int row, int col);

// Clear range
void spreadsheet_clear_range(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col);

// Find text in spreadsheet (returns true if found, sets row/col)
bool spreadsheet_find(Spreadsheet* sheet, const char* text, int* found_row, int* found_col, int start_row, int start_col);

// Get filename
const char* spreadsheet_get_filename(Spreadsheet* sheet);

// Set filename
void spreadsheet_set_filename(Spreadsheet* sheet, const char* filename);

#endif // SPREADSHEET_H

