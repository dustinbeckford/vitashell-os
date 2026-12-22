#ifndef VSHL_STORE_CATALOG_H
#define VSHL_STORE_CATALOG_H

#include <stddef.h>

#define VSHL_STORE_MAX_ITEMS 64
#define VSHL_STORE_ID_LEN 64
#define VSHL_STORE_TITLE_LEN 96
#define VSHL_STORE_DESC_LEN 192
#define VSHL_STORE_VERSION_LEN 32
#define VSHL_STORE_URL_LEN 512
#define VSHL_STORE_MAX_CATALOG_BYTES (4U * 1024U * 1024U)

typedef struct {
    char id[VSHL_STORE_ID_LEN];
    char title_id[16];
    char title[VSHL_STORE_TITLE_LEN];
    char description[VSHL_STORE_DESC_LEN];
    char version[VSHL_STORE_VERSION_LEN];
    char icon_url[VSHL_STORE_URL_LEN];
    char vpk_url[VSHL_STORE_URL_LEN];
} VshlStoreItem;

typedef struct {
    VshlStoreItem items[VSHL_STORE_MAX_ITEMS];
    size_t count;
    size_t skipped;
} VshlStoreCatalog;

/*
 * Parse the current PSVitaAlive compact V2 Homebrew catalog.
 * The input is borrowed and must remain valid only for this call.
 * Returns 0 for a valid top-level array (including an empty one), negative
 * for invalid/truncated JSON or resource-limit violations.
 */
int vshl_store_catalog_parse(const char *json, size_t length,
                             VshlStoreCatalog *out);

#endif
