// Country-Box: CB_OPTIONS_TOUR=<folder>, the check of the pages in the games' own Options screens. dkcr_options.c and
// dktf_options.c open each page through the functions a button press reaches, wait until the game says it is up and at
// rest, and save its picture; no button is pressed. The run ends after the last page.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

int options_tour(void);
// Called each frame while the page stands: 1 once <name>.png holds it.
int options_tour_shot(const char *name);
void options_tour_end(void);

// At a present: the path the frame goes to, or NULL; *end is set when the tour is over.
const char *options_tour_present(int *end);

#ifdef __cplusplus
}
#endif
