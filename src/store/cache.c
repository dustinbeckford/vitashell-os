#include "cache.h"

#include <stdlib.h>
#include <string.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>

#define STORE_CACHE_PATH "ux0:data/vitashell-os/catalog.json"
#define STORE_BACKUP_PATH "ux0:data/vitashell-os/catalog.json.previous"

int vshl_store_catalog_load_cache(VshlStoreCatalog *out) {
    if (!out) return -1;
    memset(out, 0, sizeof(*out));

    SceIoStat st;
    memset(&st, 0, sizeof(st));
    if (sceIoGetstat(STORE_CACHE_PATH, &st) < 0) {
        /* A save interrupted between its two renames leaves only the backup. */
        if (sceIoRename(STORE_BACKUP_PATH, STORE_CACHE_PATH) < 0 ||
            sceIoGetstat(STORE_CACHE_PATH, &st) < 0) return -2;
    }
    if (st.st_size <= 0 || (unsigned long long)st.st_size >
        VSHL_STORE_MAX_CATALOG_BYTES) return -3;

    size_t length = (size_t)st.st_size;
    char *json = (char *)malloc(length + 1);
    if (!json) return -4;

    SceUID fd = sceIoOpen(STORE_CACHE_PATH, SCE_O_RDONLY, 0);
    if (fd < 0) {
        free(json);
        return -5;
    }

    size_t offset = 0;
    while (offset < length) {
        int n = sceIoRead(fd, json + offset, (unsigned int)(length - offset));
        if (n <= 0) break;
        offset += (size_t)n;
    }
    sceIoClose(fd);

    if (offset != length) {
        free(json);
        return -6;
    }
    json[length] = '\0';

    int result = vshl_store_catalog_parse(json, length, out);
    free(json);
    return result;
}
