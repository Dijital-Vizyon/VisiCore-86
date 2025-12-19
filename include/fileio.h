#ifndef FILEIO_H
#define FILEIO_H

#include "spreadsheet.h"

// Save spreadsheet to file
bool spreadsheet_save(Spreadsheet* sheet, const char* filename);

// Load spreadsheet from file
bool spreadsheet_load(Spreadsheet* sheet, const char* filename);

// Export to CSV
bool spreadsheet_export_csv(Spreadsheet* sheet, const char* filename);

#endif // FILEIO_H

