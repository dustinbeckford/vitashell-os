#include <stdio.h>
#include <string.h>
#include <psp2/ctrl.h>
#include <psp2/appmgr.h>
#include <psp2/power.h>
#include <psp2/rtc.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include <vita2d.h>
#include "content/library.h"

#define SCREEN_W 960
#define SCREEN_H 544
#define CARD_W 132
#define CARD_H 124
#define CARD_GAP 12
#define CARD_Y 310
#define CARD_X 48
#define CARD_COUNT 6
#define TITLE_CAPACITY VSHL_MAX_TITLES

typedef struct {
    const char *title;
    const char *subtitle;
    unsigned int color;
    const char *tag;
    vita2d_texture *icon;
} GameCard;

static GameCard games[TITLE_CAPACITY];
static VshlTitle installed_titles[TITLE_CAPACITY];
static int game_count = 0;
static const unsigned int card_colors[CARD_COUNT] = {
    0xFF315FCB, 0xFF6B4B39, 0xFF263F62,
    0xFF357D79, 0xFF9B343A, 0xFF4C5472
};

static int selected = 0;
static int quick_open = 0;
static int launch_error = 0;
static unsigned int previous_buttons = 0;
static int touch_was_down = 0;
static vita2d_pgf *font;

static unsigned int rgba(unsigned int r, unsigned int g,
                         unsigned int b, unsigned int a) {
    return (a << 24) | (b << 16) | (g << 8) | r;
}

static void draw_text(float x, float y, float scale,
                      unsigned int color, const char *text) {
    vita2d_pgf_draw_text(font, x, y, color, scale, text);
}

static void draw_background(void) {
    vita2d_clear_screen();
    vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, rgba(7, 12, 27, 255));
    vita2d_draw_rectangle(0, 0, SCREEN_W, 210, rgba(12, 28, 61, 255));
    vita2d_draw_rectangle(0, 205, SCREEN_W, 2, rgba(43, 103, 210, 110));
    for (int i = 0; i < 7; ++i) {
        int y = 60 + i * 24;
        vita2d_draw_rectangle(600 + i * 13, y, 360 - i * 22, 1,
                              rgba(54, 110, 220, 22));
    }
}

static void draw_status(void) {
    SceRtcDateTime dt = {0};
    sceRtcGetCurrentClockLocalTime(&dt);
    char clock_text[32];
    snprintf(clock_text, sizeof(clock_text), "%02d:%02d", dt.hour, dt.minute);
    int battery = scePowerGetBatteryLifePercent();
    if (battery < 0) battery = 0;

    draw_text(48, 42, 1.0f, rgba(174, 194, 229, 255), "VITASHELL OS");
    draw_text(48, 70, 0.65f, rgba(100, 151, 255, 255),
              "PLAYSTATION EDITION  /  HOME");
    draw_text(790, 43, 0.9f, rgba(240, 245, 255, 255), clock_text);

    char battery_text[24];
    snprintf(battery_text, sizeof(battery_text), "%d%%", battery);
    draw_text(885, 43, 0.75f, rgba(190, 208, 240, 255), battery_text);
}

static void draw_feature(void) {
    if (game_count == 0) {
        vita2d_draw_rectangle(48, 104, 864, 172, rgba(16, 31, 61, 255));
        draw_text(76, 145, 0.7f, rgba(105, 161, 255, 255), "GAME LIBRARY");
        draw_text(76, 194, 1.1f, rgba(255, 255, 255, 255), "NO TITLES FOUND");
        draw_text(77, 224, 0.62f, rgba(176, 195, 228, 255),
                  "CHECK ux0:app AND REFRESH THE LIBRARY");
        return;
    }
    const GameCard *g = &games[selected];
    vita2d_draw_rectangle(48, 104, 864, 172, rgba(16, 31, 61, 255));
    vita2d_draw_rectangle(48, 104, 7, 172, rgba(58, 132, 255, 255));
    vita2d_draw_rectangle(590, 105, 322, 170, g->color);
    vita2d_draw_rectangle(590, 105, 322, 170, rgba(6, 12, 25, 65));
    if (g->icon)
        vita2d_draw_texture_scale(g->icon, 671, 110, 1.25f, 1.25f);
    else {
        vita2d_draw_rectangle(630, 135, 210, 2, rgba(255, 255, 255, 75));
        vita2d_draw_rectangle(660, 160, 180, 2, rgba(255, 255, 255, 50));
    }

    draw_text(76, 145, 0.7f, rgba(105, 161, 255, 255), "FEATURED");
    draw_text(76, 194, 1.45f, rgba(255, 255, 255, 255), g->title);
    draw_text(77, 224, 0.68f, rgba(176, 195, 228, 255), g->subtitle);
    draw_text(77, 253, 0.62f, rgba(115, 163, 241, 255),
              "CROSS SELECT     TRIANGLE CONTROL CENTER");
}

static void draw_cards(void) {
    draw_text(48, 299, 0.72f, rgba(213, 225, 248, 255), "YOUR GAMES");
    if (game_count == 0) {
        draw_text(48, 350, 0.62f, rgba(151, 174, 211, 255),
                  "INSTALLED TITLES WILL APPEAR HERE");
        return;
    }

    int first = selected >= CARD_COUNT ? selected - CARD_COUNT + 1 : 0;
    int visible = game_count - first;
    if (visible > CARD_COUNT) visible = CARD_COUNT;

    for (int slot = 0; slot < visible; ++slot) {
        int index = first + slot;
        int x = CARD_X + slot * (CARD_W + CARD_GAP);
        unsigned int border = (index == selected)
            ? rgba(75, 151, 255, 255) : rgba(45, 62, 91, 255);
        unsigned int panel = (index == selected)
            ? rgba(27, 48, 84, 255) : rgba(17, 27, 47, 255);
        vita2d_draw_rectangle(x, CARD_Y, CARD_W, CARD_H, border);
        vita2d_draw_rectangle(x + 2, CARD_Y + 2, CARD_W - 4,
                              CARD_H - 4, panel);
        vita2d_draw_rectangle(x + 2, CARD_Y + 2, CARD_W - 4, 65,
                              games[index].color);
        if (games[index].icon)
            vita2d_draw_texture_scale(games[index].icon, x + 3, CARD_Y + 3,
                                      0.5f, 0.5f);
        vita2d_draw_rectangle(x + 2, CARD_Y + 65, CARD_W - 4, 1,
                              rgba(255, 255, 255, 35));
        draw_text(x + 7, CARD_Y + 91, 0.40f,
                  rgba(247, 249, 255, 255), games[index].title);
        draw_text(x + 7, CARD_Y + 112, 0.40f,
                  rgba(151, 174, 211, 255), games[index].tag);
    }
    char count_text[32];
    snprintf(count_text, sizeof(count_text), "%d / %d", selected + 1, game_count);
    draw_text(830, 299, 0.58f, rgba(151, 174, 211, 255), count_text);
}

static void draw_quick_panel(void) {
    if (!quick_open) return;
    vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, rgba(0, 0, 0, 110));
    vita2d_draw_rectangle(590, 70, 322, 405, rgba(18, 29, 52, 248));
    vita2d_draw_rectangle(590, 70, 322, 4, rgba(61, 139, 255, 255));
    draw_text(620, 112, 0.95f, rgba(255, 255, 255, 255), "CONTROL CENTER");
    draw_text(620, 160, 0.65f, rgba(122, 171, 255, 255), "QUICK SETTINGS");
    const char *items[] = {
        "Wi-Fi / system shortcut",
        "Bluetooth / system shortcut",
        "Brightness / prototype",
        "Volume / prototype",
        "Power / system menu"
    };
    for (int i = 0; i < 5; ++i) {
        int y = 194 + i * 48;
        vita2d_draw_rectangle(614, y - 23, 274, 38, rgba(35, 51, 80, 255));
        draw_text(630, y, 0.56f, rgba(225, 234, 250, 255), items[i]);
    }
    draw_text(620, 438, 0.52f, rgba(140, 170, 215, 255),
              "TRIANGLE / START CLOSE");
}

static void draw_footer(void) {
    vita2d_draw_rectangle(0, 510, SCREEN_W, 34, rgba(5, 9, 19, 255));
    draw_text(48, 533, 0.52f, rgba(134, 157, 198, 255),
              "D-PAD NAVIGATE   CROSS SELECT   TRIANGLE QUICK MENU");
    if (launch_error < 0) {
        char error_text[40];
        snprintf(error_text, sizeof(error_text), "LAUNCH ERROR %08X",
                 (unsigned int)launch_error);
        draw_text(690, 533, 0.48f, rgba(255, 135, 135, 255), error_text);
    } else {
        draw_text(820, 533, 0.5f, rgba(93, 132, 198, 255), "BUILD 0.1");
    }
}

static int clamp_int(int value, int low, int high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void launch_selected_title(void) {
    if (game_count <= 0) return;
    char uri[64];
    snprintf(uri, sizeof(uri), "psgm:play?titleid=%s",
             games[selected].subtitle);
    launch_error = sceAppMgrLaunchAppByUri(0x20000, uri);
}

static void update_touch(void) {
    SceTouchData touch;
    memset(&touch, 0, sizeof(touch));
    int result = sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1);
    int is_down = result > 0 && touch.reportNum > 0;

    if (is_down && !touch_was_down) {
        int x = clamp_int((touch.report[0].x * SCREEN_W) / 1920, 0, SCREEN_W - 1);
        int y = clamp_int((touch.report[0].y * SCREEN_H) / 1088, 0, SCREEN_H - 1);

        if (quick_open) {
            if (x < 590 || y > 475) quick_open = 0;
        } else if (game_count > 0 && y >= CARD_Y && y < CARD_Y + CARD_H) {
            int first = selected >= CARD_COUNT ? selected - CARD_COUNT + 1 : 0;
            int slot = (x - CARD_X) / (CARD_W + CARD_GAP);
            int local_x = (x - CARD_X) % (CARD_W + CARD_GAP);
            int visible = game_count - first;
            if (visible > CARD_COUNT) visible = CARD_COUNT;
            if (x >= CARD_X && slot >= 0 && slot < visible &&
                local_x < CARD_W) {
                selected = first + slot;
                launch_error = 0;
            }
        } else if (game_count > 0 && x >= 48 && x <= 912 &&
                   y >= 104 && y <= 276) {
            launch_selected_title();
        } else if (x >= 760 && y <= 82) {
            quick_open = 1;
        }
    }

    touch_was_down = is_down;
}

static void update_input(void) {
    SceCtrlData pad;
    memset(&pad, 0, sizeof(pad));
    if (sceCtrlPeekBufferPositive(0, &pad, 1) < 0)
        return;
    unsigned int pressed = pad.buttons & ~previous_buttons;
    previous_buttons = pad.buttons;

    if (pressed & SCE_CTRL_TRIANGLE) quick_open = !quick_open;
    if (pressed & SCE_CTRL_START) quick_open = !quick_open;
    if (pressed & SCE_CTRL_CIRCLE) quick_open = 0;
    if (quick_open) return;

    if (pressed & SCE_CTRL_RIGHT) {
        if (selected < game_count - 1) selected++;
    }
    if (pressed & SCE_CTRL_LEFT) {
        if (selected > 0) selected--;
    }
    if ((pressed & SCE_CTRL_CROSS) && game_count > 0) {
        char uri[64];
        snprintf(uri, sizeof(uri), "psgm:play?titleid=%s",
                 games[selected].subtitle);
        launch_error = sceAppMgrLaunchAppByUri(0x20000, uri);
    }
}

int main(void) {
    memset(installed_titles, 0, sizeof(installed_titles));
    memset(games, 0, sizeof(games));
    game_count = vshl_library_scan(installed_titles, TITLE_CAPACITY);
    for (int i = 0; i < game_count; ++i) {
        games[i].title = installed_titles[i].title;
        games[i].subtitle = installed_titles[i].title_id;
        games[i].color = card_colors[i % CARD_COUNT];
        games[i].tag = "INSTALLED";
    }

    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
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

    while (1) {
        update_input();
        vita2d_start_drawing();
        draw_background();
        draw_status();
        draw_feature();
        draw_cards();
        draw_quick_panel();
        draw_footer();
        vita2d_end_drawing();
        vita2d_swap_buffers();
        sceKernelDelayThread(16666);
    }

    vita2d_fini();
    sceKernelExitProcess(0);
    return 0;
}
