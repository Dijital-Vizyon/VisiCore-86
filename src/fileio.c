#include "fileio.h"
#include "spreadsheet.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <stdbool.h>

// Simple binary format: header + cell data
#define FILE_MAGIC "VC86"
#define FILE_VERSION 1

bool spreadsheet_save(Spreadsheet* sheet, const char* filename) {
    if (!sheet || !filename) return false;
    
    FILE* fp = fopen(filename, "wb");
    if (!fp) return false;
    
    // Write header
    fwrite(FILE_MAGIC, 4, 1, fp);
    uint32_t version = FILE_VERSION;
    fwrite(&version, sizeof(version), 1, fp);
    
    // Write dimensions
    fwrite(&sheet->num_rows, sizeof(sheet->num_rows), 1, fp);
    fwrite(&sheet->num_cols, sizeof(sheet->num_cols), 1, fp);
    
    // Write cells (only non-empty ones)
    int non_empty_count = 0;
    for (int r = 0; r < sheet->num_rows; r++) {
        for (int c = 0; c < sheet->num_cols; c++) {
            Cell* cell = &sheet->cells[r][c];
            if (cell->content[0] != '\0') {
                non_empty_count++;
            }
        }
    }
    
    fwrite(&non_empty_count, sizeof(non_empty_count), 1, fp);
    
    // Write non-empty cells
    for (int r = 0; r < sheet->num_rows; r++) {
        for (int c = 0; c < sheet->num_cols; c++) {
            Cell* cell = &sheet->cells[r][c];
            if (cell->content[0] != '\0') {
                fwrite(&r, sizeof(r), 1, fp);
                fwrite(&c, sizeof(c), 1, fp);
                uint16_t len = strlen(cell->content);
                fwrite(&len, sizeof(len), 1, fp);
                fwrite(cell->content, len, 1, fp);
            }
        }
    }
    
    fclose(fp);
    spreadsheet_set_filename(sheet, filename);
    sheet->modified = false;
    return true;
}

bool spreadsheet_load(Spreadsheet* sheet, const char* filename) {
    if (!sheet || !filename) return false;
    
    FILE* fp = fopen(filename, "rb");
    if (!fp) return false;
    
    // Read and verify header
    char magic[5] = {0};
    fread(magic, 4, 1, fp);
    if (strcmp(magic, FILE_MAGIC) != 0) {
        fclose(fp);
        return false;
    }
    
    uint32_t version;
    fread(&version, sizeof(version), 1, fp);
    if (version != FILE_VERSION) {
        fclose(fp);
        return false;
    }
    
    // Clear existing data
    memset(sheet->cells, 0, sizeof(sheet->cells));
    
    // Read dimensions
    fread(&sheet->num_rows, sizeof(sheet->num_rows), 1, fp);
    fread(&sheet->num_cols, sizeof(sheet->num_cols), 1, fp);
    
    // Read cell count
    int non_empty_count;
    fread(&non_empty_count, sizeof(non_empty_count), 1, fp);
    
    // Read cells
    for (int i = 0; i < non_empty_count; i++) {
        int r, c;
        uint16_t len;
        
        fread(&r, sizeof(r), 1, fp);
        fread(&c, sizeof(c), 1, fp);
        fread(&len, sizeof(len), 1, fp);
        
        if (r >= 0 && r < MAX_ROWS && c >= 0 && c < MAX_COLS && len < MAX_CELL_CONTENT) {
            char content[MAX_CELL_CONTENT];
            fread(content, len, 1, fp);
            content[len] = '\0';
            spreadsheet_set_cell(sheet, r, c, content);
        }
    }
    
    fclose(fp);
    spreadsheet_set_filename(sheet, filename);
    sheet->modified = false;
    spreadsheet_recalculate(sheet);
    return true;
}

bool spreadsheet_export_csv(Spreadsheet* sheet, const char* filename) {
    if (!sheet || !filename) return false;
    
    FILE* fp = fopen(filename, "w");
    if (!fp) return false;
    
    // Find the actual used range
    int max_row = 0, max_col = 0;
    for (int r = 0; r < sheet->num_rows; r++) {
        for (int c = 0; c < sheet->num_cols; c++) {
            Cell* cell = &sheet->cells[r][c];
            if (cell->content[0] != '\0') {
                if (r > max_row) max_row = r;
                if (c > max_col) max_col = c;
            }
        }
    }
    
    // Write CSV
    for (int r = 0; r <= max_row; r++) {
        for (int c = 0; c <= max_col; c++) {
            Cell* cell = &sheet->cells[r][c];
            if (cell && cell->content[0] != '\0') {
                // Escape quotes and wrap in quotes if contains comma or quote
                const char* content = cell->content;
                bool needs_quotes = (strchr(content, ',') != NULL || strchr(content, '"') != NULL || strchr(content, '\n') != NULL);
                
                if (needs_quotes) {
                    fputc('"', fp);
                    for (const char* p = content; *p; p++) {
                        if (*p == '"') {
                            fputc('"', fp);
                            fputc('"', fp);
                        } else {
                            fputc(*p, fp);
                        }
                    }
                    fputc('"', fp);
                } else {
                    fputs(content, fp);
                }
            }
            if (c < max_col) fputc(',', fp);
        }
        fputc('\n', fp);
    }
    
    fclose(fp);
    return true;
}

