/*
 * neuklear_cairo.h - fonts, and the frame from its commands to the window,
 * with Cairo. neuklear_xcb.h includes this file itself, it is not meant to be
 * included by programs.
 */

/* ================================================================== Cairo */

struct nk_cairo_context {
    cairo_surface_t *surface;
    const struct nk_color *background;
    cairo_scaled_font_t *font;
    double ascent;
    struct nk_user_font nk_font;

    /* the last drawn frame: its commands, where they began, its size */
    nk_byte *seen;
    nk_size seen_len, seen_room, seen_first;
    double width, height;
    int damaged;
};

/* What the drawing of one frame needs. */
struct ca_frame {
    struct nk_cairo_context *owner;
    cairo_surface_t *canvas;
    cairo_t *pen;
    int clipped;
    double cx, cy, cw, ch;
};

/* ------------------------------------------------------------------- font */

/* Cairo may use a font face longer than we do, it has a cache. The FreeType
 * objects therefore belong to the face and go when Cairo drops it. */
struct ca_font_file {
    FT_Library library;
    FT_Face face;
};

static void
ca_close_font_file(void *data)
{
    struct ca_font_file *f = (struct ca_font_file*)data;
    if (f->face) FT_Done_Face(f->face);
    if (f->library) FT_Done_FreeType(f->library);
    free(f);
}

static cairo_font_face_t*
ca_open_font_file(const char *path)
{
    static const cairo_user_data_key_t key = {0};
    cairo_font_face_t *face;
    struct ca_font_file *f = (struct ca_font_file*)calloc(1, sizeof(*f));
    if (!f) return 0;
    if (FT_Init_FreeType(&f->library)) {
        f->library = 0;
        ca_close_font_file(f);
        return 0;
    }
    if (FT_New_Face(f->library, path, 0, &f->face)) {
        f->face = 0;
        ca_close_font_file(f);
        return 0;
    }
    face = cairo_ft_font_face_create_for_ft_face(f->face, 0);
    if (cairo_font_face_set_user_data(face, &key, f, ca_close_font_file)) {
        cairo_font_face_destroy(face);
        ca_close_font_file(f);
        return 0;
    }
    return face;
}

/* Copies text as valid UTF-8 with a terminating zero. Cairo puts a font out
 * of use when it meets a bad sequence. "small" is used if it is enough,
 * otherwise the result has to be freed. */
static char*
ca_clean_text(const char *text, int len, char *small, size_t small_size)
{
    char *out = small;
    size_t used = 0;
    int at = 0;
    if (len < 0) len = 0;
    /* a bad byte becomes U+FFFD, that is three bytes */
    if ((size_t)len * 3 + NK_UTF_SIZE + 1 > small_size) {
        out = (char*)malloc((size_t)len * 3 + NK_UTF_SIZE + 1);
        if (!out) return 0;
    }
    while (at < len) {
        nk_rune rune = 0;
        const int n = nk_utf_decode(text + at, &rune, len - at);
        if (n <= 0) break; /* cut off in the middle */
        if (rune < 0x20) rune = ' ';
        used += (size_t)nk_utf_encode(rune, out + used, NK_UTF_SIZE);
        at += n;
    }
    out[used] = 0;
    return out;
}

static float
ca_text_width(nk_handle handle, float height, const char *text, int len)
{
    const struct nk_cairo_context *c =
        (const struct nk_cairo_context*)handle.ptr;
    cairo_text_extents_t size;
    char small[256];
    char *clean;
    if (!c || !text || len <= 0) return 0;
    clean = ca_clean_text(text, len, small, sizeof(small));
    if (!clean) return 0;
    cairo_scaled_font_text_extents(c->font, clean, &size);
    if (clean != small) free(clean);
    return (float)(size.x_advance * height / c->nk_font.height);
}

#include "neuklear_cairo_draw.h"

/* ------------------------------------------------------------ public part */

NK_API int
nk_cairo_render(struct nk_cairo_context *cairo, struct nk_context *nk)
{
    const nk_byte *commands;
    const struct nk_command *first;
    nk_size len, start = 0;
    double x0, y0, x1, y1;
    cairo_t *screen;
    int drawn;
    if (!cairo || !nk) return 0;

    /* The first call completes the command list, which can move the buffer
     * in memory, yet it returns an address in the old one. */
    (void)nk__begin(nk);
    first = nk__begin(nk);
    commands = (const nk_byte*)nk->memory.memory.ptr;
    len = commands ? nk->memory.allocated : 0;
    if (first) start = (nk_size)((const nk_byte*)first - commands);

    screen = cairo_create(cairo->surface);
    cairo_clip_extents(screen, &x0, &y0, &x1, &y1);
    if (cairo_status(screen) != CAIRO_STATUS_SUCCESS || x1 <= x0 || y1 <= y0) {
        cairo_destroy(screen);
        return 0;
    }
    /* Bytes between the fields of commands are compared as well. They keep
     * their value from frame to frame; to have them defined, build Neuklear
     * with NK_ZERO_COMMAND_MEMORY. */
    if (!cairo->damaged && cairo->width == x1 && cairo->height == y1 &&
        cairo->seen_len == len && cairo->seen_first == start &&
        (!len || !memcmp(cairo->seen, commands, len))) {
        cairo_destroy(screen);
        return 0;
    }
    cairo->width = x1;
    cairo->height = y1;
    drawn = ca_draw(cairo, nk, screen);
    cairo_destroy(screen);

    /* remember the frame, or draw the next one in any case */
    cairo->damaged = !drawn;
    if (len > cairo->seen_room) {
        free(cairo->seen);
        cairo->seen_room = 0;
        cairo->seen = (nk_byte*)malloc(len * 2);
        if (cairo->seen) cairo->seen_room = len * 2;
    }
    if (len <= cairo->seen_room) {
        if (len) memcpy(cairo->seen, commands, len);
        cairo->seen_len = len;
        cairo->seen_first = start;
    } else {
        cairo->seen_len = 0;
        cairo->damaged = 1;
    }
    return drawn;
}

NK_API struct nk_cairo_context*
nk_cairo_init(struct nk_color *background, const char *font_file,
    double font_size, void *surface)
{
    struct nk_cairo_context *c;
    cairo_surface_t *target = (cairo_surface_t*)surface;
    cairo_font_face_t *face;
    cairo_font_options_t *options;
    cairo_font_extents_t size;
    cairo_matrix_t scale, identity;

    if (!target || cairo_surface_status(target) != CAIRO_STATUS_SUCCESS)
        return 0;
    if (!(font_size > 0)) font_size = 11;
    if (font_file) face = ca_open_font_file(font_file);
    else face = cairo_toy_font_face_create("", CAIRO_FONT_SLANT_NORMAL,
        CAIRO_FONT_WEIGHT_NORMAL);
    if (!face) return 0;
    c = (struct nk_cairo_context*)calloc(1, sizeof(*c));
    if (!c) {
        cairo_font_face_destroy(face);
        return 0;
    }
    /* One font object measures and draws, so the widths always agree. */
    options = cairo_font_options_create();
    cairo_surface_get_font_options(target, options);
    cairo_matrix_init_scale(&scale, font_size, font_size);
    cairo_matrix_init_identity(&identity);
    c->font = cairo_scaled_font_create(face, &scale, &identity, options);
    cairo_font_options_destroy(options);
    cairo_font_face_destroy(face);
    cairo_scaled_font_extents(c->font, &size);
    if (cairo_scaled_font_status(c->font) != CAIRO_STATUS_SUCCESS ||
        !(size.height > 0)) {
        cairo_scaled_font_destroy(c->font);
        free(c);
        return 0;
    }
    c->ascent = size.ascent;
    c->nk_font.userdata = nk_handle_ptr(c);
    c->nk_font.height = (float)size.height;
    c->nk_font.width = ca_text_width;
    c->background = background;
    c->surface = target;
    c->damaged = 1;
    return c;
}

NK_API void
nk_cairo_free(struct nk_cairo_context *cairo)
{
    if (!cairo) return;
    cairo_scaled_font_destroy(cairo->font);
    cairo_surface_destroy(cairo->surface);
    free(cairo->seen);
    free(cairo);
}

NK_API struct nk_user_font*
nk_cairo_default_font(struct nk_cairo_context *cairo)
{
    return cairo ? &cairo->nk_font : 0;
}

NK_API void*
nk_cairo_surface(struct nk_cairo_context *cairo)
{
    return cairo ? cairo->surface : 0;
}

NK_API void
nk_cairo_damage(struct nk_cairo_context *cairo)
{
    if (cairo) cairo->damaged = 1;
}
