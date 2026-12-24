/*
 * text.h - text, turned text, and fonts that are replaced. Part of
 * test_software.c.
 */

static void test_text(void)
{
    struct frame f = frame_new(300, 60, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    const struct nk_user_font *font = r->ctx.style.font;
    const struct nk_font_glyph *g;
    static const char *const tails[] = {
        "abc\xD0", "abc\xE2\x82", "abc\xF0\x9F\x98", "\x80\x80\xFF\xFE",
        "\xC0\x80", "a\xED\xA0\x80z", "\xF8\x88\x80\x80\x80", "\xE2" "abc", ""};
    int i, x, y, bad = 0, sx, sy, one;

    printf("  atlas %d x %d\n", r->atlas.width, r->atlas.height);
    CHECK(r->atlas.width * r->atlas.height <= 512 * 512);
    nk_draw_text(paper(r), nk_rect(10, 10, 200, 20), "A", 1, font, black, white);
    show(r, black);
    one = count_lit(&f);
    g = nk_font_find_glyph((const struct nk_font*)font->userdata.ptr, 'A');
    sx = (int)(g->u0 * r->atlas.width + .5);
    sy = (int)(g->v0 * r->atlas.height + .5);
    for (y = 0; y < (int)(g->y1 - g->y0 + .5); ++y)
        for (x = 0; x < (int)(g->x1 - g->x0 + .5); ++x) {
            const int cover = r->atlas.cover[(sy + y) * r->atlas.width + sx + x];
            const int px = 10 + (int)floor(g->x0 + .5) + x;
            const int py = 10 + (int)floor(g->y0 + .5) + y;
            if (channel(at(&f, px, py), 0) != cover) ++bad;
        }
    CHECK(one > 0 && bad == 0);

    /* half transparent text: coverage times alpha */
    nk_draw_text(paper(r), nk_rect(10, 10, 200, 20), "A", 1, font, black,
        nk_rgba(255, 255, 255, 128));
    show(r, black);
    for (bad = 0, y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x)
        if (channel(at(&f, x, y), 0) > 129) ++bad;
    CHECK(bad == 0 && count_lit(&f) > 0);

    { /* another height scales the glyphs */
        struct nk_user_font twice = *font;
        int bottom = 0;
        twice.height *= 2;
        nk_draw_text(paper(r), nk_rect(10, 10, 200, 40), "AAA", 3, &twice, black, white);
        show(r, black);
        for (y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x)
            if (lit(&f, x, y)) bottom = y;
        CHECK(count_lit(&f) > 8 * one && bottom > 10 + 13 && bottom < 10 + 26);
    }

    /* Commands in blocks of the exact size: a sanitizer sees any overrun. */
    for (i = 0; i < (int)(sizeof(tails) / sizeof(tails[0])); ++i) {
        const size_t length = strlen(tails[i]);
        const size_t head = (size_t)&((struct nk_command_text*)0)->string;
        struct nk_command_text *t =
            (struct nk_command_text*)malloc(head + length + !length);
        struct rfb_canvas cv;
        memset(&cv, 0, sizeof(cv));
        cv.to = r->target; cv.atlas = r->atlas;
        cv.clip = rfb_box(0, 0, f.w, f.h);
        memset(t, 0, head);
        t->header.type = NK_COMMAND_TEXT;
        t->font = font; t->foreground = white;
        t->height = font->height; t->length = (int)length;
        memcpy(t->string, tails[i], length);
        rfb_execute(&cv, &t->header);
        free(t);
    }
    CHECK(guards_ok(&f));
    close_frame(r, &f);
}

/* Turned text has to be the level text, turned pixel by pixel. */
static void test_turned_text(void)
{
    struct frame level = frame_new(120, 40, 0, argb());
    struct frame up = frame_new(40, 120, 0, argb());
    struct frame down = frame_new(40, 120, 0, argb());
    int x, y, scale;
    for (scale = 1; scale <= 2; ++scale) {
        struct frame *all[3];
        int i, bad = 0;
        all[0] = &level; all[1] = &up; all[2] = &down;
        for (i = 0; i < 3; ++i) {
            struct nk_software_context *r = open_frame(all[i]);
            struct nk_user_font font = *r->ctx.style.font;
            struct nk_rect place = nk_rect(8, 5, 104, 30);
            font.height *= (float)scale;
            CHECK(r->ctx.turns_text);
            if (i) place = nk_rect(5, 8, 30, 104);
            nk_draw_text_turned(paper(r), place, "Agj, Wy", 7, &font, black, white,
                (enum nk_text_turn)i);
            show(r, black);
            CHECK(guards_ok(all[i]));
            nk_software_shutdown(r);
        }
        for (y = 0; y < 40; ++y) for (x = 0; x < 120; ++x) {
            bad += at(&level, x, y) != at(&up, y, 119 - x);
            bad += at(&level, x, y) != at(&down, 39 - y, x);
        }
        CHECK(!bad && count_lit(&level) > 100);
    }
    free(level.block); free(up.block); free(down.block);
}
