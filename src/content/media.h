#ifndef VSHL_MEDIA_H
#define VSHL_MEDIA_H

#define VSHL_MEDIA_MAX_FILES 64
#define VSHL_MEDIA_NAME_LEN 96
#define VSHL_MEDIA_PATH_LEN 192

typedef enum {
    VSHL_MEDIA_MUSIC = 0,
    VSHL_MEDIA_VIDEO = 1,
    VSHL_MEDIA_PICTURES = 2
} VshlMediaKind;

typedef struct {
    char name[VSHL_MEDIA_NAME_LEN];
    char path[VSHL_MEDIA_PATH_LEN];
} VshlMediaFile;

/* Read-only, non-recursive scan of the selected ux0 media folder. */
int vshl_media_scan(VshlMediaKind kind, VshlMediaFile *out, int capacity);

#endif
