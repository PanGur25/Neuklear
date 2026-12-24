/*
 * neuklear_system_processor.h - the processor draws the interface with
 * neuklear_software.h, the window shows the frame. It works everywhere and is what
 * nk_system_open() takes. neuklear_system_graphics.h includes this file itself, it
 * is not meant to be included by programs.
 */

struct nkp_processor {
    struct nkp_renderer renderer;
    struct nk_system *system;
};

static void
nkp_processor_close(struct nkp_renderer *r)
{
    free(r);
}

static void
nkp_processor_begin(struct nkp_renderer *r, int width, int height)
{
    (void)r; (void)width; (void)height;
}

static void
nkp_processor_draw(struct nkp_renderer *r, struct nk_software_context *gui,
    struct nk_color background)
{
    (void)r;
    nk_software_render(gui, background, 1);
}

static void
nkp_processor_show(struct nkp_renderer *r)
{
    nkp_show_frame(((struct nkp_processor*)r)->system);
}

static void
nkp_processor_draw_surface(struct nkp_renderer *r,
    struct nk_software_context *gui, int surface, void *pixels, int width,
    int height, unsigned pitch, int left, int top, struct nk_color background)
{
    (void)r;
    nk_software_draw_surface(gui, surface, pixels, (unsigned)width,
        (unsigned)height, pitch, left, top, background);
}

/* Renderers with a graphics card take these two as well: they copy the letters and
 * pictures of gui to the card when they are drawn for the first time. */
static int
nkp_processor_set_fonts(struct nkp_renderer *r, struct nk_software_context *gui,
    const struct nk_software_font *fonts, int count)
{
    (void)r;
    return nk_software_set_fonts(gui, fonts, count);
}

static struct nk_image
nkp_processor_add_image(struct nkp_renderer *r,
    struct nk_software_context *gui, const void *rgba, int width, int height)
{
    (void)r;
    return nk_software_add_image(gui, rgba, width, height);
}

static void
nkp_processor_remove_image(struct nkp_renderer *r,
    struct nk_software_context *gui, struct nk_image image)
{
    (void)r;
    nk_software_remove_image(gui, image);
}

static const struct nkp_renderer_calls nkp_processor_calls = {
    1,
    nkp_processor_close,
    nkp_processor_begin,
    nkp_processor_draw,
    nkp_processor_show,
    nkp_processor_draw_surface,
    nkp_processor_set_fonts,
    nkp_processor_add_image,
    nkp_processor_remove_image
};

static struct nkp_renderer*
nkp_processor_open(struct nkp_wish *wish, const struct nkp_native *native)
{
    struct nkp_processor *p = (struct nkp_processor*)calloc(1, sizeof(*p));
    (void)wish;
    if (!p) return 0;
    p->renderer.call = &nkp_processor_calls;
    p->system = native->system;
    return &p->renderer;
}

NK_API struct nk_system*
nk_system_open(const char *title, int width, int height)
{
    return nkp_open_with(title, width, height, nkp_processor_open);
}
