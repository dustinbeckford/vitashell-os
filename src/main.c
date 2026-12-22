#include <stdio.h>
#include <string.h>
#include <psp2/ctrl.h>
#include <psp2/appmgr.h>
#include <psp2/power.h>
#include <psp2/rtc.h>
#include <psp2/touch.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/io/dirent.h>
#include <psp2/kernel/processmgr.h>
#include <vita2d.h>
#include "content/library.h"
#include "content/media.h"
#include "store/cache.h"
#include "store/network.h"

#define SCREEN_W 960
#define SCREEN_H 544
#define CARD_W 132
#define CARD_H 108
#define CARD_GAP 12
#define CARD_Y 382
#define CARD_X 48
#define CARD_COUNT 6
#define TITLE_CAPACITY VSHL_MAX_TITLES

typedef struct {
    const char *name;
    const char *description;
    unsigned int background;
    unsigned int upper;
    unsigned int panel;
    unsigned int accent;
    unsigned int accent_soft;
    unsigned int card;
} ThemePreset;

static const ThemePreset theme_presets[] = {
    { "MIDNIGHT BLUE", "PlayStation blue with electric-blue highlights.", 0xFF08050A, 0xFF120B08, 0xFF20150E, 0xFFFFD05A, 0xFF80552B, 0xFF332014 },
    { "OLED CYAN", "Deep black with crisp cyan accents.", 0xFF080B08, 0xFF101A0D, 0xFF182D12, 0xFFFFD65A, 0xFF806B2D, 0xFF263C20 },
    { "NEON VIOLET", "Dark graphite with electric violet accents.", 0xFF10070C, 0xFF1C0D19, 0xFF32162A, 0xFFFF79D8, 0xFF783B6B, 0xFF47233F }
};
#define THEME_COUNT ((int)(sizeof(theme_presets) / sizeof(theme_presets[0])))
static int active_theme;
static int theme_selected;

static void load_theme_preference(void) {
    SceUID fd = sceIoOpen("ux0:data/vitashell-os/theme.cfg", SCE_O_RDONLY, 0);
    if (fd < 0) return;
    int value = -1;
    int bytes = (int)sceIoRead(fd, &value, sizeof(value));
    sceIoClose(fd);
    if (bytes == (int)sizeof(value) && value >= 0 && value < THEME_COUNT) {
        active_theme = value;
        theme_selected = value;
    }
}

static void save_theme_preference(void) {
    sceIoMkdir("ux0:data/vitashell-os", 0777);
    SceUID fd = sceIoOpen("ux0:data/vitashell-os/theme.cfg",
                          SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (fd < 0) return;
    sceIoWrite(fd, &active_theme, sizeof(active_theme));
    sceIoClose(fd);
}

typedef struct {
    const char *title;
    const char *title_id;
    unsigned int color;
    vita2d_texture *icon;
} GameCard;

static GameCard games[TITLE_CAPACITY];
static VshlTitle installed_titles[TITLE_CAPACITY];
static VshlTitle homebrew_titles[TITLE_CAPACITY];
static int game_count;
static int homebrew_count;
static int homebrew_selected;
static VshlMediaFile media_files[VSHL_MEDIA_MAX_FILES];
static int media_count;
static int media_kind;
static int media_selected;
static int media_detail;
static vita2d_texture *featured_art;
static int featured_art_index = -1;
static int featured_slide_offset;
static const unsigned int card_colors[CARD_COUNT] = {
    0xFF315FCB, 0xFF6B4B39, 0xFF263F62,
    0xFF357D79, 0xFF9B343A, 0xFF4C5472
};
static const char *nav_items[] = {
    "GAMES", "STORE", "FRIENDS", "MEDIA", "ACCOUNT", "SYSTEM"
};
static int selected;
static int active_category;
static int quick_open;
static int settings_open;
static int settings_selected;
static int settings_detail;
static int display_show_art = 1;
static int launch_error;
static unsigned int previous_buttons;
static int touch_was_down;
static vita2d_pgf *font;

static unsigned int rgba(unsigned int r, unsigned int g,
                         unsigned int b, unsigned int a) {
    return (a << 24) | (b << 16) | (g << 8) | r;
}

static void draw_text(float x, float y, float scale,
                      unsigned int color, const char *text) {
    vita2d_pgf_draw_text(font, x, y, color, scale, text);
}

static void draw_icon_contained(vita2d_texture *texture,
                                float x, float y, float max_w, float max_h) {
    if (!texture) return;
    float tw = (float)vita2d_texture_get_width(texture);
    float th = (float)vita2d_texture_get_height(texture);
    if (tw <= 0.0f || th <= 0.0f) return;
    float sx = max_w / tw;
    float sy = max_h / th;
    float scale = sx < sy ? sx : sy;
    float w = tw * scale;
    float h = th * scale;
    vita2d_draw_texture_scale(texture,
        x + (max_w - w) * 0.5f, y + (max_h - h) * 0.5f,
        scale, scale);
}

static vita2d_texture *find_title_icon(const char *title_id) {
    if (!title_id) return NULL;
    for (int i = 0; i < game_count; ++i) {
        if (strcmp(games[i].title_id, title_id) == 0)
            return games[i].icon;
    }
    return NULL;
}

static void draw_background(void) {
    vita2d_clear_screen();
    vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, theme_presets[active_theme].background);
    vita2d_draw_rectangle(0, 0, SCREEN_W, 344, theme_presets[active_theme].upper);

    /* Low-contrast light architecture keeps the OLED background cinematic. */
    for (int i = 0; i < 16; ++i) {
        int x = 360 + i * 38;
        vita2d_draw_rectangle(x, 108, 1, 230, rgba(42, 112, 224, 15));
    }
    for (int i = 0; i < 7; ++i) {
        int y = 126 + i * 30;
        vita2d_draw_rectangle(380, y, 540, 1, rgba(64, 132, 238, 13));
    }
    vita2d_draw_rectangle(0, 344, SCREEN_W, 2, rgba(45, 112, 221, 80));
    vita2d_draw_rectangle(0, 345, SCREEN_W, 1, rgba(100, 155, 235, 18));
}

static void draw_header(void) {
    SceDateTime dt = {0};
    sceRtcGetCurrentClockLocalTime(&dt);
    char clock_text[16];
    snprintf(clock_text, sizeof(clock_text), "%02d:%02d", dt.hour, dt.minute);
    int battery = scePowerGetBatteryLifePercent();
    if (battery < 0) battery = 0;
    char battery_text[16];
    snprintf(battery_text, sizeof(battery_text), "%d%%", battery);

    draw_text(48, 38, 0.82f, rgba(239, 245, 255, 255), "VITASHELL OS");
    draw_text(48, 59, 0.43f, rgba(103, 151, 239, 255),
              "PLAYSTATION EDITION");
    draw_text(816, 43, 0.66f, rgba(229, 237, 252, 255), clock_text);
    draw_text(884, 43, 0.58f, rgba(151, 181, 233, 255), battery_text);

    /* Floating navigation rail with a luminous active-page capsule. */
    vita2d_draw_rectangle(40, 69, 780, 47, rgba(5, 13, 29, 172));
    vita2d_draw_rectangle(40, 69, 780, 1, rgba(139, 176, 236, 38));
    vita2d_draw_rectangle(40, 115, 780, 1, rgba(139, 176, 236, 25));
    int x = 52;
    const int widths[] = {66, 68, 88, 70, 82, 72};
    for (int i = 0; i < 6; ++i) {
        if (i == active_category) {
            vita2d_draw_rectangle(x - 8, 76, widths[i] + 16, 33,
                                  rgba(42, 91, 160, 150));
            vita2d_draw_rectangle(x - 8, 76, 2, 33,
                                  theme_presets[active_theme].accent);
            vita2d_draw_rectangle(x - 8, 107, widths[i] + 16, 2,
                                  theme_presets[active_theme].accent);
        }
        unsigned int color = i == active_category
            ? rgba(250, 252, 255, 255) : rgba(139, 158, 193, 255);
        draw_text(x, 98, 0.55f, color, nav_items[i]);
        x += widths[i] + 17;
    }
    draw_text(742, 98, 0.34f, rgba(116, 151, 211, 255), "L / R");
    /* Compact eight-spoke settings cog, drawn without relying on font glyphs. */
    unsigned int cog = settings_open ? rgba(245, 248, 255, 255) : rgba(145, 174, 222, 255);
    vita2d_draw_rectangle(900, 72, 4, 24, cog);
    vita2d_draw_rectangle(890, 82, 24, 4, cog);
    vita2d_draw_rectangle(893, 75, 18, 4, cog);
    vita2d_draw_rectangle(893, 89, 18, 4, cog);
    vita2d_draw_rectangle(897, 79, 10, 10, theme_presets[active_theme].background);
    draw_text(858, 111, 0.30f, cog, "SETTINGS");
}

static void update_featured_art(void) {
    if (game_count <= 0 || selected < 0 || selected >= game_count) return;
    if (featured_art_index == selected) return;
    if (featured_art) {
        /* The GPU may still be sampling this texture for the last frame. */
        vita2d_wait_rendering_done();
        vita2d_free_texture(featured_art);
        featured_art = NULL;
    }
    featured_art_index = selected;
    const char *path = installed_titles[selected].hero_path;
    if (path[0]) featured_art = vita2d_load_PNG_file(path);
    featured_slide_offset = featured_art ? 16 : 0;
}

static void draw_hero(void) {
    /* Cinematic, full-width featured tile with a readable dark text field. */
    vita2d_draw_rectangle(40, 116, 880, 212, theme_presets[active_theme].panel);
    if (featured_art && display_show_art) {
        float tw = (float)vita2d_texture_get_width(featured_art);
        float th = (float)vita2d_texture_get_height(featured_art);
        float sx = 880.0f / tw;
        float sy = 212.0f / th;
        float scale = sx > sy ? sx : sy;
        float draw_w = tw * scale;
        float draw_h = th * scale;
        float draw_x = 40.0f + (880.0f - draw_w) * 0.5f + featured_slide_offset;
        float draw_y = 116.0f + (212.0f - draw_h) * 0.5f;
        vita2d_draw_texture_scale(featured_art, draw_x, draw_y, scale, scale);
        /* Darken the left text zone while retaining the title artwork on the right. */
        vita2d_draw_rectangle(40, 116, 590, 212, rgba(3, 8, 19, 190));
        vita2d_draw_rectangle(630, 116, 290, 212, rgba(3, 8, 19, 38));
    } else {
        vita2d_draw_rectangle(40, 116, 880, 212, theme_presets[active_theme].card);
        for (int i = 0; i < 16; ++i) {
            int x = 420 + i * 31;
            vita2d_draw_rectangle(x, 116, 2, 212, rgba(64, 139, 255, 18));
        }
        vita2d_draw_rectangle(650, 116, 270, 212, rgba(25, 66, 132, 100));
    }
    vita2d_draw_rectangle(40, 116, 4, 212, theme_presets[active_theme].accent);
    if (game_count <= 0) {
        draw_text(72, 158, 0.55f, theme_presets[active_theme].accent, "YOUR LIBRARY");
        draw_text(72, 211, 1.22f, rgba(246, 249, 255, 255), "WELCOME HOME");
        draw_text(72, 244, 0.57f, rgba(225, 233, 249, 255),
                  "INSTALLED GAMES AND HOMEBREW WILL APPEAR HERE");
        draw_text(72, 294, 0.48f, rgba(215, 226, 248, 255),
                  "CROSS  OPEN     TRIANGLE  CONTROL CENTER");
        return;
    }

    const GameCard *g = &games[selected];
    draw_text(72, 151, 0.55f, theme_presets[active_theme].accent, "NOW PLAYING");
    draw_text(72, 207, 1.28f, rgba(250, 252, 255, 255), g->title);
    draw_text(73, 237, 0.53f, rgba(211, 224, 248, 255), g->title_id);
    vita2d_draw_rectangle(72, 258, 112, 3, theme_presets[active_theme].accent);
    draw_text(72, 294, 0.49f, rgba(225, 233, 249, 255),
              "X  PLAY     TRIANGLE  CONTROL CENTER");
    if (g->icon) {
        draw_icon_contained(g->icon, 786.0f, 142.0f, 104.0f, 104.0f);
    }
}

static void draw_library(void) {
    draw_text(48, 362, 0.56f, rgba(222, 231, 248, 255), "YOUR GAMES");
    if (game_count <= 0) {
        draw_text(48, 421, 0.52f, rgba(133, 157, 198, 255),
                  "NO TITLES FOUND IN ux0:app/");
        return;
    }

    int first = selected >= CARD_COUNT ? selected - CARD_COUNT + 1 : 0;
    int visible = game_count - first;
    if (visible > CARD_COUNT) visible = CARD_COUNT;

    /* Keep the carousel within the screen while giving focus to the active tile. */
    int total_width = visible * 132 + (visible - 1) * CARD_GAP + 16;
    int x = (SCREEN_W - total_width) / 2;
    for (int slot = 0; slot < visible; ++slot) {
        int index = first + slot;
        int active = index == selected;
        int width = active ? 148 : 128;
        int height = active ? 120 : 104;
        int y = active ? 376 : 384;
        unsigned int edge = active
            ? theme_presets[active_theme].accent : rgba(39, 58, 91, 255);
        unsigned int panel = active
            ? theme_presets[active_theme].card : theme_presets[active_theme].panel;
        if (active)
            vita2d_draw_rectangle(x - 3, y - 3, width + 6, height + 6,
                                  rgba(45, 112, 221, 80));
        vita2d_draw_rectangle(x, y, width, height, edge);
        vita2d_draw_rectangle(x + 2, y + 2, width - 4,
                              height - 4, panel);
        /* Prefer the title's own installed icon over generated tile artwork. */
        if (games[index].icon) {
            draw_icon_contained(games[index].icon,
                (float)(x + 4), (float)(y + 4),
                (float)(width - 8), (float)(active ? 82 : 72));
        } else {
            vita2d_draw_rectangle(x + 2, y + 2, width - 4,
                                  active ? 68 : 58,
                                  theme_presets[active_theme].card);
        }
        vita2d_draw_rectangle(x + 2, y + (active ? 84 : 74),
                              width - 4, 1, rgba(255, 255, 255, 28));
        draw_text(x + 7, y + (active ? 108 : 98),
                  active ? 0.42f : 0.37f,
                  rgba(242, 246, 255, 255), games[index].title);
        draw_text(x + 7, y + (active ? 122 : 112), 0.32f,
                  active ? theme_presets[active_theme].accent
                         : rgba(120, 151, 202, 255), "INSTALLED");
        x += width + CARD_GAP;
    }
    char count_text[24];
    snprintf(count_text, sizeof(count_text), "%d / %d", selected + 1, game_count);
    draw_text(856, 362, 0.42f, rgba(112, 145, 198, 255), count_text);
}

static void draw_bottom_widgets(void) {
    const int y = 510;
    vita2d_draw_rectangle(40, y, 880, 1, rgba(52, 76, 116, 130));
    vita2d_draw_rectangle(40, 511, 880, 33, rgba(5, 11, 23, 100));
    draw_text(48, 533, 0.40f, rgba(110, 142, 194, 255), "SYSTEM");
    draw_text(116, 533, 0.40f, rgba(176, 193, 222, 255), "READY");
    draw_text(294, 533, 0.40f, rgba(110, 142, 194, 255), "TROPHIES");
    draw_text(372, 533, 0.40f, rgba(176, 193, 222, 255), "--");
    draw_text(520, 533, 0.40f, rgba(110, 142, 194, 255), "STORAGE");
    draw_text(596, 533, 0.40f, rgba(176, 193, 222, 255), "VITA MEMORY");
    if (active_category == 0) {
        draw_text(790, 533, 0.40f, rgba(110, 142, 194, 255),
                  "D-PAD MOVE   X LAUNCH");
    } else {
        draw_text(790, 533, 0.40f, rgba(110, 142, 194, 255),
                  "L / R CHANGE SECTION");
    }
    if (launch_error < 0) {
        char error_text[32];
        snprintf(error_text, sizeof(error_text), "ERR %08X",
                 (unsigned int)launch_error);
        draw_text(760, 493, 0.40f, rgba(255, 135, 145, 255), error_text);
    }
}

static void draw_quick_panel(void) {
    if (!quick_open) return;

    /* Layered translucent surfaces evoke the PS5 Control Center overlay. */
    vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, rgba(1, 4, 12, 174));
    vita2d_draw_rectangle(574, 42, 346, 452, rgba(8, 17, 34, 226));
    vita2d_draw_rectangle(574, 42, 346, 1, rgba(160, 193, 244, 55));
    vita2d_draw_rectangle(574, 42, 3, 452, rgba(71, 143, 255, 230));
    vita2d_draw_rectangle(574, 42, 346, 4, theme_presets[active_theme].accent);

    draw_text(602, 88, 0.78f, rgba(247, 250, 255, 255), "CONTROL CENTER");
    draw_text(603, 115, 0.40f, rgba(125, 165, 231, 255),
              "VITASHELL OS  /  QUICK ACCESS");
    vita2d_draw_rectangle(602, 132, 290, 1, rgba(135, 169, 222, 52));

    const char *labels[] = {
        "WI-FI", "BLUETOOTH", "BRIGHTNESS", "VOLUME", "POWER"
    };
    const char *states[] = {
        "SYSTEM SHORTCUT", "SYSTEM SHORTCUT", "COMING SOON",
        "COMING SOON", "SYSTEM MENU"
    };
    for (int i = 0; i < 5; ++i) {
        int y = 158 + i * 57;
        unsigned int surface = i == 0
            ? rgba(43, 69, 108, 190) : rgba(23, 39, 65, 176);
        vita2d_draw_rectangle(602, y, 290, 45, surface);
        vita2d_draw_rectangle(602, y, 3, 45,
                              i == 0 ? theme_presets[active_theme].accent
                                     : rgba(73, 111, 170, 125));
        vita2d_draw_rectangle(618, y + 10, 24, 24,
                              rgba(55, 93, 151, 160));
        vita2d_draw_rectangle(625, y + 16, 10, 12,
                              rgba(211, 228, 255, 225));
        draw_text(656, y + 20, 0.46f, rgba(239, 245, 255, 255), labels[i]);
        draw_text(656, y + 35, 0.31f, rgba(143, 170, 211, 255), states[i]);
        vita2d_draw_rectangle(862, y + 18, 14, 3,
                              rgba(103, 143, 207, 150));
    }
    draw_text(602, 466, 0.39f, rgba(145, 174, 222, 255),
              "TRIANGLE / START  CLOSE CONTROL CENTER");
}


static void draw_homebrew_page(void) {
    vita2d_draw_rectangle(40, 119, 880, 348, rgba(13, 29, 58, 255));
    vita2d_draw_rectangle(40, 119, 4, 348, rgba(61, 137, 255, 255));
    draw_text(72, 164, 0.55f, rgba(100, 164, 255, 255),
              "VITASHELL OS  /  HOMEBREW");
    draw_text(72, 207, 0.95f, rgba(250, 252, 255, 255),
              "YOUR HOMEBREW COLLECTION");

    if (homebrew_count == 0) {
        draw_text(72, 270, 0.58f, rgba(169, 193, 232, 255),
                  "NO TITLES IN YOUR MANUAL HOMEBREW LIST");
        draw_text(72, 315, 0.46f, rgba(132, 169, 229, 255),
                  "ADD INSTALLED TITLE IDs TO:");
        draw_text(72, 344, 0.46f, rgba(240, 245, 255, 255),
                  "ux0:data/vitashell-os/homebrew.txt");
        draw_text(72, 390, 0.43f, rgba(132, 169, 229, 255),
                  "ONE TITLE ID PER LINE. LINES STARTING WITH # ARE IGNORED.");
        return;
    }

    int first = homebrew_selected >= 6 ? homebrew_selected - 5 : 0;
    int visible = homebrew_count - first;
    if (visible > 6) visible = 6;
    for (int slot = 0; slot < visible; ++slot) {
        int index = first + slot;
        int y = 238 + slot * 38;
        unsigned int panel = index == homebrew_selected
            ? rgba(31, 65, 111, 255) : rgba(18, 36, 64, 255);
        vita2d_draw_rectangle(72, y - 22, 816, 31, panel);
        vita2d_draw_rectangle(72, y - 22, 3, 31,
            index == homebrew_selected
                ? rgba(65, 143, 255, 255) : rgba(54, 82, 126, 255));
        draw_icon_contained(find_title_icon(homebrew_titles[index].title_id),
                            84.0f, (float)(y - 17), 26.0f, 22.0f);
        draw_text(120, y, 0.46f, rgba(240, 245, 255, 255),
                  homebrew_titles[index].title);
        draw_text(700, y, 0.39f, rgba(132, 169, 229, 255),
                  homebrew_titles[index].title_id);
    }
    draw_text(72, 474, 0.42f, rgba(132, 169, 229, 255),
              "UP / DOWN MOVE     CROSS LAUNCH");
}

static void refresh_media_list(void) {
    media_count = vshl_media_scan((VshlMediaKind)media_kind,
                                  media_files, VSHL_MEDIA_MAX_FILES);
    if (media_selected >= media_count) media_selected = media_count > 0 ? media_count - 1 : 0;
    media_detail = 0;
}

static void draw_media_page(void) {
    static const char *labels[] = {"MUSIC", "VIDEO", "PICTURES"};
    static const char *folders[] = {"ux0:music/", "ux0:video/", "ux0:picture/"};
    vita2d_draw_rectangle(40, 119, 880, 348, rgba(13, 29, 58, 255));
    vita2d_draw_rectangle(40, 119, 4, 348, rgba(61, 137, 255, 255));
    draw_text(72, 160, 0.55f, rgba(100, 164, 255, 255),
              "VITASHELL OS  /  MEDIA CENTER");
    int tab_x[] = {72, 230, 388};
    for (int i = 0; i < 3; ++i) {
        unsigned int color = i == media_kind
            ? rgba(245, 248, 255, 255) : rgba(125, 153, 199, 255);
        vita2d_draw_rectangle(tab_x[i], 181, 136, 3,
            i == media_kind ? rgba(65, 143, 255, 255) : rgba(43, 65, 101, 255));
        draw_text(tab_x[i], 171, 0.47f, color, labels[i]);
    }
    draw_text(72, 214, 0.39f, rgba(126, 157, 208, 255), folders[media_kind]);

    if (media_count <= 0) {
        draw_text(72, 278, 0.62f, rgba(230, 238, 252, 255),
                  "NO SUPPORTED MEDIA FILES FOUND");
        draw_text(72, 316, 0.46f, rgba(145, 174, 222, 255),
                  "ADD FILES TO THE FOLDER SHOWN ABOVE.");
        draw_text(72, 365, 0.43f, rgba(120, 151, 202, 255),
                  "SUPPORTED FILES ARE FILTERED BY TYPE.");
    } else {
        int first = media_selected >= 6 ? media_selected - 5 : 0;
        int visible = media_count - first;
        if (visible > 6) visible = 6;
        for (int slot = 0; slot < visible; ++slot) {
            int index = first + slot;
            int y = 252 + slot * 34;
            unsigned int panel = index == media_selected
                ? rgba(31, 65, 111, 255) : rgba(18, 36, 64, 255);
            vita2d_draw_rectangle(72, y - 21, 816, 29, panel);
            vita2d_draw_rectangle(72, y - 21, 3, 29,
                index == media_selected
                    ? rgba(65, 143, 255, 255) : rgba(54, 82, 126, 255));
            draw_text(88, y, 0.43f, rgba(240, 245, 255, 255),
                      media_files[index].name);
        }
        char count_text[24];
        snprintf(count_text, sizeof(count_text), "%d / %d",
                 media_selected + 1, media_count);
        draw_text(820, 214, 0.40f, rgba(132, 169, 229, 255), count_text);
    }

    if (media_detail && media_count > 0) {
        vita2d_draw_rectangle(72, 440, 816, 26, rgba(8, 17, 34, 255));
        draw_text(84, 458, 0.37f, rgba(170, 197, 239, 255),
                  media_files[media_selected].path);
    }
    draw_text(72, 488, 0.39f, rgba(132, 169, 229, 255),
              "LEFT / RIGHT TYPE   UP / DOWN SELECT   CROSS DETAILS");
}

static void draw_theme_page(void) {
    const ThemePreset *active = &theme_presets[active_theme];
    vita2d_draw_rectangle(40, 119, 880, 348, active->panel);
    vita2d_draw_rectangle(40, 119, 4, 348, active->accent);
    draw_text(72, 160, 0.55f, active->accent, "VITASHELL OS  /  THEME STUDIO");
    draw_text(72, 204, 0.95f, rgba(250, 252, 255, 255), "CHOOSE YOUR DASHBOARD LOOK");
    for (int i = 0; i < THEME_COUNT; ++i) {
        int y = 244 + i * 64;
        int is_selected = i == theme_selected;
        unsigned int row = is_selected ? active->card : rgba(18, 27, 45, 255);
        vita2d_draw_rectangle(72, y - 25, 816, 52, row);
        vita2d_draw_rectangle(72, y - 25, 4, 52,
                              is_selected ? theme_presets[i].accent : theme_presets[i].accent_soft);
        vita2d_draw_rectangle(92, y - 13, 34, 28, theme_presets[i].background);
        vita2d_draw_rectangle(130, y - 13, 34, 28, theme_presets[i].upper);
        vita2d_draw_rectangle(168, y - 13, 34, 28, theme_presets[i].accent);
        draw_text(224, y - 2, 0.48f, rgba(244, 247, 255, 255), theme_presets[i].name);
        draw_text(540, y - 2, 0.39f, rgba(160, 184, 222, 255), theme_presets[i].description);
        if (i == active_theme)
            draw_text(810, y - 2, 0.38f, theme_presets[i].accent, "ACTIVE");
    }
    draw_text(72, 450, 0.43f, rgba(132, 169, 229, 255),
              "UP / DOWN SELECT   CROSS APPLY   CIRCLE BACK");
    draw_text(72, 481, 0.39f, rgba(132, 169, 229, 255),
              "THEME PREFERENCE IS SAVED TO ux0:data/vitashell-os/");
}

static void draw_settings_page(void) {
    static const char *items[] = {
        "THEMES", "SAVE MANAGER", "DISPLAY", "CONTROLS", "STORAGE", "SYSTEM"
    };
    static const char *descriptions[] = {
        "Choose the dashboard appearance. XMB style is planned.",
        "Save data tools and backup workflows. Coming soon.",
        "Screen layout and visual preferences. Coming soon.",
        "Button mapping and navigation preferences. Coming soon.",
        "Review memory card usage. Coming soon.",
        "VitaShell OS version and system information."
    };
    vita2d_draw_rectangle(40, 119, 880, 348, theme_presets[active_theme].panel);
    vita2d_draw_rectangle(40, 119, 4, 348, theme_presets[active_theme].accent);
    draw_text(72, 160, 0.55f, theme_presets[active_theme].accent,
              "VITASHELL OS  /  SETTINGS");
    draw_text(72, 204, 0.95f, rgba(250, 252, 255, 255), "CONSOLE SETTINGS");
    for (int i = 0; i < 6; ++i) {
        int y = 238 + i * 37;
        int active = i == settings_selected;
        vita2d_draw_rectangle(72, y - 22, 816, 31,
            active ? theme_presets[active_theme].card : rgba(18, 27, 45, 255));
        vita2d_draw_rectangle(72, y - 22, 4, 31,
            active ? theme_presets[active_theme].accent : theme_presets[active_theme].accent_soft);
        draw_text(92, y, 0.46f, rgba(240, 245, 255, 255), items[i]);
        if (active)
            draw_text(690, y, 0.39f, rgba(160, 184, 222, 255), descriptions[i]);
    }
    draw_text(72, 474, 0.42f, rgba(132, 169, 229, 255),
              "UP / DOWN SELECT    CROSS OPEN    CIRCLE BACK");
}

static void draw_settings_detail(void) {
    static const char *titles[] = {
        "THEMES", "SAVE MANAGER", "DISPLAY", "CONTROLS", "STORAGE", "SYSTEM"
    };
    vita2d_draw_rectangle(40, 119, 880, 348, theme_presets[active_theme].panel);
    vita2d_draw_rectangle(40, 119, 4, 348, theme_presets[active_theme].accent);
    draw_text(72, 160, 0.55f, theme_presets[active_theme].accent,
              "VITASHELL OS  /  SETTINGS");
    draw_text(72, 218, 1.0f, rgba(250, 252, 255, 255), titles[settings_selected]);
    if (settings_selected == 1) {
        draw_text(72, 278, 0.58f, rgba(169, 193, 232, 255),
                  "SAVE MANAGEMENT IS PLANNED FOR A FUTURE BUILD.");
        draw_text(72, 326, 0.45f, rgba(132, 169, 229, 255),
                  "NO SAVE DATA HAS BEEN MODIFIED.");
    } else if (settings_selected == 2) {
        draw_text(72, 270, 0.48f, rgba(169, 193, 232, 255),
                  "HOME SCREEN PRESENTATION");
        vita2d_draw_rectangle(72, 292, 816, 54,
                              rgba(18, 27, 45, 255));
        vita2d_draw_rectangle(72, 292, 4, 54,
                              theme_presets[active_theme].accent);
        draw_text(92, 326, 0.48f, rgba(240, 245, 255, 255),
                  "FEATURED HERO ARTWORK");
        draw_text(700, 326, 0.46f,
                  display_show_art ? theme_presets[active_theme].accent
                                   : rgba(150, 164, 190, 255),
                  display_show_art ? "ON" : "OFF");
        draw_text(72, 382, 0.40f, rgba(132, 169, 229, 255),
                  "CROSS OR LEFT / RIGHT TO TOGGLE");
    } else {
        draw_text(72, 278, 0.58f, rgba(169, 193, 232, 255),
                  "THIS SETTINGS SECTION IS NOT IMPLEMENTED YET.");
    }
    draw_text(72, 450, 0.43f, rgba(132, 169, 229, 255),
              "CIRCLE BACK TO SETTINGS");
}

#define VSHL_PLUGIN_MAX 24
#define VSHL_PLUGIN_NAME_LEN 64
static char plugin_names[VSHL_PLUGIN_MAX][VSHL_PLUGIN_NAME_LEN];
static int plugin_count;
static int plugin_selected;
static int system_view; /* 0 overview, 1 plugin inventory */

static int has_plugin_extension(const char *name) {
    size_t n = strlen(name);
    if (n < 6) return 0;
    const char *ext = name + n - 6;
    return strcmp(ext, ".suprx") == 0 || strcmp(ext, ".skprx") == 0;
}

/* Read-only inventory of plugin packages in user-writable tai folders.
 * This does not parse or modify config.txt and does not imply a plugin is loaded. */
static void scan_plugin_files_in(const char *folder) {
    if (plugin_count >= VSHL_PLUGIN_MAX) return;
    SceUID dir = sceIoDopen(folder);
    if (dir < 0) return;
    SceIoDirent ent;
    memset(&ent, 0, sizeof(ent));
    while (plugin_count < VSHL_PLUGIN_MAX && sceIoDread(dir, &ent) > 0) {
        if (SCE_S_ISDIR(ent.d_stat.st_mode) || !has_plugin_extension(ent.d_name))
            continue;
        strncpy(plugin_names[plugin_count], ent.d_name,
                sizeof(plugin_names[plugin_count]) - 1);
        plugin_names[plugin_count][sizeof(plugin_names[plugin_count]) - 1] = '\0';
        plugin_count++;
    }
    sceIoDclose(dir);
}

static void refresh_plugin_inventory(void) {
    plugin_count = 0;
    memset(plugin_names, 0, sizeof(plugin_names));
    scan_plugin_files_in("ur0:tai/");
    scan_plugin_files_in("ux0:tai/");
    if (plugin_selected >= plugin_count)
        plugin_selected = plugin_count > 0 ? plugin_count - 1 : 0;
}

static void draw_plugins_page(void) {
    vita2d_draw_rectangle(40, 119, 880, 348, theme_presets[active_theme].panel);
    vita2d_draw_rectangle(40, 119, 4, 348, theme_presets[active_theme].accent);
    draw_text(72, 160, 0.55f, theme_presets[active_theme].accent,
              "VITASHELL OS  /  PLUGIN INVENTORY");
    draw_text(72, 204, 0.78f, rgba(250, 252, 255, 255),
              "PLUGIN FILES FOUND");
    draw_text(760, 204, 0.55f, theme_presets[active_theme].accent,
              plugin_count == VSHL_PLUGIN_MAX ? "24+" : "");
    if (plugin_count == 0) {
        draw_text(72, 270, 0.55f, rgba(169, 193, 232, 255),
                  "NO .SUPRX OR .SKPRX FILES FOUND");
    } else {
        int first = plugin_selected >= 8 ? plugin_selected - 7 : 0;
        int visible = plugin_count - first;
        if (visible > 8) visible = 8;
        for (int slot = 0; slot < visible; ++slot) {
            int index = first + slot;
            int y = 238 + slot * 27;
            int active = index == plugin_selected;
            vita2d_draw_rectangle(72, y - 18, 816, 23,
                active ? theme_presets[active_theme].card : rgba(18, 36, 64, 255));
            draw_text(88, y, 0.39f,
                active ? rgba(250, 252, 255, 255) : rgba(174, 194, 226, 255),
                plugin_names[index]);
        }
    }
    draw_text(72, 460, 0.38f, rgba(132, 169, 229, 255),
              "READ-ONLY FILE INVENTORY  /  NOT A LOADED-PLUGIN STATUS");
    draw_text(72, 483, 0.36f, rgba(132, 169, 229, 255),
              "UP / DOWN SELECT   SELECT REFRESH   LEFT / RIGHT SYSTEM OVERVIEW");
}

static void draw_system_page(void) {
    int battery = scePowerGetBatteryLifePercent();
    if (battery < 0) battery = 0;
    vita2d_draw_rectangle(40, 119, 880, 348, theme_presets[active_theme].panel);
    vita2d_draw_rectangle(40, 119, 4, 348, theme_presets[active_theme].accent);
    draw_text(72, 160, 0.55f, theme_presets[active_theme].accent,
              "VITASHELL OS  /  SYSTEM OVERVIEW");
    draw_text(72, 214, 0.92f, rgba(250, 252, 255, 255),
              "DEVICE STATUS");
    char value[96];
    snprintf(value, sizeof(value), "BATTERY  %d%%", battery);
    draw_text(72, 260, 0.52f, rgba(226, 236, 253, 255), value);
    snprintf(value, sizeof(value), "INSTALLED TITLES  %d / %d",
             game_count, TITLE_CAPACITY);
    draw_text(72, 300, 0.52f, rgba(226, 236, 253, 255), value);
    snprintf(value, sizeof(value), "HOMEBREW ALLOWLIST MATCHES  %d",
             homebrew_count);
    draw_text(72, 340, 0.52f, rgba(226, 236, 253, 255), value);
    snprintf(value, sizeof(value), "PLUGIN FILES DISCOVERED  %d%s",
             plugin_count, plugin_count == VSHL_PLUGIN_MAX ? " (LIMIT REACHED)" : "");
    draw_text(72, 380, 0.52f, rgba(226, 236, 253, 255), value);
    snprintf(value, sizeof(value), "ACTIVE THEME  %s", theme_presets[active_theme].name);
    draw_text(72, 420, 0.52f, rgba(226, 236, 253, 255), value);
    draw_text(72, 462, 0.38f, rgba(132, 169, 229, 255),
              "LEFT / RIGHT  PLUGIN INVENTORY     NO SYSTEM SETTINGS ARE MODIFIED");
}


static VshlStoreCatalog store_catalog;
static int store_catalog_status = -2;
static int store_selected;
static int store_detail;
static int store_refresh_applied;
static int store_section;
static const char *store_sections[] = {
    "FEATURED", "HOMEBREW", "VITA", "PSP", "PS1"
};

/* Describe the catalog source, including the exact failure for device testing. */
static void format_store_sync(char *out, size_t size) {
    int state = vshl_store_network_status();
    if (state == 1) snprintf(out, size, "SYNCING CATALOG...");
    else if (state == 2) snprintf(out, size, "CATALOG UPDATED");
    else if (state < 0) {
        unsigned int ssl = vshl_store_network_ssl_detail();
        if (ssl)
            snprintf(out, size, "REFRESH FAILED: %s %08X  SSL %02X",
                     vshl_store_network_stage(), (unsigned int)state, ssl);
        else
            snprintf(out, size, "REFRESH FAILED: %s %08X",
                     vshl_store_network_stage(), (unsigned int)state);
    } else snprintf(out, size, "OFFLINE CACHE");
}

static void draw_store_page(void) {
    char sync_label[96];
    format_store_sync(sync_label, sizeof(sync_label));
    vita2d_draw_rectangle(40, 119, 880, 348, theme_presets[active_theme].panel);
    vita2d_draw_rectangle(40, 119, 4, 348, theme_presets[active_theme].accent);
    draw_text(72, 157, 0.52f, theme_presets[active_theme].accent,
              "VITASHELL OS  /  INTEGRATED STORE");
    draw_text(72, 202, 0.94f, rgba(250, 252, 255, 255),
              "PSVITAALIVE");
    draw_text(72, 230, 0.42f, rgba(169, 193, 232, 255),
              "ONE STORE. ONE LIBRARY. ONE VITASHELL OS EXPERIENCE.");
    int x = 72;
    for (int i = 0; i < 5; ++i) {
        int width = (i == 0) ? 116 : 104;
        unsigned int fill = i == store_section
            ? rgba(38, 83, 145, 255) : rgba(15, 31, 56, 255);
        vita2d_draw_rectangle(x, 250, width, 32, fill);
        if (i == store_section)
            vita2d_draw_rectangle(x, 250, 3, 32,
                                  theme_presets[active_theme].accent);
        draw_text(x + 10, 271, 0.36f,
                  i == store_section ? rgba(255,255,255,255)
                                     : rgba(153,178,216,255),
                  store_sections[i]);
        x += width + 8;
    }
    vita2d_draw_rectangle(72, 298, 816, 1, rgba(72, 104, 157, 100));
    if ((store_section == 0 || store_section == 1) &&
        store_catalog_status == 0 && store_catalog.count > 0) {
        if (store_detail) {
            const VshlStoreItem *item = &store_catalog.items[store_selected];
            draw_text(72, 326, 0.58f, rgba(250, 252, 255, 255), item->title);
            draw_text(72, 354, 0.40f, theme_presets[active_theme].accent,
                      item->title_id[0] ? item->title_id : item->id);
            draw_text(72, 382, 0.38f, rgba(180, 199, 230, 255),
                      item->description[0] ? item->description : "No description supplied.");
            draw_text(72, 408, 0.36f, rgba(132, 169, 229, 255),
                      item->version[0] ? item->version : "Version not specified");
            draw_text(72, 449, 0.38f, rgba(132, 169, 229, 255),
                      "CIRCLE  BACK TO CATALOG");
        } else {
            int first = store_selected >= 5 ? store_selected - 4 : 0;
            int visible = (int)store_catalog.count - first;
            if (visible > 5) visible = 5;
            for (int slot = 0; slot < visible; ++slot) {
                int index = first + slot;
                int y = 326 + slot * 25;
                unsigned int panel = index == store_selected
                    ? rgba(37, 76, 128, 255) : rgba(16, 33, 59, 255);
                vita2d_draw_rectangle(96, y - 17, 760, 22, panel);
                vita2d_draw_rectangle(96, y - 17, 3, 22,
                    index == store_selected ? theme_presets[active_theme].accent
                                            : rgba(45, 71, 110, 255));
                draw_text(110, y, 0.39f, rgba(245, 248, 255, 255),
                          store_catalog.items[index].title);
                draw_text(760, y, 0.32f, rgba(137, 164, 207, 255),
                          store_catalog.items[index].version);
            }
            draw_text(72, 464, 0.35f, rgba(132, 169, 229, 255),
                      sync_label);
            draw_text(690, 464, 0.35f, rgba(132, 169, 229, 255),
                      "CROSS DETAILS   SELECT SYNC");
        }
    } else {
        const char *message = store_section > 1
            ? "THIS CATALOG IS NOT ENABLED YET"
            : (store_catalog_status == -2 ? "NO CACHED HOMEBREW CATALOG"
                                          : "CATALOG UNAVAILABLE");
        draw_text(96, 352, 0.58f, rgba(250, 252, 255, 255), message);
        draw_text(96, 382, 0.38f, rgba(169, 193, 232, 255),
                  "CACHE: ux0:data/vitashell-os/catalog.json");
        draw_text(96, 408, 0.36f, rgba(132, 169, 229, 255),
                  sync_label);
        draw_text(96, 434, 0.36f, rgba(132, 169, 229, 255),
                  "PRESS SELECT TO RETRY CATALOG REFRESH");
    }
}

static void draw_friends_page(void) {
    vita2d_draw_rectangle(40, 119, 880, 348, theme_presets[active_theme].panel);
    vita2d_draw_rectangle(40, 119, 4, 348, theme_presets[active_theme].accent);
    draw_text(72, 160, 0.55f, theme_presets[active_theme].accent, "VITASHELL OS  /  FRIENDS");
    draw_text(72, 218, 1.0f, rgba(250, 252, 255, 255), "YOUR FRIENDS");
    draw_text(72, 272, 0.56f, rgba(169, 193, 232, 255), "YOUR FRIEND LIST WILL LIVE HERE.");
    draw_text(72, 319, 0.44f, rgba(132, 169, 229, 255),
              "ONLINE PRESENCE AND MESSAGING REQUIRE A COMPATIBLE NETWORK SERVICE.");
    draw_text(72, 390, 0.42f, rgba(132, 169, 229, 255),
              "NO ACCOUNTS OR ONLINE STATUS ARE FABRICATED.");
}

static void draw_account_page(void) {
    vita2d_draw_rectangle(40, 119, 880, 348, theme_presets[active_theme].panel);
    vita2d_draw_rectangle(40, 119, 4, 348, theme_presets[active_theme].accent);
    draw_text(72, 160, 0.55f, theme_presets[active_theme].accent, "VITASHELL OS  /  ACCOUNT");
    draw_text(72, 218, 1.0f, rgba(250, 252, 255, 255), "PLAYER PROFILE");
    draw_text(72, 267, 0.52f, rgba(169, 193, 232, 255), "TROPHY OVERVIEW");
    draw_text(72, 307, 0.46f, rgba(240, 245, 255, 255),
              "TROPHY DATA IS NOT YET CONNECTED TO A VERIFIED VITA SERVICE.");
    draw_text(72, 365, 0.42f, rgba(132, 169, 229, 255),
              "PER-GAME TROPHY LISTS, PROGRESS AND PROFILE DETAILS ARE PLANNED.");
    draw_text(72, 426, 0.40f, rgba(132, 169, 229, 255),
              "THIS PAGE DOES NOT DISPLAY MOCK OR INVENTED TROPHY COUNTS.");
}

static void change_category(int direction) {
    active_category += direction;
    if (active_category < 0) active_category = 5;
    if (active_category > 5) active_category = 0;
}

static int clamp_int(int value, int low, int high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void launch_title_id(const char *title_id) {
    if (!title_id || !title_id[0]) return;
    char uri[64];
    snprintf(uri, sizeof(uri), "psgm:play?titleid=%s", title_id);

    /*
     * The public VitaSDK URI launcher requires exactly 0x20000.
     * URI2's LiveArea-off flag is not available in the pinned 2026.08 SDK
     * headers/stubs, so keep this known-buildable path until that API can
     * be integrated with a verified import on the target firmware.
     */
    launch_error = sceAppMgrLaunchAppByUri(0x20000, uri);
}

static void launch_selected_title(void) {
    if (game_count <= 0) return;
    launch_title_id(games[selected].title_id);
}

static void launch_selected_homebrew(void) {
    if (homebrew_count <= 0) return;
    launch_title_id(homebrew_titles[homebrew_selected].title_id);
}

static void open_settings_item(void) {
    if (settings_selected == 5) {
        active_category = 5;
        system_view = 0;
        settings_open = 0;
        settings_detail = 0;
        return;
    }
    if (settings_selected == 0) theme_selected = active_theme;
    settings_detail = 1;
}

static void apply_theme(int index) {
    theme_selected = index;
    active_theme = index;
    save_theme_preference();
}

static void update_touch(void) {
    SceTouchData touch;
    memset(&touch, 0, sizeof(touch));
    int result = sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1);
    int is_down = result > 0 && touch.reportNum > 0;

    if (is_down && !touch_was_down) {
        int x = clamp_int((touch.report[0].x * SCREEN_W) / 1920, 0, SCREEN_W - 1);
        int y = clamp_int((touch.report[0].y * SCREEN_H) / 1088, 0, SCREEN_H - 1);

        if (settings_open) {
            if (x < 40 || x > 920 || y < 119 || y > 467) settings_open = 0;
            else if (settings_detail) {
                if (settings_selected == 0 && y >= 219 && y < 411)
                    apply_theme(clamp_int((y - 219) / 64, 0, THEME_COUNT - 1));
                else if (settings_selected == 2 && y >= 292 && y < 346)
                    display_show_art = !display_show_art;
            } else if (y >= 216 && y < 438) {
                settings_selected = clamp_int((y - 216) / 37, 0, 5);
                open_settings_item();
            }
        } else if (quick_open) {
            if (x < 592 || y > 482) quick_open = 0;
        } else if (y >= 70 && y <= 108 && x >= 860) {
            settings_open = 1;
            settings_detail = 0;
        } else if (y >= 70 && y <= 115 && x >= 44 && x <= 850) {
            static const int widths[] = {66, 68, 88, 70, 82, 72};
            int nav_x = 44; /* matches the highlighted capsules in draw_header */
            for (int i = 0; i < 6; ++i) {
                if (x >= nav_x && x < nav_x + widths[i] + 16) {
                    active_category = i;
                    break;
                }
                nav_x += widths[i] + 17;
            }
        } else if (active_category == 1) {
            if (y >= 250 && y <= 282) {
                int tab_x = 72;
                for (int i = 0; i < 5; ++i) {
                    int width = i == 0 ? 116 : 104;
                    if (x >= tab_x && x < tab_x + width) {
                        store_section = i;
                        store_selected = 0;
                        store_detail = 0;
                        break;
                    }
                    tab_x += width + 8;
                }
            } else if ((store_section == 0 || store_section == 1) &&
                       store_catalog_status == 0 && store_catalog.count > 0 &&
                       y >= 309 && y < 442) {
                if (store_detail) {
                    if (y >= 316) store_detail = 0;
                } else {
                    int first = store_selected >= 5 ? store_selected - 4 : 0;
                    int slot = (y - 309) / 25;
                    int visible = (int)store_catalog.count - first;
                    if (visible > 5) visible = 5;
                    if (slot >= 0 && slot < visible) {
                        store_selected = first + slot;
                        store_detail = 1;
                    }
                }
            }
        } else if (active_category == 3) {
            if (y >= 154 && y <= 192) {
                if (x >= 72 && x < 208) media_kind = 0;
                else if (x >= 230 && x < 366) media_kind = 1;
                else if (x >= 388 && x < 524) media_kind = 2;
                refresh_media_list();
            } else if (media_count > 0 && y >= 231 && y < 435) {
                int slot = (y - 231) / 34;
                int first = media_selected >= 6 ? media_selected - 5 : 0;
                int visible = media_count - first;
                if (visible > 6) visible = 6;
                if (slot >= 0 && slot < visible) {
                    media_selected = first + slot;
                    media_detail = 1;
                }
            }
        } else if (active_category == 5) {
            if (y >= 119 && y < 216) {
                system_view = !system_view;
            } else if (system_view == 1 && plugin_count > 0 &&
                       y >= 220 && y < 436) {
                int first = plugin_selected >= 8 ? plugin_selected - 7 : 0;
                int index = first + (y - 220) / 27;
                if (index < plugin_count) plugin_selected = index;
            }
        } else if (active_category == 0 && game_count > 0 && y >= CARD_Y && y < CARD_Y + CARD_H) {
            int first = selected >= CARD_COUNT ? selected - CARD_COUNT + 1 : 0;
            int slot = (x - CARD_X) / (CARD_W + CARD_GAP);
            int local_x = (x - CARD_X) % (CARD_W + CARD_GAP);
            int visible = game_count - first;
            if (visible > CARD_COUNT) visible = CARD_COUNT;
            if (x >= CARD_X && slot >= 0 && slot < visible &&
                local_x < CARD_W) {
                selected = first + slot;
                update_featured_art();
                launch_error = 0;
            }
        } else if (active_category == 0 && game_count > 0 && x >= 40 && x <= 920 &&
                   y >= 119 && y <= 337) {
            launch_selected_title();
        } else if (x >= 760 && y <= 105) {
            quick_open = 1;
        }
    }
    touch_was_down = is_down;
}

static void update_input(void) {
    SceCtrlData pad;
    memset(&pad, 0, sizeof(pad));
    if (sceCtrlPeekBufferPositive(0, &pad, 1) < 0) return;
    unsigned int pressed = pad.buttons & ~previous_buttons;
    previous_buttons = pad.buttons;

    if (pressed & SCE_CTRL_TRIANGLE) quick_open = !quick_open;
    if (pressed & SCE_CTRL_START) quick_open = !quick_open;
    if (pressed & SCE_CTRL_CIRCLE) {
        if (settings_open && settings_detail) settings_detail = 0;
        else settings_open = 0;
        quick_open = 0;
    }
    if (quick_open) return;
    if (pressed & SCE_CTRL_SQUARE) {
        settings_open = !settings_open;
        settings_detail = 0;
    }
    if (settings_open) {
        if (!settings_detail) {
            if ((pressed & SCE_CTRL_DOWN) && settings_selected < 5) settings_selected++;
            if ((pressed & SCE_CTRL_UP) && settings_selected > 0) settings_selected--;
            if (pressed & SCE_CTRL_CROSS) open_settings_item();
        } else if (settings_selected == 0) {
            if ((pressed & SCE_CTRL_DOWN) && theme_selected < THEME_COUNT - 1)
                theme_selected++;
            if ((pressed & SCE_CTRL_UP) && theme_selected > 0)
                theme_selected--;
            if (pressed & SCE_CTRL_CROSS) apply_theme(theme_selected);
        } else if (settings_selected == 2 &&
                   (pressed & (SCE_CTRL_CROSS | SCE_CTRL_LEFT | SCE_CTRL_RIGHT))) {
            display_show_art = !display_show_art;
        }
        return;
    }

    if (pressed & SCE_CTRL_RTRIGGER) change_category(1);
    if (pressed & SCE_CTRL_LTRIGGER) change_category(-1);
    if (active_category == 3) {
        if (pressed & SCE_CTRL_LEFT) {
            media_kind = (media_kind + 2) % 3;
            refresh_media_list();
        }
        if (pressed & SCE_CTRL_RIGHT) {
            media_kind = (media_kind + 1) % 3;
            refresh_media_list();
        }
        if ((pressed & SCE_CTRL_DOWN) && media_selected < media_count - 1) {
            media_selected++;
            media_detail = 0;
        }
        if ((pressed & SCE_CTRL_UP) && media_selected > 0) {
            media_selected--;
            media_detail = 0;
        }
        if ((pressed & SCE_CTRL_CROSS) && media_count > 0)
            media_detail = !media_detail;
        return;
    }
    if (active_category == 1) {
        if (pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) {
            store_section = (store_section +
                             ((pressed & SCE_CTRL_RIGHT) ? 1 : 4)) % 5;
            store_detail = 0;
        }
        if ((pressed & SCE_CTRL_SELECT) && vshl_store_network_start() == 0)
            store_refresh_applied = 0;
        if (store_section <= 1 && store_catalog_status == 0 &&
            store_catalog.count > 0) {
            if (pressed & SCE_CTRL_CROSS) store_detail = !store_detail;
            if (!store_detail && (pressed & SCE_CTRL_DOWN) &&
                store_selected + 1 < (int)store_catalog.count) store_selected++;
            if (!store_detail && (pressed & SCE_CTRL_UP) && store_selected > 0)
                store_selected--;
            if (store_detail && (pressed & SCE_CTRL_CIRCLE)) store_detail = 0;
        }
        return;
    }
    if (active_category == 5) {
        if (pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) system_view = !system_view;
        if (system_view == 1) {
            if ((pressed & SCE_CTRL_DOWN) && plugin_selected < plugin_count - 1)
                plugin_selected++;
            if ((pressed & SCE_CTRL_UP) && plugin_selected > 0)
                plugin_selected--;
            if (pressed & SCE_CTRL_SELECT) refresh_plugin_inventory();
        }
        return;
    }
    if (active_category != 0) return;

    if (pressed & SCE_CTRL_RIGHT) {
        if (selected < game_count - 1) selected++;
        update_featured_art();
    }
    if (pressed & SCE_CTRL_LEFT) {
        if (selected > 0) selected--;
        update_featured_art();
    }
    if ((pressed & SCE_CTRL_CROSS) && game_count > 0)
        launch_selected_title();
}

int main(void) {
    load_theme_preference();
    memset(installed_titles, 0, sizeof(installed_titles));
    memset(games, 0, sizeof(games));
    game_count = vshl_library_scan(installed_titles, TITLE_CAPACITY);
    homebrew_count = vshl_homebrew_scan(homebrew_titles, TITLE_CAPACITY);
    refresh_media_list();
    refresh_plugin_inventory();
    store_catalog_status = vshl_store_catalog_load_cache(&store_catalog);
    for (int i = 0; i < game_count; ++i) {
        games[i].title = installed_titles[i].title;
        games[i].title_id = installed_titles[i].title_id;
        games[i].color = card_colors[i % CARD_COUNT];
    }

    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,
                             SCE_TOUCH_SAMPLING_STATE_START);
    if (vita2d_init() < 0) {
        sceKernelExitProcess(1);
        return 1;
    }
    font = vita2d_load_default_pgf();
    if (!font) {
        vita2d_fini();
        sceKernelExitProcess(1);
        return 1;
    }
    for (int i = 0; i < game_count; ++i) {
        if (installed_titles[i].icon_path[0] != '\0')
            games[i].icon = vita2d_load_PNG_file(installed_titles[i].icon_path);
    }

    update_featured_art();
    vshl_store_network_start();
    while (1) {
        int network_state = vshl_store_network_status();
        if (!store_refresh_applied && network_state != 0 && network_state != 1) {
            if (network_state == 2) {
                store_catalog_status = vshl_store_catalog_load_cache(&store_catalog);
                store_selected = 0;
                store_detail = 0;
            }
            store_refresh_applied = 1;
        }
        update_input();
        update_touch();
        if (featured_slide_offset > 0) {
            featured_slide_offset -= 2;
            if (featured_slide_offset < 0) featured_slide_offset = 0;
        }
        vita2d_start_drawing();
        draw_background();
        draw_header();
        if (settings_open) {
            if (settings_detail && settings_selected == 0) draw_theme_page();
            else if (settings_detail) draw_settings_detail();
            else draw_settings_page();
        } else if (active_category == 0) {
            draw_hero();
            draw_library();
        } else if (active_category == 1) {
            draw_store_page();
        } else if (active_category == 2) {
            draw_friends_page();
        } else if (active_category == 3) {
            draw_media_page();
        } else if (active_category == 4) {
            draw_account_page();
        } else if (system_view == 1) {
            draw_plugins_page();
        } else {
            draw_system_page();
        }
        draw_bottom_widgets();
        draw_quick_panel();
        vita2d_end_drawing();
        vita2d_swap_buffers();
        sceKernelDelayThread(16666);
    }

    if (featured_art) vita2d_free_texture(featured_art);
    for (int i = 0; i < game_count; ++i)
        if (games[i].icon) vita2d_free_texture(games[i].icon);
    vita2d_fini();
    sceKernelExitProcess(0);
    return 0;
}
