#ifndef FORMULA_H
#define FORMULA_H

#include <stdbool.h>
#include "spreadsheet.h"

// Evaluate formula expression
double formula_evaluate(const char* formula, Spreadsheet* sheet);

// Check if string is a formula (starts with '=')
bool is_formula(const char* content);

// Parse and evaluate formula
double parse_formula(const char* formula, Spreadsheet* sheet);

// Formula functions
double formula_sum(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col);
double formula_avg(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col);
double formula_min(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col);
double formula_max(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col);
double formula_count(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col);

#endif // FORMULA_H

