/* Host-side tests for the Store catalog parser. No VitaSDK needed. */
#include "../src/store/catalog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static VshlStoreCatalog catalog;
static int failures;

static void check(const char *name, const char *json, int valid,
                  size_t count, size_t skipped) {
    int r = vshl_store_catalog_parse(json, strlen(json), &catalog);
    int ok = valid ? (r == 0 && catalog.count == count &&
                      catalog.skipped == skipped) : r < 0;
    printf("%s  %s (r=%d count=%zu skipped=%zu)\n", ok ? "PASS" : "FAIL",
           name, r, catalog.count, catalog.skipped);
    if (!ok) failures++;
}

static void check_true(const char *name, int ok) {
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}

int main(void) {
    check("empty array", "[]", 1, 0, 0);
    check("one record", "[{\"id\":\"a\",\"n\":\"A\"}]", 1, 1, 0);
    check("nested values and delimiters in strings",
          "[{\"id\":\"a\",\"n\":\"A,]}[{\",\"x\":[{\"y\":[1,2]}]},"
          "{\"id\":\"b\",\"n\":\"B\"}]", 1, 2, 0);
    check("duplicate id keeps first",
          "[{\"id\":\"a\",\"n\":\"A\"},{\"id\":\"a\",\"n\":\"B\"}]", 1, 1, 1);
    check_true("first duplicate retained",
               strcmp(catalog.items[0].title, "A") == 0);
    check("malformed record is skipped",
          "[{\"id\":\"a\" \"n\":1},{\"id\":\"b\",\"n\":\"B\"}]", 1, 1, 1);
    check("missing title is skipped", "[{\"id\":\"a\"}]", 1, 0, 1);
    check("escaped title is skipped", "[{\"id\":\"a\",\"n\":\"A\\\"\"}]", 1, 0, 1);
    check("trailing comma", "[{\"id\":\"a\",\"n\":\"A\"},]", 0, 0, 0);
    check("trailing garbage", "[{\"id\":\"a\",\"n\":\"A\"}]x", 0, 0, 0);
    check("not an array", "{\"id\":\"a\"}", 0, 0, 0);

    check("VPK link selected",
          "[{\"id\":\"a\",\"n\":\"A\",\"l\":["
          "{\"t\":\"Info\",\"n\":\"VPK\",\"u\":\"https://x/info\"},"
          "{\"t\":\"Download\",\"n\":\"VPK\",\"u\":\"ftp://x/no\"},"
          "{\"t\":\"Download\",\"n\":\"VPK\",\"u\":\"https://x/a.vpk\"}]}]",
          1, 1, 0);
    check_true("only the HTTPS download link is used",
               strcmp(catalog.items[0].vpk_url, "https://x/a.vpk") == 0);

    static char many[16384];
    size_t n = (size_t)sprintf(many, "[");
    for (int i = 0; i < 100; ++i)
        n += (size_t)sprintf(many + n, "%s{\"id\":\"i%d\",\"n\":\"N\"}",
                             i ? "," : "", i);
    sprintf(many + n, "]");
    check("100 records are capped", many, 1, VSHL_STORE_MAX_ITEMS, 0);

    /* Exact-size copies let AddressSanitizer catch reads past the end. */
    size_t full = strlen(many), accepted = 0;
    for (size_t cut = 1; cut < full; ++cut) {
        char *part = malloc(cut);
        if (!part) return 2;
        memcpy(part, many, cut);
        if (vshl_store_catalog_parse(part, cut, &catalog) == 0) accepted++;
        free(part);
    }
    check_true("every truncated feed is rejected", accepted == 0);

    size_t big = VSHL_STORE_MAX_CATALOG_BYTES + 1U;
    char *oversized = calloc(1, big);
    if (!oversized) return 2;
    check_true("oversized feed is rejected",
               vshl_store_catalog_parse(oversized, big, &catalog) < 0);
    free(oversized);

    printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
