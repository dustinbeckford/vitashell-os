#ifndef VSHL_LIBRARY_H
#define VSHL_LIBRARY_H

#define VSHL_MAX_TITLES 64
#define VSHL_TITLE_ID_LEN 16
#define VSHL_TITLE_NAME_LEN 96

typedef struct {
    char title_id[VSHL_TITLE_ID_LEN];
    char title[VSHL_TITLE_NAME_LEN];
    char icon_path[128];
} VshlTitle;

/* Read-only scan of ux0:app. Returns the number of accepted titles. */
int vshl_library_scan(VshlTitle *out, int capacity);

#endif
