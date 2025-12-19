#include "spreadsheet.h"
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

static Spreadsheet* g_sheet = NULL;

void cleanup_handler(int sig) {
    (void)sig;
    if (g_sheet) {
        spreadsheet_free(g_sheet);
    }
    ui_cleanup();
    exit(0);
}

int main(void) {
    // Setup signal handlers
    signal(SIGINT, cleanup_handler);
    signal(SIGTERM, cleanup_handler);
    
    // Initialize spreadsheet
    g_sheet = spreadsheet_init();
    if (!g_sheet) {
        fprintf(stderr, "Failed to initialize spreadsheet\n");
        return 1;
    }
    
    // Initialize UI
    ui_init();
    
    // Main loop
    int running = 1;
    while (running) {
        ui_draw(g_sheet);
        running = ui_handle_input(g_sheet);
    }
    
    // Cleanup
    spreadsheet_free(g_sheet);
    ui_cleanup();
    
    return 0;
}

