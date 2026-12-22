#ifndef VSHL_STORE_CACHE_H
#define VSHL_STORE_CACHE_H

#include "catalog.h"

/* Load and validate the last-known-good Homebrew catalog cache.
 * Returns 0 on success; negative values distinguish missing/invalid/I/O. */
int vshl_store_catalog_load_cache(VshlStoreCatalog *out);

#endif
