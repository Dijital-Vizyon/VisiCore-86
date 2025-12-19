#include "formula.h"
#include "spreadsheet.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>

static const char* parse_pos = NULL;

static double parse_expression(Spreadsheet* sheet);
static double parse_term(Spreadsheet* sheet);
static double parse_factor(Spreadsheet* sheet);
static void skip_whitespace(void);

bool is_formula(const char* content) {
    return content && content[0] == '=';
}

void skip_whitespace(void) {
    while (*parse_pos == ' ' || *parse_pos == '\t') {
        parse_pos++;
    }
}

double parse_factor(Spreadsheet* sheet) {
    skip_whitespace();
    
    if (*parse_pos == '\0') return 0.0;
    
    // Handle parentheses
    if (*parse_pos == '(') {
        parse_pos++;
        double result = parse_expression(sheet);
        skip_whitespace();
        if (*parse_pos == ')') {
            parse_pos++;
        }
        return result;
    }
    
    // Handle unary minus
    if (*parse_pos == '-') {
        parse_pos++;
        return -parse_factor(sheet);
    }
    
    // Handle unary plus
    if (*parse_pos == '+') {
        parse_pos++;
        return parse_factor(sheet);
    }
    
    // Parse number
    if (isdigit(*parse_pos) || *parse_pos == '.') {
        char* endptr;
        double value = strtod(parse_pos, &endptr);
        parse_pos = endptr;
        return value;
    }
    
    // Parse cell reference (e.g., A1, B2)
    if (isalpha(*parse_pos)) {
        char ref[16];
        int i = 0;
        
        // Get column letters
        while (isalpha(*parse_pos) && i < 15) {
            ref[i++] = *parse_pos++;
        }
        
        // Get row number
        while (isdigit(*parse_pos) && i < 15) {
            ref[i++] = *parse_pos++;
        }
        ref[i] = '\0';
        
        int row, col;
        if (parse_cell_ref(ref, &row, &col)) {
            Cell* cell = spreadsheet_get_cell(sheet, row, col);
            if (cell) {
                // If it's a formula, evaluate it
                if (cell->is_formula && !cell->is_dirty) {
                    return cell->numeric_value;
                } else if (!cell->is_formula) {
                    return cell->numeric_value;
                }
            }
        }
        return 0.0;
    }
    
    return 0.0;
}

double parse_term(Spreadsheet* sheet) {
    double result = parse_factor(sheet);
    skip_whitespace();
    
    while (*parse_pos == '*' || *parse_pos == '/') {
        char op = *parse_pos++;
        skip_whitespace();
        double right = parse_factor(sheet);
        
        if (op == '*') {
            result *= right;
        } else if (op == '/') {
            if (right != 0.0) {
                result /= right;
            } else {
                result = 0.0; // Division by zero
            }
        }
        skip_whitespace();
    }
    
    return result;
}

double parse_expression(Spreadsheet* sheet) {
    double result = parse_term(sheet);
    skip_whitespace();
    
    while (*parse_pos == '+' || *parse_pos == '-') {
        char op = *parse_pos++;
        skip_whitespace();
        double right = parse_term(sheet);
        
        if (op == '+') {
            result += right;
        } else if (op == '-') {
            result -= right;
        }
        skip_whitespace();
    }
    
    return result;
}

double parse_formula(const char* formula, Spreadsheet* sheet) {
    if (!formula || !sheet) return 0.0;
    
    // Skip the '=' sign
    if (*formula == '=') {
        parse_pos = formula + 1;
    } else {
        parse_pos = formula;
    }
    
    return parse_expression(sheet);
}

double formula_evaluate(const char* formula, Spreadsheet* sheet) {
    if (!formula || !sheet) return 0.0;
    
    if (!is_formula(formula)) {
        return 0.0;
    }
    
    // Skip '='
    const char* expr = formula + 1;
    skip_whitespace();
    
    // Check for function calls (SUM, AVG, MIN, MAX, COUNT)
    if (strncasecmp(expr, "SUM(", 4) == 0) {
        parse_pos = expr + 4;
        skip_whitespace();
        char range[64];
        int i = 0;
        while (*parse_pos != ')' && *parse_pos != '\0' && i < (int)sizeof(range) - 1) {
            range[i++] = *parse_pos++;
        }
        range[i] = '\0';
        if (*parse_pos == ')') parse_pos++;
        
        int start_row, start_col, end_row, end_col;
        if (parse_cell_range(range, &start_row, &start_col, &end_row, &end_col)) {
            return formula_sum(sheet, start_row, start_col, end_row, end_col);
        }
        return 0.0;
    } else if (strncasecmp(expr, "AVG(", 4) == 0) {
        parse_pos = expr + 4;
        skip_whitespace();
        char range[64];
        int i = 0;
        while (*parse_pos != ')' && *parse_pos != '\0' && i < (int)sizeof(range) - 1) {
            range[i++] = *parse_pos++;
        }
        range[i] = '\0';
        if (*parse_pos == ')') parse_pos++;
        
        int start_row, start_col, end_row, end_col;
        if (parse_cell_range(range, &start_row, &start_col, &end_row, &end_col)) {
            return formula_avg(sheet, start_row, start_col, end_row, end_col);
        }
        return 0.0;
    } else if (strncasecmp(expr, "MIN(", 4) == 0) {
        parse_pos = expr + 4;
        skip_whitespace();
        char range[64];
        int i = 0;
        while (*parse_pos != ')' && *parse_pos != '\0' && i < (int)sizeof(range) - 1) {
            range[i++] = *parse_pos++;
        }
        range[i] = '\0';
        if (*parse_pos == ')') parse_pos++;
        
        int start_row, start_col, end_row, end_col;
        if (parse_cell_range(range, &start_row, &start_col, &end_row, &end_col)) {
            return formula_min(sheet, start_row, start_col, end_row, end_col);
        }
        return 0.0;
    } else if (strncasecmp(expr, "MAX(", 4) == 0) {
        parse_pos = expr + 4;
        skip_whitespace();
        char range[64];
        int i = 0;
        while (*parse_pos != ')' && *parse_pos != '\0' && i < (int)sizeof(range) - 1) {
            range[i++] = *parse_pos++;
        }
        range[i] = '\0';
        if (*parse_pos == ')') parse_pos++;
        
        int start_row, start_col, end_row, end_col;
        if (parse_cell_range(range, &start_row, &start_col, &end_row, &end_col)) {
            return formula_max(sheet, start_row, start_col, end_row, end_col);
        }
        return 0.0;
    } else if (strncasecmp(expr, "COUNT(", 6) == 0) {
        parse_pos = expr + 6;
        skip_whitespace();
        char range[64];
        int i = 0;
        while (*parse_pos != ')' && *parse_pos != '\0' && i < (int)sizeof(range) - 1) {
            range[i++] = *parse_pos++;
        }
        range[i] = '\0';
        if (*parse_pos == ')') parse_pos++;
        
        int start_row, start_col, end_row, end_col;
        if (parse_cell_range(range, &start_row, &start_col, &end_row, &end_col)) {
            return formula_count(sheet, start_row, start_col, end_row, end_col);
        }
        return 0.0;
    }
    
    // Regular expression parsing
    parse_pos = expr;
    return parse_expression(sheet);
}

double formula_sum(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col) {
    if (!sheet) return 0.0;
    
    double sum = 0.0;
    for (int r = start_row; r <= end_row; r++) {
        for (int c = start_col; c <= end_col; c++) {
            Cell* cell = spreadsheet_get_cell(sheet, r, c);
            if (cell) {
                if (cell->is_formula) {
                    sum += cell->numeric_value;
                } else {
                    sum += cell->numeric_value;
                }
            }
        }
    }
    return sum;
}

double formula_avg(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col) {
    double sum = formula_sum(sheet, start_row, start_col, end_row, end_col);
    double count = formula_count(sheet, start_row, start_col, end_row, end_col);
    if (count > 0) {
        return sum / count;
    }
    return 0.0;
}

double formula_min(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col) {
    if (!sheet) return 0.0;
    
    double min_val = INFINITY;
    bool found = false;
    
    for (int r = start_row; r <= end_row; r++) {
        for (int c = start_col; c <= end_col; c++) {
            Cell* cell = spreadsheet_get_cell(sheet, r, c);
            if (cell && cell->content[0] != '\0') {
                double val = cell->numeric_value;
                if (!found || val < min_val) {
                    min_val = val;
                    found = true;
                }
            }
        }
    }
    
    return found ? min_val : 0.0;
}

double formula_max(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col) {
    if (!sheet) return 0.0;
    
    double max_val = -INFINITY;
    bool found = false;
    
    for (int r = start_row; r <= end_row; r++) {
        for (int c = start_col; c <= end_col; c++) {
            Cell* cell = spreadsheet_get_cell(sheet, r, c);
            if (cell && cell->content[0] != '\0') {
                double val = cell->numeric_value;
                if (!found || val > max_val) {
                    max_val = val;
                    found = true;
                }
            }
        }
    }
    
    return found ? max_val : 0.0;
}

double formula_count(Spreadsheet* sheet, int start_row, int start_col, int end_row, int end_col) {
    if (!sheet) return 0.0;
    
    int count = 0;
    for (int r = start_row; r <= end_row; r++) {
        for (int c = start_col; c <= end_col; c++) {
            Cell* cell = spreadsheet_get_cell(sheet, r, c);
            if (cell && cell->content[0] != '\0') {
                count++;
            }
        }
    }
    return (double)count;
}

