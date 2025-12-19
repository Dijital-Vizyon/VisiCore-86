#include "spreadsheet.h"
#include "formula.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

Spreadsheet* spreadsheet_init(void) {
    Spreadsheet* sheet = (Spreadsheet*)malloc(sizeof(Spreadsheet));
    if (!sheet) return NULL;
    
    memset(sheet, 0, sizeof(Spreadsheet));
    sheet->cursor_row = 0;
    sheet->cursor_col = 0;
    sheet->view_start_row = 0;
    sheet->view_start_col = 0;
    sheet->num_rows = 100;
    sheet->num_cols = 26;
    sheet->modified = false;
    sheet->filename[0] = '\0';
    sheet->clipboard_content[0] = '\0';
    sheet->clipboard_row = -1;
    sheet->clipboard_col = -1;
    
    return sheet;
}

void spreadsheet_free(Spreadsheet* sheet) {
    if (sheet) {
        free(sheet);
    }
}

Cell* spreadsheet_get_cell(Spreadsheet* sheet, int row, int col) {
    if (!sheet || row < 0 || row >= MAX_ROWS || col < 0 || col >= MAX_COLS) {
        return NULL;
    }
    return &sheet->cells[row][col];
}

void spreadsheet_set_cell(Spreadsheet* sheet, int row, int col, const char* content) {
    if (!sheet || !content) return;
    if (row < 0 || row >= MAX_ROWS || col < 0 || col >= MAX_COLS) return;
    
    Cell* cell = &sheet->cells[row][col];
    strncpy(cell->content, content, MAX_CELL_CONTENT - 1);
    cell->content[MAX_CELL_CONTENT - 1] = '\0';
    
    cell->is_formula = is_formula(content);
    cell->is_dirty = true;
    sheet->modified = true;
    
    // Evaluate if it's a formula
    if (cell->is_formula) {
        cell->numeric_value = formula_evaluate(content, sheet);
    } else {
        // Try to parse as number
        char* endptr;
        cell->numeric_value = strtod(content, &endptr);
        if (*endptr != '\0' && *endptr != '\n') {
            cell->numeric_value = 0.0;
        }
    }
}

void spreadsheet_move_cursor(Spreadsheet* sheet, int delta_row, int delta_col) {
    if (!sheet) return;
    
    int new_row = sheet->cursor_row + delta_row;
    int new_col = sheet->cursor_col + delta_col;
    
    if (new_row >= 0 && new_row < MAX_ROWS) {
        sheet->cursor_row = new_row;
    }
    if (new_col >= 0 && new_col < MAX_COLS) {
        sheet->cursor_col = new_col;
    }
}

Cell* spreadsheet_get_current_cell(Spreadsheet* sheet) {
    if (!sheet) return NULL;
    return spreadsheet_get_cell(sheet, sheet->cursor_row, sheet->cursor_col);
}

void col_to_letter(int col, char* buffer, int buffer_size) {
    if (!buffer || buffer_size < 2) return;
    
    int len = 0;
    col++;
    
    while (col > 0 && len < buffer_size - 1) {
        col--;
        buffer[len++] = 'A' + (col % 26);
        col /= 26;
    }
    
    // Reverse the string
    for (int i = 0; i < len / 2; i++) {
        char temp = buffer[i];
        buffer[i] = buffer[len - 1 - i];
        buffer[len - 1 - i] = temp;
    }
    
    buffer[len] = '\0';
}

bool parse_cell_ref(const char* ref, int* row, int* col) {
    if (!ref || !row || !col) return false;
    
    int c = 0;
    int r = 0;
    int i = 0;
    
    // Parse column letters
    while (ref[i] >= 'A' && ref[i] <= 'Z') {
        c = c * 26 + (ref[i] - 'A' + 1);
        i++;
    }
    
    if (c == 0) return false;
    c--; // Convert to 0-based
    
    // Parse row number
    if (ref[i] >= '0' && ref[i] <= '9') {
        r = atoi(&ref[i]) - 1; // Convert to 0-based
    } else {
        return false;
    }
    
    *row = r;
    *col = c;
    return true;
}

void spreadsheet_recalculate(Spreadsheet* sheet) {
    if (!sheet) return;
    
    // Mark all formula cells as dirty
    for (int r = 0; r < MAX_ROWS; r++) {
        for (int c = 0; c < MAX_COLS; c++) {
            Cell* cell = &sheet->cells[r][c];
            if (cell->is_formula) {
                cell->is_dirty = true;
            }
        }
    }
    
    // Recalculate dirty cells (simple approach - recalculate all formulas)
    for (int r = 0; r < MAX_ROWS; r++) {
        for (int c = 0; c < MAX_COLS; c++) {
            Cell* cell = &sheet->cells[r][c];
            if (cell->is_formula && cell->is_dirty) {
                cell->numeric_value = formula_evaluate(cell->content, sheet);
                cell->is_dirty = false;
            }
        }
    }
}

bool parse_cell_range(const char* range, int* start_row, int* start_col, int* end_row, int* end_col) {
    if (!range || !start_row || !start_col || !end_row || !end_col) return false;
    
    char* colon = strchr(range, ':');
    if (!colon) return false;
    
    char start_ref[32], end_ref[32];
    int len = colon - range;
    if (len >= (int)sizeof(start_ref)) return false;
    
    strncpy(start_ref, range, len);
    start_ref[len] = '\0';
    strncpy(end_ref, colon + 1, sizeof(end_ref) - 1);
    end_ref[sizeof(end_ref) - 1] = '\0';
    
    if (!parse_cell_ref(start_ref, start_row, start_col)) return false;
    if (!parse_cell_ref(end_ref, end_row, end_col)) return false;
    
    // Ensure start <= end
    if (*start_row > *end_row) {
        int temp = *start_row;
        *start_row = *end_row;
        *end_row = temp;
    }
    if (*start_col > *end_col) {
        int temp = *start_col;
        *start_col = *end_col;
        *end_col = temp;
    }
    
    return true;
}

void spreadsheet_copy_cell(Spreadsheet* sheet, int src_row, int src_col, int dst_row, int dst_col) {
    if (!sheet) return;
    
    Cell* src = spreadsheet_get_cell(sheet, src_row, src_col);
    if (!src) return;
    
    spreadsheet_set_cell(sheet, dst_row, dst_col, src->content);
}

void spreadsheet_copy_range(Spreadsheet* sheet, int src_start_row, int src_start_col, 
                            int src_end_row, int src_end_col, int dst_start_row, int dst_start_col) {
    if (!sheet) return;
    
    int row_diff = dst_start_row - src_start_row;
    int col_diff = dst_start_col - src_start_col;
    
    for (int r = src_start_row; r <= src_end_row; r++) {
        for (int c = src_start_col; c <= src_end_col; c++) {
            int dst_r = r + row_diff;
            int dst_c = c + col_diff;
            
            if (dst_r >= 0 && dst_r < MAX_ROWS && dst_c >= 0 && dst_c < MAX_COLS) {
                Cell* src = spreadsheet_get_cell(sheet, r, c);
                if (src && src->content[0] != '\0') {
                    spreadsheet_set_cell(sheet, dst_r, dst_c, src->content);
                }
            }
        }
    }
}

void spreadsheet_clear_cell(Spreadsheet* sheet, int row, int col) {
    if (!sheet) return;
    
    Cell* cell = spreadsheet_get_cell(sheet, row, col);
    if (cell) {
        cell->content[0] = '\0';
        cell->is_formula = false;
        cell->numeric_value = 0.0;
        cell->is_dirty = false;
        sheet->modified = true;
    }
}

void spreadsheet_clear_range(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col) {
    if (!sheet) return;
    
    for (int r = start_row; r <= end_row; r++) {
        for (int c = start_col; c <= end_col; c++) {
            spreadsheet_clear_cell(sheet, r, c);
        }
    }
}

bool spreadsheet_find(Spreadsheet* sheet, const char* text, int* found_row, int* found_col, int start_row, int start_col) {
    if (!sheet || !text || !found_row || !found_col) return false;
    
    for (int r = start_row; r < MAX_ROWS; r++) {
        int start_c = (r == start_row) ? start_col : 0;
        for (int c = start_c; c < MAX_COLS; c++) {
            Cell* cell = spreadsheet_get_cell(sheet, r, c);
            if (cell && strstr(cell->content, text) != NULL) {
                *found_row = r;
                *found_col = c;
                return true;
            }
        }
    }
    
    return false;
}

const char* spreadsheet_get_filename(Spreadsheet* sheet) {
    if (!sheet) return "";
    return sheet->filename;
}

void spreadsheet_set_filename(Spreadsheet* sheet, const char* filename) {
    if (!sheet || !filename) return;
    strncpy(sheet->filename, filename, sizeof(sheet->filename) - 1);
    sheet->filename[sizeof(sheet->filename) - 1] = '\0';
}

