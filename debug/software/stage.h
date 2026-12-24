/*
 * stage.h - a frame in memory and what can be seen in it. Part of
 * test_software.c.
 */

#define GUARD 0xA5
#define GUARD_SIZE 4096

struct frame {
    nk_byte *block, *pixels;
    size_t size;
    int w, h, bpp, pitch;
    struct nk_software_pl pl;
};
static const struct nk_color black = {0, 0, 0, 255};
static const struct nk_color white = {255, 255, 255, 255};

static struct nk_software_pl format(int bytes, int r, int g, int b, int a,
    int rl, int gl, int bl, int al)
{
    struct nk_software_pl p;
    p.bytesPerPixel = (unsigned char)bytes;
    p.rshift = (unsigned char)r; p.gshift = (unsigned char)g;
    p.bshift = (unsigned char)b; p.ashift = (unsigned char)a;
    p.rloss = (unsigned char)rl; p.gloss = (unsigned char)gl;
    p.bloss = (unsigned char)bl; p.aloss = (unsigned char)al;
    return p;
}
static struct nk_software_pl argb(void) { return format(4, 16, 8, 0, 24, 0, 0, 0, 0); }
static struct nk_software_pl rgb565(void) { return format(2, 11, 5, 0, 0, 3, 2, 3, 8); }
static struct nk_software_pl rgb332(void) { return format(1, 5, 2, 0, 0, 5, 5, 6, 8); }

static struct frame frame_new(int w, int h, int slack, struct nk_software_pl pl)
{
    struct frame f;
    f.w = w; f.h = h; f.pl = pl; f.bpp = pl.bytesPerPixel;
    f.pitch = w * f.bpp + slack;
    f.size = (size_t)f.pitch * (size_t)h + 2 * GUARD_SIZE;
    f.block = (nk_byte*)malloc(f.size);
    memset(f.block, GUARD, f.size);
    f.pixels = f.block + GUARD_SIZE;
    return f;
}
static int guards_ok(const struct frame *f)
{
    int x, y;
    for (x = 0; x < GUARD_SIZE; ++x)
        if (f->block[x] != GUARD || f->block[f->size - 1 - (size_t)x] != GUARD)
            return 0;
    for (y = 0; y < f->h; ++y)
        for (x = f->w * f->bpp; x < f->pitch; ++x)
            if (f->pixels[y * f->pitch + x] != GUARD) return 0;
    return 1;
}
static nk_uint at(const struct frame *f, int x, int y)
{
    return rfb_load(f->pixels + y * f->pitch + x * f->bpp, f->bpp);
}
static int lit(const struct frame *f, int x, int y)
{
    if (x < 0 || y < 0 || x >= f->w || y >= f->h) return 0;
    return (at(f, x, y) & 0xFFFFFF) != 0;
}
static int count_lit(const struct frame *f)
{
    int x, y, n = 0;
    for (y = 0; y < f->h; ++y)
        for (x = 0; x < f->w; ++x) n += lit(f, x, y);
    return n;
}
/* Area that was drawn in white on black: an edge pixel counts in part. */
static double ink(const struct frame *f)
{
    double sum = 0;
    int x, y;
    for (y = 0; y < f->h; ++y)
        for (x = 0; x < f->w; ++x) sum += (at(f, x, y) & 255) / 255.0;
    return sum;
}
static struct nk_software_context *open_frame(const struct frame *f)
{
    struct nk_software_context *r = nk_software_init(f->pixels, 0,
        (unsigned)f->w, (unsigned)f->h, (unsigned)f->pitch, f->pl);
    CHECK(r != 0);
    if (!r) exit(1);
    nk_style_hide_cursor(&r->ctx);
    r->ctx.style.window.fixed_background = nk_style_item_color(nk_rgba(0,0,0,0));
    r->ctx.style.window.padding = nk_vec2(0, 0);
    r->ctx.style.window.spacing = nk_vec2(0, 0);
    return r;
}
/* A window without decoration over the whole frame; clipping is left to the
 * renderer, Neuklear shall not drop commands on its own. */
static struct nk_command_buffer *paper(struct nk_software_context *r)
{
    struct nk_command_buffer *b;
    nk_begin(&r->ctx, "paper", nk_rect(0, 0, (float)r->target.width,
        (float)r->target.height), NK_WINDOW_NO_SCROLLBAR);
    b = nk_window_get_canvas(&r->ctx);
    b->use_clipping = NK_CLIPPING_OFF;
    return b;
}
static void show(struct nk_software_context *r, struct nk_color back)
{
    nk_end(&r->ctx);
    nk_software_render(r, back, 1);
}
static void close_frame(struct nk_software_context *r, struct frame *f)
{
    CHECK(guards_ok(f));
    nk_software_shutdown(r);
    free(f->block);
}
static int near_to(int a, int b, int d) { return abs(a - b) <= d; }
static int channel(nk_uint p, int shift) { return (int)((p >> shift) & 255); }
