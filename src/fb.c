/* fb.c - framebuffer via QEMU's ramfb device (configured through fw_cfg).
 *
 * ramfb lets a guest with no display driver present a linear framebuffer:
 * we describe our buffer (address, format, geometry) to QEMU through the
 * fw_cfg "etc/ramfb" file and QEMU scans it out to the display window.
 *
 * Run QEMU with `-device ramfb` for this to be available.
 */
#include "kernel.h"
#include "mmio.h"

extern const uint8_t font8x8_basic[128][8];

/* fw_cfg MMIO interface on the QEMU 'virt' board. */
#define FWCFG_BASE       0x09020000UL
#define FWCFG_DATA       (FWCFG_BASE + 0x00)
#define FWCFG_SELECTOR   (FWCFG_BASE + 0x08)
#define FWCFG_DMA        (FWCFG_BASE + 0x10)

#define FW_CFG_FILE_DIR  0x19

#define FW_CFG_DMA_CTL_ERROR   0x01
#define FW_CFG_DMA_CTL_READ    0x02
#define FW_CFG_DMA_CTL_SKIP    0x04
#define FW_CFG_DMA_CTL_SELECT  0x08
#define FW_CFG_DMA_CTL_WRITE   0x10

#define DRM_FORMAT_XRGB8888    0x34325258

struct fwcfg_dma {
    uint32_t control;
    uint32_t length;
    uint64_t address;
} __attribute__((packed));

struct ramfb_cfg {
    uint64_t addr;
    uint32_t fourcc;
    uint32_t flags;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
} __attribute__((packed));

/* Max supported geometry; the live size is set in fb_init(). */
#define FB_MAX_W 540
#define FB_MAX_H 960

static uint32_t fb_buffer[FB_MAX_W * FB_MAX_H] __attribute__((aligned(4096)));
static volatile struct fwcfg_dma g_dma __attribute__((aligned(16)));

static uint32_t g_w, g_h;
static bool g_ready;

static inline void barrier(void)
{
    __asm__ volatile("dsb sy" ::: "memory");
}

static void fwcfg_select(uint16_t key)
{
    mmio_write16(FWCFG_SELECTOR, bswap16(key));
}

/* Sequential read from the data register (offset advances per byte). */
static void fwcfg_read_seq(void *buf, uint32_t len)
{
    uint8_t *b = (uint8_t *)buf;
    for (uint32_t i = 0; i < len; i++)
        b[i] = mmio_read8(FWCFG_DATA);
}

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
}

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

/* Write a config blob to a fw_cfg file via the DMA interface. */
static int fwcfg_dma_write(uint16_t key, void *buf, uint32_t len)
{
    g_dma.control = bswap32(((uint32_t)key << 16) |
                            FW_CFG_DMA_CTL_SELECT | FW_CFG_DMA_CTL_WRITE);
    g_dma.length  = bswap32(len);
    g_dma.address = bswap64((uint64_t)(uintptr_t)buf);
    barrier();

    mmio_write64(FWCFG_DMA, bswap64((uint64_t)(uintptr_t)&g_dma));
    barrier();

    uint32_t ctl;
    do {
        ctl = bswap32(g_dma.control);
    } while (ctl & ~(uint32_t)FW_CFG_DMA_CTL_ERROR);

    return (ctl & FW_CFG_DMA_CTL_ERROR) ? -1 : 0;
}

/* Locate the "etc/ramfb" file and return its selector key, or 0 if absent. */
static uint16_t find_ramfb_key(void)
{
    uint8_t hdr[4];
    fwcfg_select(FW_CFG_FILE_DIR);
    fwcfg_read_seq(hdr, 4);
    uint32_t count = read_be32(hdr);

    for (uint32_t i = 0; i < count; i++) {
        uint8_t entry[64];   /* size(4) select(2) reserved(2) name(56) */
        fwcfg_read_seq(entry, 64);
        const char *name = (const char *)&entry[8];
        if (strcmp(name, "etc/ramfb") == 0)
            return read_be16(&entry[4]);
    }
    return 0;
}

bool fb_init(uint32_t width, uint32_t height)
{
    if (width > FB_MAX_W || height > FB_MAX_H)
        return false;

    uint16_t key = find_ramfb_key();
    if (key == 0)
        return false;

    g_w = width;
    g_h = height;

    struct ramfb_cfg cfg;
    cfg.addr   = bswap64((uint64_t)(uintptr_t)fb_buffer);
    cfg.fourcc = bswap32(DRM_FORMAT_XRGB8888);
    cfg.flags  = bswap32(0);
    cfg.width  = bswap32(width);
    cfg.height = bswap32(height);
    cfg.stride = bswap32(width * 4);

    if (fwcfg_dma_write(key, &cfg, sizeof(cfg)) != 0)
        return false;

    g_ready = true;
    fb_clear(0x000000);
    return true;
}

bool fb_available(void) { return g_ready; }
uint32_t fb_width(void)  { return g_w; }
uint32_t fb_height(void) { return g_h; }

void fb_clear(uint32_t color)
{
    if (!g_ready)
        return;
    uint32_t n = g_w * g_h;
    for (uint32_t i = 0; i < n; i++)
        fb_buffer[i] = color;
}

void fb_fill_rect(int x, int y, int w, int h, uint32_t color)
{
    if (!g_ready)
        return;
    for (int j = 0; j < h; j++) {
        int py = y + j;
        if (py < 0 || py >= (int)g_h)
            continue;
        for (int i = 0; i < w; i++) {
            int px = x + i;
            if (px < 0 || px >= (int)g_w)
                continue;
            fb_buffer[py * g_w + px] = color;
        }
    }
}

void fb_draw_char(int x, int y, char c, uint32_t fg, uint32_t bg)
{
    fb_draw_text_scaled(x, y, (char[]){c, 0}, fg, bg, 1);
}

void fb_draw_text_scaled(int x, int y, const char *s, uint32_t fg, uint32_t bg,
                         int scale)
{
    if (!g_ready)
        return;
    int cx = x;
    for (; *s; s++) {
        uint8_t ch = (uint8_t)*s;
        if (ch >= 128)
            ch = '?';
        const uint8_t *glyph = font8x8_basic[ch];
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                uint32_t color = (glyph[row] & (1 << col)) ? fg : bg;
                if (color == 0xFFFFFFFE)  /* sentinel: transparent bg */
                    continue;
                fb_fill_rect(cx + col * scale, y + row * scale,
                             scale, scale, color);
            }
        }
        cx += 8 * scale;
    }
}

void fb_draw_text(int x, int y, const char *s, uint32_t fg, uint32_t bg)
{
    fb_draw_text_scaled(x, y, s, fg, bg, 1);
}
