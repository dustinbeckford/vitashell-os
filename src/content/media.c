#include "media.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>

static const char *media_directories[] = {
    "ux0:music/",
    "ux0:video/",
    "ux0:picture/"
};

static int extension_matches(const char *name, VshlMediaKind kind) {
    const char *dot = strrchr(name, '.');
    if (!dot || !dot[1]) return 0;

    char ext[8];
    size_t n = strlen(dot + 1);
    if (n >= sizeof(ext)) return 0;
    for (size_t i = 0; i <= n; ++i)
        ext[i] = (char)tolower((unsigned char)dot[1 + i]);

    if (kind == VSHL_MEDIA_MUSIC) {
        return strcmp(ext, "mp3") == 0 || strcmp(ext, "m4a") == 0 ||
               strcmp(ext, "aac") == 0 || strcmp(ext, "wav") == 0 ||
               strcmp(ext, "ogg") == 0 || strcmp(ext, "flac") == 0;
    }
    if (kind == VSHL_MEDIA_VIDEO) {
        return strcmp(ext, "mp4") == 0 || strcmp(ext, "m4v") == 0 ||
               strcmp(ext, "avi") == 0 || strcmp(ext, "mov") == 0 ||
               strcmp(ext, "mpg") == 0 || strcmp(ext, "mpeg") == 0;
    }
    return strcmp(ext, "jpg") == 0 || strcmp(ext, "jpeg") == 0 ||
           strcmp(ext, "png") == 0 || strcmp(ext, "bmp") == 0 ||
           strcmp(ext, "gif") == 0;
}

int vshl_media_scan(VshlMediaKind kind, VshlMediaFile *out, int capacity) {
    if (!out || capacity <= 0 || kind < VSHL_MEDIA_MUSIC ||
        kind > VSHL_MEDIA_PICTURES)
        return 0;

    SceUID dir = sceIoDopen(media_directories[kind]);
    if (dir < 0) return 0;

    int count = 0;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (count < capacity && sceIoDread(dir, &ent) > 0) {
        if (!SCE_S_ISREG(ent.d_stat.st_mode) ||
            !extension_matches(ent.d_name, kind))
            continue;

        VshlMediaFile item;
        memset(&item, 0, sizeof(item));
        strncpy(item.name, ent.d_name, sizeof(item.name) - 1);
        int written = snprintf(item.path, sizeof(item.path), "%s%s",
                               media_directories[kind], ent.d_name);
        if (written < 0 || written >= (int)sizeof(item.path))
            continue;
        out[count++] = item;
    }
    sceIoDclose(dir);
    return count;
}
