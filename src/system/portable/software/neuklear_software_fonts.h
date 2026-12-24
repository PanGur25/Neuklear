/*
 * neuklear_software_fonts.h - loads fonts, draws their letters into one
 * picture and shares them. neuklear_software.h includes this file itself, it
 * is not meant to be included by programs.
 */

/* How many numbers a range has, the 0 at the end included. Returns 0 if they
 * are no pairs, stand in a wrong order or are no letters. */
static int
rfb_range_length(const nk_rune *range)
{
    int n = 0;
    for (; range[n]; n += 2)
        if (range[n+1] < range[n] || range[n+1] > 0x10FFFF) return 0;
    return n ? n + 1 : 0;
}

/* Returns how many numbers all ranges have, -1 if the list is unusable. */
static int
rfb_check_fonts(const struct nk_software_font *fonts, int count)
{
    int total = 0, i;
    if (!fonts || count < 1 || fonts[0].joins) return -1;
    for (i = 0; i < count; ++i) {
        const struct nk_software_font *f = &fonts[i];
        if (!(f->height >= 1.0f && f->height <= RFB_LARGEST_FONT)) return -1;
        if (f->ttf && f->size < 12) return -1;
        if (f->range) {
            const int length = rfb_range_length(f->range);
            if (!length || length > 0x10000 || total > 0x100000) return -1;
            total += length;
        }
    }
    return total;
}

/* Gives them back; the last user releases them. */
static void
rfb_free_fonts(struct rfb_fonts *f)
{
    if (--f->users > 0) return;
    if (f->made.permanent.free) nk_font_atlas_clear(&f->made);
    free((void*)f->list);
    free(f->ranges);
    free(f->cover);
    free(f);
}

/* Adds one entry of the list; range is a copy that stays. */
static int
rfb_add_font(struct rfb_fonts *f, const struct nk_software_font *from,
    const nk_rune *range)
{
    struct nk_font_config config = nk_font_config(from->height);
    const int before = f->made.font_num;
    struct nk_font *font;
    /* One atlas pixel per screen pixel: glyphs can be copied unfiltered. */
    config.oversample_h = 1;
    config.oversample_v = 1;
    config.pixel_snap = 1;
    config.merge_mode = from->joins ? 1 : 0;
    if (range) config.range = range;
    /* the data is only copied, the function just does not say so */
    font = from->ttf ?
        nk_font_atlas_add_from_memory(&f->made, (void*)from->ttf, from->size,
            from->height, &config) :
        nk_font_atlas_add_default(&f->made, from->height, &config);
    if (f->made.font_num == before) return 0;
    /* a joined part has no font of its own */
    f->list[f->count] = font ? &font->handle : f->list[f->count-1];
    f->count++;
    return 1;
}

/* Moves the letters of each part as its entry says. */
static void
rfb_move_letters(struct rfb_fonts *f, const struct nk_software_font *fonts)
{
    struct nk_font *font = 0;
    nk_rune at = 0;
    int i;
    for (i = 0; i < f->count; ++i) {
        const nk_rune *range = fonts[i].range ? fonts[i].range :
            nk_font_default_glyph_ranges();
        nk_rune end;
        if (!fonts[i].joins) {
            font = (struct nk_font*)f->list[i]->userdata.ptr;
            at = 0;
        }
        for (end = at; range[0]; range += 2) end += range[1] - range[0] + 1;
        for (; at < end; ++at) {
            font->glyphs[at].y0 += fonts[i].down;
            font->glyphs[at].y1 += fonts[i].down;
        }
    }
}

/* Bakes all fonts of the list into one atlas. Returns NULL on failure. */
static struct rfb_fonts*
rfb_bake(const struct nk_software_font *fonts, int count)
{
    const int numbers = rfb_check_fonts(fonts, count);
    struct rfb_fonts *f;
    struct rfb_atlas *atlas;
    const void *image;
    nk_rune *range;
    nk_size size;
    int i;

    if (numbers < 0) return 0;
    f = (struct rfb_fonts*)calloc(1, sizeof(*f));
    if (!f) return 0;
    f->users = 1;
    atlas = &f->atlas;
    f->list = (const struct nk_user_font**)calloc((size_t)count,
        sizeof(*f->list));
    f->ranges = (nk_rune*)malloc(((size_t)numbers + 1) * sizeof(nk_rune));
    if (!f->list || !f->ranges) goto failed;

    nk_font_atlas_init_default(&f->made);
    nk_font_atlas_begin(&f->made);
    range = f->ranges;
    for (i = 0; i < count; ++i) {
        const int length = fonts[i].range ? rfb_range_length(fonts[i].range) : 0;
        if (length)
            memcpy(range, fonts[i].range, (size_t)length * sizeof(nk_rune));
        if (!rfb_add_font(f, &fonts[i], length ? range : 0)) goto failed;
        range += length;
    }
    image = nk_font_atlas_bake(&f->made, &atlas->width, &atlas->height,
        NK_FONT_ATLAS_ALPHA8);
    if (!image || atlas->width <= 0 || atlas->height <= 0 ||
        atlas->height > RFB_ATLAS_HEIGHT) goto failed;
    size = (nk_size)atlas->width * (nk_size)atlas->height;
    f->cover = (nk_byte*)malloc(size);
    if (!f->cover) goto failed;
    memcpy(f->cover, image, size);
    atlas->cover = f->cover;
    atlas->white.x = ((float)f->made.custom.x + 0.5f) / (float)atlas->width;
    atlas->white.y = ((float)f->made.custom.y + 0.5f) / (float)atlas->height;
    /* a zero handle marks our own atlas in image commands */
    nk_font_atlas_end(&f->made, nk_handle_ptr(0), 0);
    nk_font_atlas_cleanup(&f->made); /* the files are not needed any more */
    rfb_move_letters(f, fonts);
    return f;

failed:
    rfb_free_fonts(f);
    return 0;
}

NK_API struct nk_software_context*
nk_software_init(void *fb, void *tex_mem, unsigned int w, unsigned int h,
    unsigned int pitch, struct nk_software_pl pl)
{
    struct nk_software_context *r;
    struct nk_software_font font;

    (void)tex_mem;
    if (!fb) return 0;
    r = (struct nk_software_context*)calloc(1, sizeof(*r));
    if (!r) return 0;
    if (!rfb_set_target(&r->target, fb, w, h, pitch, pl)) {
        free(r);
        return 0;
    }

    memset(&font, 0, sizeof(font));
    font.height = 13;
    r->fonts = rfb_bake(&font, 1);
    if (!r->fonts) {
        free(r);
        return 0;
    }
    r->atlas = r->fonts->atlas;
    if (!nk_init_default(&r->ctx, r->fonts->list[0])) {
        rfb_free_fonts(r->fonts);
        free(r);
        return 0;
    }
    r->atlas.number = 1;
    r->ctx.turns_text = nk_true;
    nk_style_load_all_cursors(&r->ctx, r->fonts->made.cursors);
    nk_set_display_size(&r->ctx, (float)w, (float)h);
    return r;
}

static void
rfb_use_fonts(struct nk_software_context *software, struct rfb_fonts *fonts)
{
    const unsigned number = software->atlas.number + 1;
    /* the new pointers must not show one that is hidden now */
    const nk_bool is_visible = software->ctx.style.cursor_visible;
    rfb_free_fonts(software->fonts);
    software->fonts = fonts;
    software->atlas = fonts->atlas;
    software->atlas.number = number;
    nk_style_load_all_cursors(&software->ctx, fonts->made.cursors);
    software->ctx.style.cursor_visible = is_visible;
    nk_style_set_font(&software->ctx, fonts->list[0]);
}

NK_API int
nk_software_set_fonts(struct nk_software_context *software,
    const struct nk_software_font *list, int count)
{
    struct rfb_fonts *fonts = software ? rfb_bake(list, count) : 0;
    if (!fonts) return 0;
    rfb_use_fonts(software, fonts);
    return 1;
}

NK_API int
nk_software_share_fonts(struct nk_software_context *to,
    const struct nk_software_context *from)
{
    if (!to || !from) return 0;
    if (to->fonts == from->fonts) return 1;
    ++from->fonts->users;
    rfb_use_fonts(to, from->fonts);
    return 1;
}

NK_API int
nk_software_set_font(struct nk_software_context *software, const void *ttf,
    nk_size size, float height)
{
    struct nk_software_font font;
    memset(&font, 0, sizeof(font));
    font.ttf = ttf;
    font.size = size;
    font.height = height;
    return nk_software_set_fonts(software, &font, 1);
}

NK_API const struct nk_user_font*
nk_software_get_font(const struct nk_software_context *software, int place)
{
    if (!software || place < 0 || place >= software->fonts->count) return 0;
    return software->fonts->list[place];
}
