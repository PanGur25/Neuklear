/*
 * pictures.h - pictures of the program and images of the font. Part of
 * test_software.c.
 */

static void ignored(void *canvas, short x, short y, unsigned short w,
    unsigned short h, nk_handle data)
{
    NK_UNUSED(canvas); NK_UNUSED(x); NK_UNUSED(y); NK_UNUSED(w); NK_UNUSED(h);
    *(int*)data.ptr = 1;
}

/* Pictures of the program: exact, tinted, cut out, scaled, removed. */
static void test_pictures(void)
{
    enum {W = 16, H = 8};
    nk_byte rgba[W * H * 4];
    struct frame f = frame_new(64, 64, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b;
    struct nk_image img, part, wrong, other;
    int x, y, bad = 0;

    /* the left half red, the right half blue; the last column is invisible and
     * green, which must not leak into its neighbours */
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        nk_byte *p = rgba + (y * W + x) * 4;
        p[0] = x < W / 2 ? 255 : 0;
        p[1] = x == W - 1 ? 255 : 0;
        p[2] = x >= W / 2 && x < W - 1 ? 255 : 0;
        p[3] = x == W - 1 ? 0 : 255;
    }
    img = nk_software_add_image(r, rgba, W, H);
    other = nk_software_add_image(r, rgba, W, H);
    CHECK(img.handle.ptr && other.handle.ptr && img.handle.ptr != other.handle.ptr);
    memset(rgba, 0x55, sizeof(rgba)); /* it was copied */

    nk_draw_image(paper(r), nk_rect(5, 5, W, H), &img, white);
    show(r, black);
    for (y = 0; y < 64; ++y) for (x = 0; x < 64; ++x) {
        const int in = x >= 5 && x < 5 + W - 1 && y >= 5 && y < 5 + H;
        const nk_uint want = !in ? 0 : x < 5 + W / 2 ? 0xFF0000u : 0xFFu;
        bad += (at(&f, x, y) & 0xFFFFFFu) != want;
    }
    CHECK(!bad);

    /* twice the size, with half of the red */
    nk_draw_image(paper(r), nk_rect(5, 5, 2 * W, 2 * H), &img, nk_rgb(128, 255, 255));
    show(r, black);
    CHECK((at(&f, 10, 10) & 0xFFFFFFu) == 0x800000u);
    CHECK((at(&f, 28, 10) & 0xFFFFFFu) == 0xFFu);
    for (bad = 0, y = 0; y < 64; ++y) for (x = 0; x < 64; ++x)
        bad += channel(at(&f, x, y), 8) != 0;
    CHECK(!bad);

    /* smaller: all pixels have a share */
    nk_draw_image(paper(r), nk_rect(5, 5, 1, 1), &img, white);
    show(r, black);
    CHECK(count_lit(&f) == 1);
    CHECK(channel(at(&f, 5, 5), 16) > 110 && channel(at(&f, 5, 5), 0) > 95);

    /* a part of it, enlarged: nothing comes in from beside it */
    part = nk_subimage_ptr(img.handle.ptr, W, H, nk_rect(W / 2, 0, 4, 4));
    wrong = nk_subimage_ptr(img.handle.ptr, W, H, nk_rect(W - 2, 0, 4, 4));
    nk_draw_image(paper(r), nk_rect(-3, -3, 40, 40), &part, white);
    show(r, black);
    CHECK(count_lit(&f) == 37 * 37 && (at(&f, 0, 0) & 0xFFFFFFu) == 0xFFu);
    nk_draw_image(paper(r), nk_rect(5, 5, 9, 9), &wrong, white);
    show(r, black);
    CHECK(count_lit(&f) == 0);

    nk_software_remove_image(r, img);
    nk_software_remove_image(r, img); /* unknown by now */
    b = paper(r);
    nk_draw_image(b, nk_rect(5, 5, W, H), &img, white);
    show(r, black);
    CHECK(count_lit(&f) == 0);
    img = nk_software_add_image(r, 0, W, H);
    CHECK(!img.handle.ptr && !img.region[2]);
    img = nk_software_add_image(r, rgba, 0x10000, 1);
    CHECK(!img.handle.ptr);
    CHECK(guards_ok(&f));
    close_frame(r, &f); /* releases "other" */
}

/* Enlarged with sharp pixels: only the colours of the picture, each as a square. */
static void test_sharp_pictures(void)
{
    static const struct {int w, h;} sizes[] = {{32, 32}, {30, 50}, {9, 11}, {8, 60}};
    nk_byte rgba[8 * 8 * 4];
    struct frame f = frame_new(64, 64, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_image img, part;
    nk_uint smooth, small;
    int i, x, y, bad = 0;
    for (i = 0; i < 64; ++i) {
        rgba[i * 4] = (nk_byte)(i % 8 * 30); rgba[i * 4 + 1] = (nk_byte)(i / 8 * 30);
        rgba[i * 4 + 2] = (nk_byte)((i % 8 + i / 8) % 2 * 255); rgba[i * 4 + 3] = 255;
    }
    img = nk_software_add_image(r, rgba, 8, 8);
    nk_draw_image(paper(r), nk_rect(0, 0, 32, 32), &img, white);
    show(r, black);
    smooth = at(&f, 4, 0);
    CHECK((smooth & 0xFF) != 0 && (smooth & 0xFF) != 0xFF);
    nk_draw_image(paper(r), nk_rect(0, 0, 5, 5), &img, white);
    show(r, black);
    small = at(&f, 2, 2);

    nk_software_sharpen_image(r, img, nk_true);
    for (i = 0; i < 4; ++i) {
        const int w = sizes[i].w, h = sizes[i].h;
        nk_draw_image(paper(r), nk_rect(0, 0, (float)w, (float)h), &img, white);
        show(r, black);
        for (y = 0; y < h; ++y) for (x = 0; x < w; ++x) {
            const int px = (2 * x + 1) * 8 / (2 * w), py = (2 * y + 1) * 8 / (2 * h);
            bad += (at(&f, x, y) & 0xFFFFFFu) != ((nk_uint)(px * 30) << 16 |
                (nk_uint)(py * 30) << 8 | (nk_uint)((px + py) % 2 * 255));
        }
    }
    CHECK(!bad);
    /* a part of it */
    part = nk_subimage_ptr(img.handle.ptr, 8, 8, nk_rect(2, 3, 4, 4));
    nk_draw_image(paper(r), nk_rect(0, 0, 40, 40), &part, white);
    show(r, black);
    CHECK((at(&f, 0, 0) & 0xFFFFFFu) == 0x3C5AFFu && (at(&f, 39, 39) & 0xFFFFFFu) == 0x96B4FFu);
    CHECK((at(&f, 9, 0) & 0xFFFFFFu) == 0x3C5AFFu && (at(&f, 10, 0) & 0xFFFFFFu) == 0x5A5A00u);

    /* smaller it is as before: every pixel has a share */
    nk_draw_image(paper(r), nk_rect(0, 0, 5, 5), &img, white);
    show(r, black);
    CHECK(at(&f, 2, 2) == small);
    nk_software_sharpen_image(r, img, nk_false);
    nk_draw_image(paper(r), nk_rect(0, 0, 32, 32), &img, white);
    show(r, black);
    CHECK(at(&f, 4, 0) == smooth);
    nk_software_sharpen_image(r, nk_image_id(0), nk_true); /* no picture */
    nk_software_sharpen_image(0, img, nk_true);
    CHECK(guards_ok(&f));
    close_frame(r, &f);
}

/* New pixels in an old picture, and pictures of another interface. */
static void test_changed_pictures(void)
{
    static const nk_byte red[4 * 4 * 4] = {0}, *none = 0;
    nk_byte rgba[8 * 8 * 4], part[3 * 2 * 4];
    struct frame f = frame_new(64, 64, 0, argb()), g = frame_new(64, 64, 0, argb());
    struct nk_software_context *r = open_frame(&f), *second = open_frame(&g);
    struct nk_image img, foreign;
    struct nk_command_buffer *b;
    const void *pixels;
    int i, x, y, bad = 0;
    memset(rgba, 255, sizeof(rgba));
    for (i = 0; i < 6; ++i) {
        part[i * 4] = (nk_byte)(i * 40); part[i * 4 + 1] = 0;
        part[i * 4 + 2] = 7; part[i * 4 + 3] = 255;
    }
    img = nk_software_add_image(r, rgba, 8, 8);
    foreign = nk_software_add_image(second, rgba, 8, 8);
    pixels = r->pictures->pixels;
    CHECK(nk_software_update_image(r, img, part, 5, 6, 3, 2)); /* up to the corner */
    nk_draw_image(paper(r), nk_rect(0, 0, 8, 8), &img, white);
    show(r, black);
    for (y = 0; y < 8; ++y) for (x = 0; x < 8; ++x) {
        const nk_uint want = x < 5 || y < 6 ? 0xFFFFFFu :
            (nk_uint)(((y - 6) * 3 + x - 5) * 40) << 16 | 7;
        bad += (at(&f, x, y) & 0xFFFFFFu) != want;
    }
    CHECK(!bad);

    /* refused, and nothing has changed */
    CHECK(!nk_software_update_image(r, img, part, 6, 6, 3, 2));
    CHECK(!nk_software_update_image(r, img, part, 5, 7, 3, 2));
    CHECK(!nk_software_update_image(r, img, part, -1, 0, 3, 2));
    CHECK(!nk_software_update_image(r, img, part, 0, 0, 0, 2));
    CHECK(!nk_software_update_image(r, img, part, 0, 0, 0x7FFFFFFF, 2));
    CHECK(!nk_software_update_image(r, img, none, 0, 0, 3, 2));
    CHECK(!nk_software_update_image(r, foreign, red, 0, 0, 4, 4));
    CHECK(!nk_software_update_image(0, img, red, 0, 0, 4, 4));
    nk_draw_image(paper(r), nk_rect(0, 0, 8, 8), &img, white);
    show(r, black);
    CHECK((at(&f, 0, 0) & 0xFFFFFFu) == 0xFFFFFFu && (at(&f, 7, 7) & 0xFFFFFFu) == 0xC80007u);

    for (i = 0; i < 100; ++i) { /* always the same memory */
        memset(rgba, i, sizeof(rgba));
        CHECK(nk_software_update_image(r, img, rgba, 0, 0, 8, 8));
    }
    CHECK(r->pictures->pixels == pixels && !r->pictures->next);

    /* shown by another interface, as long as that is wanted */
    memset(rgba, 255, sizeof(rgba));
    nk_software_update_image(r, img, rgba, 0, 0, 8, 8);
    nk_draw_image(paper(second), nk_rect(0, 0, 8, 8), &img, white);
    show(second, black);
    CHECK(count_lit(&g) == 0);
    CHECK(nk_software_share_images(second, r) && !nk_software_share_images(r, second));
    CHECK(!nk_software_share_images(r, r));
    b = paper(second);
    nk_draw_image(b, nk_rect(0, 0, 8, 8), &img, white);
    nk_draw_image(b, nk_rect(20, 0, 8, 8), &foreign, white);
    show(second, black);
    CHECK(count_lit(&g) == 128);
    CHECK(nk_software_share_images(second, 0));
    close_frame(r, &f);
    nk_draw_image(paper(second), nk_rect(0, 0, 8, 8), &img, white);
    show(second, black);
    CHECK(count_lit(&g) == 0);
    close_frame(second, &g);
}

static void test_images(void)
{
    struct frame f = frame_new(64, 64, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_image img = r->fonts->made.cursors[NK_CURSOR_ARROW].img;
    struct nk_image none = img, foreign = img;
    struct nk_command_buffer *b;
    int called = 0, n, x, y, bad = 0;

    nk_draw_image(paper(r), nk_rect(5, 5, 12, 19), &img, white);
    show(r, black);
    n = count_lit(&f);
    CHECK(n > 40);
    for (y = 0; y < 19; ++y) for (x = 0; x < 12; ++x)
        if (channel(at(&f, 5 + x, 5 + y), 0) != r->atlas.cover[
            (img.region[1] + y) * r->atlas.width + img.region[0] + x]) ++bad;
    CHECK(bad == 0);
    nk_draw_image(paper(r), nk_rect(5, 5, 24, 38), &img, nk_rgb(255, 0, 0));
    show(r, black);
    CHECK(count_lit(&f) > 3 * n && (at(&f, 7, 12) & 0xFFFF) == 0);

    b = paper(r);
    none.region[2] = 0;
    foreign.handle.ptr = &called;
    nk_draw_image(b, nk_rect(5, 5, 24, 38), &none, white);
    nk_draw_image(b, nk_rect(5, 5, 24, 38), &foreign, white);
    nk_draw_image(b, nk_rect(5, 5, 0, 38), &img, white);
    nk_push_custom(b, nk_rect(0, 0, 9, 9), ignored, nk_handle_ptr(&called));
    show(r, black);
    CHECK(count_lit(&f) == 0 && !called);
    close_frame(r, &f);

    /* the cursor that Neuklear draws itself */
    f = frame_new(64, 64, 0, argb());
    r = open_frame(&f);
    nk_style_show_cursor(&r->ctx);
    nk_input_begin(&r->ctx);
    nk_input_motion(&r->ctx, 20, 20);
    nk_input_end(&r->ctx);
    paper(r);
    show(r, black);
    CHECK(count_lit(&f) == n);
    close_frame(r, &f);
}
