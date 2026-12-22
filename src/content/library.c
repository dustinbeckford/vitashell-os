#include "library.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>

#define SFO_MAX_BYTES (64 * 1024)
#define SFO_HEADER_BYTES 20
#define SFO_INDEX_BYTES 16

static unsigned int read_u16(const unsigned char *p) {
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static unsigned int read_u32(const unsigned char *p) {
    return (unsigned int)p[0] |
           ((unsigned int)p[1] << 8) |
           ((unsigned int)p[2] << 16) |
           ((unsigned int)p[3] << 24);
}

static int copy_sfo_string(const unsigned char *data, unsigned int size,
                           const char *wanted_key, char *out, unsigned int out_size) {
    if (size < SFO_HEADER_BYTES || read_u32(data) != 0x46535000)
        return 0;

    unsigned int key_offset = read_u32(data + 8);
    unsigned int value_offset = read_u32(data + 12);
    unsigned int count = read_u32(data + 16);

    if (key_offset > size || value_offset > size || out_size == 0 ||
        count > (size - SFO_HEADER_BYTES) / SFO_INDEX_BYTES)
        return 0;

    for (unsigned int i = 0; i < count; ++i) {
        unsigned int entry = SFO_HEADER_BYTES + i * SFO_INDEX_BYTES;
        unsigned int key_rel = read_u16(data + entry);
        unsigned int format = read_u16(data + entry + 2);
        unsigned int value_len = read_u32(data + entry + 4);
        unsigned int value_rel = read_u32(data + entry + 12);
        uint64_t key_pos_wide = (uint64_t)key_offset + key_rel;
        uint64_t value_pos_wide = (uint64_t)value_offset + value_rel;

        if (key_pos_wide >= size || value_pos_wide > size)
            continue;
        unsigned int key_pos = (unsigned int)key_pos_wide;
        unsigned int value_pos = (unsigned int)value_pos_wide;
        if (value_len > size - value_pos)
            continue;

        const char *key = (const char *)(data + key_pos);
        unsigned int key_limit = size - key_pos;
        unsigned int key_len = 0;
        while (key_len < key_limit && key[key_len] != '\0') key_len++;

        if (key_len != strlen(wanted_key) ||
            memcmp(key, wanted_key, key_len) != 0 || format != 0x0204)
            continue;

        unsigned int n = value_len;
        if (n >= out_size) n = out_size - 1;
        while (n > 0 && data[value_pos + n - 1] == '\0') n--;
        memcpy(out, data + value_pos, n);
        out[n] = '\0';
        return n > 0;
    }
    return 0;
}

static int read_title_name(const char *path, char *out, unsigned int out_size) {
    static unsigned char sfo[SFO_MAX_BYTES];
    SceIoStat st;
    if (sceIoGetstat(path, &st) < 0 || st.st_size <= 0 ||
        st.st_size > SFO_MAX_BYTES)
        return 0;

    SceUID fd = sceIoOpen(path, SCE_O_RDONLY, 0);
    if (fd < 0) return 0;

    int got = (int)sceIoRead(fd, sfo, (SceSize)st.st_size);
    sceIoClose(fd);
    if (got != st.st_size) return 0;

    return copy_sfo_string(sfo, (unsigned int)got, "TITLE", out, out_size);
}

static int find_existing_art(const char *title_id, const char *const *formats,
                             unsigned int format_count, char *out, unsigned int out_size) {
    if (!out || out_size == 0) return 0;
    out[0] = '\0';
    for (unsigned int i = 0; i < format_count; ++i) {
        char candidate[192];
        int n = snprintf(candidate, sizeof(candidate), formats[i], title_id);
        if (n < 0 || n >= (int)sizeof(candidate)) continue;
        SceIoStat st;
        if (sceIoGetstat(candidate, &st) == 0 && SCE_S_ISREG(st.st_mode)) {
            strncpy(out, candidate, out_size - 1);
            out[out_size - 1] = '\0';
            return 1;
        }
    }
    return 0;
}

static void find_icon_path(const char *title_id, char *out, unsigned int out_size) {
    static const char *formats[] = {
        "ux0:app/%s/sce_sys/icon0.png",
        "ux0:appmeta/%s/icon0.png",
        "ux0:appmeta/%s/sce_sys/icon0.png"
    };
    find_existing_art(title_id, formats, sizeof(formats) / sizeof(formats[0]), out, out_size);
}

static void find_hero_path(const char *title_id, char *out, unsigned int out_size) {
    static const char *formats[] = {
        "ux0:appmeta/%s/livearea/contents/bg0.png",
        "ux0:appmeta/%s/sce_sys/livearea/contents/bg0.png",
        "ux0:app/%s/sce_sys/livearea/contents/bg0.png",
        "ux0:appmeta/%s/pic0.png",
        "ux0:app/%s/sce_sys/pic0.png"
    };
    find_existing_art(title_id, formats, sizeof(formats) / sizeof(formats[0]), out, out_size);
}
static int valid_title_id(const char *name) {
    size_t n = strlen(name);
    if (n < 9 || n >= VSHL_TITLE_ID_LEN) return 0;
    for (size_t i = 0; i < n; ++i) {
        char c = name[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')))
            return 0;
    }
    return 1;
}

int vshl_library_scan(VshlTitle *out, int capacity) {
    if (!out || capacity <= 0) return 0;

    SceUID dir = sceIoDopen("ux0:app/");
    if (dir < 0) return 0;

    int count = 0;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));

    while (count < capacity && sceIoDread(dir, &ent) > 0) {
        if (!SCE_S_ISDIR(ent.d_stat.st_mode) ||
            !valid_title_id(ent.d_name))
            continue;

        char sfo_path[128];
        int written = snprintf(sfo_path, sizeof(sfo_path),
                               "ux0:app/%s/sce_sys/param.sfo", ent.d_name);
        if (written < 0 || written >= (int)sizeof(sfo_path))
            continue;

        VshlTitle candidate;
        memset(&candidate, 0, sizeof(candidate));
        strncpy(candidate.title_id, ent.d_name,
                sizeof(candidate.title_id) - 1);

        if (!read_title_name(sfo_path, candidate.title,
                             sizeof(candidate.title)))
            strncpy(candidate.title, candidate.title_id,
                    sizeof(candidate.title) - 1);
        find_icon_path(candidate.title_id, candidate.icon_path,
                       sizeof(candidate.icon_path));
        find_hero_path(candidate.title_id, candidate.hero_path,
                       sizeof(candidate.hero_path));

        out[count++] = candidate;
    }

    sceIoDclose(dir);
    return count;
}


int vshl_homebrew_scan(VshlTitle *out, int capacity) {
    static VshlTitle installed[VSHL_MAX_TITLES];
    static char config[4096];
    const char *config_path = "ux0:data/vitashell-os/homebrew.txt";
    if (!out || capacity <= 0) return 0;

    int installed_count = vshl_library_scan(installed, VSHL_MAX_TITLES);
    if (installed_count <= 0) return 0;

    SceUID fd = sceIoOpen(config_path, SCE_O_RDONLY, 0);
    if (fd < 0) return 0;
    int bytes = (int)sceIoRead(fd, config, sizeof(config) - 1);
    sceIoClose(fd);
    if (bytes <= 0) return 0;
    config[bytes] = '\0';

    int count = 0;
    char *line = config;
    while (*line && count < capacity) {
        char *end = line;
        while (*end && *end != '\n' && *end != '\r') end++;
        char saved = *end;
        *end = '\0';

        while (*line == ' ' || *line == '\t') line++;
        size_t length = strlen(line);
        while (length > 0 &&
               (line[length - 1] == ' ' || line[length - 1] == '\t'))
            line[--length] = '\0';

        if (length > 0 && line[0] != '#' && valid_title_id(line)) {
            for (int i = 0; i < installed_count && count < capacity; ++i) {
                if (strcmp(installed[i].title_id, line) != 0) continue;
                int duplicate = 0;
                for (int j = 0; j < count; ++j) {
                    if (strcmp(out[j].title_id, line) == 0) {
                        duplicate = 1;
                        break;
                    }
                }
                if (!duplicate) out[count++] = installed[i];
                break;
            }
        }

        if (!saved) break;
        *end = saved;
        line = end + 1;
        if (saved == '\r' && *line == '\n') line++;
    }
    return count;
}
