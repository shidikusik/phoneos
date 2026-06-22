/* homescreen.c - draws a simple phone-style home screen to the framebuffer. */
#include "kernel.h"

#define COL_BG_TOP    0x0b1026
#define COL_BG_BOT    0x1c2c5b
#define COL_STATUS    0x000000
#define COL_WHITE     0xffffff
#define COL_DOCK      0x14203f

struct app {
    const char *label;
    uint32_t    color;
};

static const struct app apps[] = {
    { "Phone",  0x34c759 },
    { "Msgs",   0x32ade6 },
    { "Mail",   0x007aff },
    { "Camera", 0x8e8e93 },
    { "Photos", 0xff2d55 },
    { "Clock",  0x1c1c1e },
    { "Maps",   0x30d158 },
    { "Notes",  0xffd60a },
    { "Music",  0xff375f },
    { "Files",  0x0a84ff },
    { "Shell",  0x5856d6 },
    { "Settgs", 0x8e8e93 },
};

static void draw_background(void)
{
    uint32_t h = fb_height();
    uint32_t w = fb_width();
    /* Vertical gradient between two blues. */
    int r0 = (COL_BG_TOP >> 16) & 0xff, g0 = (COL_BG_TOP >> 8) & 0xff, b0 = COL_BG_TOP & 0xff;
    int r1 = (COL_BG_BOT >> 16) & 0xff, g1 = (COL_BG_BOT >> 8) & 0xff, b1 = COL_BG_BOT & 0xff;
    for (uint32_t y = 0; y < h; y++) {
        int r = r0 + (r1 - r0) * (int)y / (int)h;
        int g = g0 + (g1 - g0) * (int)y / (int)h;
        int b = b0 + (b1 - b0) * (int)y / (int)h;
        fb_fill_rect(0, (int)y, (int)w, 1, ((uint32_t)r << 16) | ((uint32_t)g << 8) | b);
    }
}

static void draw_status_bar(void)
{
    uint32_t w = fb_width();
    fb_fill_rect(0, 0, (int)w, 24, COL_STATUS);
    fb_draw_text_scaled(8, 8, "phoneOS", COL_WHITE, COL_STATUS, 1);
    /* battery + signal mock on the right */
    fb_draw_text_scaled((int)w - 96, 8, "100%", COL_WHITE, COL_STATUS, 1);
    fb_fill_rect((int)w - 40, 8, 28, 10, COL_WHITE);
    fb_fill_rect((int)w - 38, 10, 22, 6, COL_STATUS);
    fb_fill_rect((int)w - 18, 10, 4, 6, COL_WHITE);
}

static void draw_icon(int x, int y, int size, const struct app *a)
{
    /* simple rounded-ish look: body + inset corners trimmed */
    fb_fill_rect(x, y, size, size, a->color);
    fb_fill_rect(x, y, 3, 3, COL_BG_TOP);
    fb_fill_rect(x + size - 3, y, 3, 3, COL_BG_TOP);
    fb_fill_rect(x, y + size - 3, 3, 3, COL_BG_TOP);
    fb_fill_rect(x + size - 3, y + size - 3, 3, 3, COL_BG_TOP);

    /* first letter, large, centred */
    char letter[2] = { a->label[0], 0 };
    fb_draw_text_scaled(x + size / 2 - 8, y + size / 2 - 8, letter,
                        COL_WHITE, 0xFFFFFFFE, 2);

    /* label underneath (transparent background) */
    int lw = (int)strlen(a->label) * 8;
    fb_draw_text_scaled(x + size / 2 - lw / 2, y + size + 4, a->label,
                        COL_WHITE, 0xFFFFFFFE, 1);
}

void homescreen_draw(void)
{
    if (!fb_available())
        return;

    uint32_t w = fb_width();
    uint32_t h = fb_height();

    draw_background();
    draw_status_bar();

    /* App grid: 3 columns. */
    const int cols = 3;
    const int icon = 72;
    const int cellw = (int)w / cols;
    const int top = 60;
    const int rowh = icon + 26;
    int n = (int)(sizeof(apps) / sizeof(apps[0]));

    for (int i = 0; i < n; i++) {
        int col = i % cols;
        int row = i / cols;
        int cx = col * cellw + (cellw - icon) / 2;
        int cy = top + row * rowh;
        draw_icon(cx, cy, icon, &apps[i]);
    }

    /* Dock at the bottom. */
    int dock_h = 76;
    int dock_y = (int)h - dock_h - 8;
    fb_fill_rect(12, dock_y, (int)w - 24, dock_h, COL_DOCK);
    const struct app dock[] = {
        { "Phone", 0x34c759 }, { "Web", 0x0a84ff },
        { "Mail",  0x007aff }, { "Music", 0xff375f },
    };
    int dcols = 4;
    int dicon = 52;
    int dcellw = ((int)w - 24) / dcols;
    for (int i = 0; i < dcols; i++) {
        int cx = 12 + i * dcellw + (dcellw - dicon) / 2;
        int cy = dock_y + (dock_h - dicon) / 2;
        draw_icon(cx, cy, dicon, &dock[i]);
    }
}
