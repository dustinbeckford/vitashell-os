#include "catalog.h"

#include <ctype.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define TOKEN_CAPACITY 32768
#define MAX_DEPTH 48

typedef enum { JT_OBJECT, JT_ARRAY, JT_STRING, JT_PRIMITIVE } JsonType;
typedef struct { uint32_t start, end, next; int32_t parent; uint8_t type; } JsonToken;
typedef struct {
    const char *src;
    size_t length, pos;
    int count;
} JsonParser;

/* Single-instance parser: keep the 512 KiB arena out of the Vita thread stack.
 * Calls must be serialized; this parser is intentionally non-reentrant. */
static JsonToken g_tokens[TOKEN_CAPACITY];

static void skip_ws(JsonParser *p) {
    while (p->pos < p->length &&
           (p->src[p->pos] == ' ' || p->src[p->pos] == '\n' ||
            p->src[p->pos] == '\r' || p->src[p->pos] == '\t')) p->pos++;
}
static int add_token(JsonParser *p, JsonType type, int parent, size_t start) {
    if (p->count >= TOKEN_CAPACITY) return -1;
    int i = p->count++;
    g_tokens[i].type = type; g_tokens[i].parent = parent;
    g_tokens[i].start = start; g_tokens[i].end = start;
    g_tokens[i].next = i + 1;
    return i;
}
static int valid_json_number(const char *s, size_t n) {
    size_t i = 0;
    if (i < n && s[i] == '-') i++;
    if (i >= n) return 0;
    if (s[i] == '0') {
        i++;
        if (i < n && isdigit((unsigned char)s[i])) return 0;
    } else {
        if (s[i] < '1' || s[i] > '9') return 0;
        while (i < n && isdigit((unsigned char)s[i])) i++;
    }
    if (i < n && s[i] == '.') {
        i++;
        size_t digits = i;
        while (i < n && isdigit((unsigned char)s[i])) i++;
        if (i == digits) return 0;
    }
    if (i < n && (s[i] == 'e' || s[i] == 'E')) {
        i++;
        if (i < n && (s[i] == '+' || s[i] == '-')) i++;
        size_t digits = i;
        while (i < n && isdigit((unsigned char)s[i])) i++;
        if (i == digits) return 0;
    }
    return i == n;
}
static int parse_value(JsonParser *p, int parent, int depth);
static int parse_string(JsonParser *p, int parent) {
    if (p->pos >= p->length || p->src[p->pos] != '"') return -1;
    size_t start = ++p->pos;
    int t = add_token(p, JT_STRING, parent, start);
    if (t < 0) return -1;
    while (p->pos < p->length) {
        unsigned char c = (unsigned char)p->src[p->pos++];
        if (c == '"') { g_tokens[t].end = p->pos - 1; return t; }
        if (c < 0x20) return -1;
        if (c == '\\') {
            if (p->pos >= p->length) return -1;
            char e = p->src[p->pos++];
            if (e == 'u') {
                for (int i = 0; i < 4; i++)
                    if (p->pos >= p->length ||
                        !isxdigit((unsigned char)p->src[p->pos++])) return -1;
            } else if (e != '"' && e != '\\' && e != '/' && e != 'b' &&
                       e != 'f' && e != 'n' && e != 'r' && e != 't') return -1;
        }
    }
    return -1;
}
static int parse_container(JsonParser *p, int parent, int depth,
                           char close, JsonType type) {
    if (depth > MAX_DEPTH) return -1;
    size_t start = p->pos++;
    int t = add_token(p, type, parent, start);
    if (t < 0) return -1;
    skip_ws(p);
    if (p->pos < p->length && p->src[p->pos] == close) {
        p->pos++; g_tokens[t].end = p->pos;
        g_tokens[t].next = p->count; return t;
    }
    while (p->pos < p->length) {
        if (type == JT_OBJECT) {
            if (parse_string(p, t) < 0) return -1;
            skip_ws(p);
            if (p->pos >= p->length || p->src[p->pos++] != ':') return -1;
            skip_ws(p);
        }
        if (parse_value(p, t, depth + 1) < 0) return -1;
        skip_ws(p);
        if (p->pos >= p->length) return -1;
        char c = p->src[p->pos++];
        if (c == close) {
            g_tokens[t].end = p->pos;
            g_tokens[t].next = p->count; return t;
        }
        if (c != ',') return -1;
        skip_ws(p);
    }
    return -1;
}
static int parse_value(JsonParser *p, int parent, int depth) {
    skip_ws(p);
    if (p->pos >= p->length) return -1;
    char c = p->src[p->pos];
    if (c == '"') return parse_string(p, parent);
    if (c == '{') return parse_container(p, parent, depth, '}', JT_OBJECT);
    if (c == '[') return parse_container(p, parent, depth, ']', JT_ARRAY);
    size_t start = p->pos;
    while (p->pos < p->length) {
        c = p->src[p->pos];
        if (c == ',' || c == ']' || c == '}' || c == ' ' ||
            c == '\n' || c == '\r' || c == '\t') break;
        p->pos++;
    }
    if (p->pos == start) return -1;
    size_t n = p->pos - start;
    int literal = (n == 4 && memcmp(p->src + start, "true", 4) == 0) ||
                  (n == 5 && memcmp(p->src + start, "false", 5) == 0) ||
                  (n == 4 && memcmp(p->src + start, "null", 4) == 0);
    if (!literal && !valid_json_number(p->src + start, n)) return -1;
    int t = add_token(p, JT_PRIMITIVE, parent, start);
    if (t < 0) return -1;
    g_tokens[t].end = p->pos; return t;
}
static int token_eq(const JsonParser *p, int t, const char *s) {
    if (t < 0 || g_tokens[t].type != JT_STRING) return 0;
    size_t n = strlen(s);
    return g_tokens[t].end - g_tokens[t].start == n &&
           memcmp(p->src + g_tokens[t].start, s, n) == 0;
}
static int object_get(const JsonParser *p, int obj, const char *key) {
    if (obj < 0 || g_tokens[obj].type != JT_OBJECT) return -1;
    int i = obj + 1;
    while (i < g_tokens[obj].next) {
        int value = i + 1;
        if (value >= g_tokens[obj].next) return -1;
        if (token_eq(p, i, key)) return value;
        i = g_tokens[value].next;
    }
    return -1;
}
static int copy_string(const JsonParser *p, int t, char *dst, size_t cap) {
    if (t < 0 || g_tokens[t].type != JT_STRING || cap == 0) return 0;
    size_t n = g_tokens[t].end - g_tokens[t].start;
    if (n >= cap) return 0;
    const char *s = p->src + g_tokens[t].start;
    for (size_t i = 0; i < n; i++) if (s[i] == '\\') return 0;
    memcpy(dst, s, n); dst[n] = '\0'; return 1;
}
static int valid_web_url(const char *s) {
    return strncmp(s, "https://", 8) == 0 || strncmp(s, "http://", 7) == 0;
}
static int parse_item(const JsonParser *p, int obj, VshlStoreItem *item) {
    memset(item, 0, sizeof(*item));
    if (!copy_string(p, object_get(p, obj, "id"), item->id, sizeof(item->id)) ||
        !copy_string(p, object_get(p, obj, "n"), item->title, sizeof(item->title)) ||
        item->id[0] == '\0' || item->title[0] == '\0') return 0;
    copy_string(p, object_get(p, obj, "tid"), item->title_id, sizeof(item->title_id));
    copy_string(p, object_get(p, obj, "d"), item->description, sizeof(item->description));
    copy_string(p, object_get(p, obj, "v"), item->version, sizeof(item->version));
    if (copy_string(p, object_get(p, obj, "ic"), item->icon_url, sizeof(item->icon_url)) &&
        !valid_web_url(item->icon_url)) item->icon_url[0] = '\0';
    int links = object_get(p, obj, "l");
    if (links >= 0 && g_tokens[links].type == JT_ARRAY) {
        for (int i = links + 1; i < g_tokens[links].next; i = g_tokens[i].next) {
            if (g_tokens[i].type != JT_OBJECT) continue;
            if (!token_eq(p, object_get(p, i, "t"), "Download") ||
                !token_eq(p, object_get(p, i, "n"), "VPK")) continue;
            if (copy_string(p, object_get(p, i, "u"), item->vpk_url,
                            sizeof(item->vpk_url)) && valid_web_url(item->vpk_url)) break;
            item->vpk_url[0] = '\0';
        }
    }
    return 1;
}
static int parse_record(const char *json, size_t length,
                        VshlStoreItem *item) {
    JsonParser p;
    memset(&p, 0, sizeof(p));
    p.src = json;
    p.length = length;
    skip_ws(&p);
    int root = parse_value(&p, -1, 0);
    if (root < 0 || g_tokens[root].type != JT_OBJECT) return -1;
    skip_ws(&p);
    if (p.pos != p.length) return -1;
    return parse_item(&p, root, item) ? 0 : -1;
}

static void skip_space(const char *json, size_t length, size_t *pos) {
    while (*pos < length && (json[*pos] == ' ' || json[*pos] == '\n' ||
           json[*pos] == '\r' || json[*pos] == '\t')) (*pos)++;
}
/*
 * Stream the top-level array one object at a time. The live Homebrew feed is
 * about 3 MiB and exceeds the old whole-document 32K-token arena. Parsing
 * each record independently keeps peak token use proportional to one record.
 */
int vshl_store_catalog_parse(const char *json, size_t length,
                             VshlStoreCatalog *out) {
    if (!json || !out || length == 0 ||
        length > VSHL_STORE_MAX_CATALOG_BYTES) return -1;
    memset(out, 0, sizeof(*out));

    size_t pos = 0;
    skip_space(json, length, &pos);
    if (pos >= length || json[pos++] != '[') return -2;

    for (;;) {
        skip_space(json, length, &pos);
        if (pos >= length) return -2;
        if (json[pos] == ']') {
            pos++;
            skip_space(json, length, &pos);
            return pos == length ? 0 : -2;
        }

        size_t begin = pos;
        int braces = 0;
        int brackets = 0;
        int in_string = 0;
        int escaped = 0;
        for (; pos < length; ++pos) {
            char ch = json[pos];
            if (in_string) {
                if (escaped) escaped = 0;
                else if (ch == '\\') escaped = 1;
                else if (ch == '"') in_string = 0;
                continue;
            }
            if (ch == '"') { in_string = 1; continue; }
            if (ch == '{') braces++;
            else if (ch == '}') {
                if (braces == 0) return -2;
                braces--;
            } else if (ch == '[') brackets++;
            else if (ch == ']') {
                if (brackets > 0) brackets--;
                else if (braces == 0) break;
            } else if (ch == ',' && braces == 0 && brackets == 0) {
                break;
            }
        }
        if (pos >= length || in_string || braces != 0 || brackets != 0)
            return -2;

        size_t end = pos;
        while (begin < end && (json[begin] == ' ' || json[begin] == '\n' ||
               json[begin] == '\r' || json[begin] == '\t')) begin++;
        while (end > begin && (json[end - 1] == ' ' || json[end - 1] == '\n' ||
               json[end - 1] == '\r' || json[end - 1] == '\t')) end--;

        if (begin < end && json[begin] == '{') {
            VshlStoreItem item;
            if (parse_record(json + begin, end - begin, &item) == 0) {
                int duplicate = 0;
                for (size_t i = 0; i < out->count; ++i) {
                    if (strcmp(out->items[i].id, item.id) == 0) {
                        duplicate = 1;
                        break;
                    }
                }
                if (duplicate) out->skipped++;
                else if (out->count < VSHL_STORE_MAX_ITEMS)
                    out->items[out->count++] = item;
            } else {
                out->skipped++;
            }
        } else {
            out->skipped++;
        }

        if (json[pos] == ',') {
            pos++;
            size_t lookahead = pos;
            skip_space(json, length, &lookahead);
            if (lookahead >= length || json[lookahead] == ']') return -2;
        } else if (json[pos] == ']') {
            pos++;
            skip_space(json, length, &pos);
            return pos == length ? 0 : -2;
        } else {
            return -2;
        }
    }
}
