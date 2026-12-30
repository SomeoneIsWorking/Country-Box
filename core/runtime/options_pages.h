// Country-Box: the pages of the menu inside the games' own Options screen (dkcr_options.c, dktf_options.c). A page is one plank
// there and holds up to OPTIONS_ROWS rows: settings (settings.c), or on the devices page the keyboard and the controllers
// with the player each plays for (pad_players.h, through input.h).
#pragma once
#include <stddef.h>

enum { OPTIONS_PAGES = 5, OPTIONS_ROWS = 4 };

const char *options_page_title(int page);
// How many rows the page has now.
int options_page_rows(int page);
// Changes when rows of the page came, went or changed by themselves.
unsigned options_page_version(int page);
// letters: what fits. A setting has a shorter name for a narrow label.
void options_row_label(int page, int i, size_t letters, char *out, size_t cap);
void options_row_value(int page, int i, size_t letters, char *out, size_t cap);
// One step of a row, dir -1 or +1: whether there is one, and taking it (in effect and saved at once; 0: not taken).
int options_row_can_step(int page, int i, int dir);
int options_row_step(int page, int i, int dir);
