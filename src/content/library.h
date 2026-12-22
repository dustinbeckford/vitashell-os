#ifndef VSHL_LIBRARY_H
#define VSHL_LIBRARY_H

#define VSHL_MAX_TITLES 64
#define VSHL_TITLE_ID_LEN 16
#define VSHL_TITLE_NAME_LEN 96

typedef struct {
    char title_id[VSHL_TITLE_ID_LEN];
    char title[VSHL_TITLE_NAME_LEN];
    char icon_path[192];
    char hero_path[192];
} VshlTitle;

/* Read-only scan of ux0:app. Returns the number of accepted titles. */
int vshl_library_scan(VshlTitle *out, int capacity);

/* Read-only filter driven by ux0:data/vitashell-os/homebrew.txt.
 * One installed title ID per line; blank lines and # comments are ignored. */
int vshl_homebrew_scan(VshlTitle *out, int capacity);

#endif
