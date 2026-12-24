/*
 * program.h - size, fonts, node editor, start and end of the renderer. Part of
 * test_software.c.
 */

static void test_resize(void)
{
    struct frame f = frame_new(64, 64, 0, argb());
    struct frame small = frame_new(10, 7, 6, rgb565());
    struct frame large = frame_new(300, 200, 20, argb());
    struct nk_software_context *r = open_frame(&f);
    nk_software_resize_fb(r, small.pixels, 10, 7, (unsigned)small.pitch, small.pl);
    CHECK(r->ctx.display_bounds.w == 10 && r->ctx.display_bounds.h == 7);
    nk_fill_rect(paper(r), nk_rect(0, 0, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&small) == 70 && guards_ok(&small));
    nk_software_resize_fb(r, large.pixels, 300, 200, (unsigned)large.pitch, large.pl);
    nk_fill_rect(paper(r), nk_rect(0, 0, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&large) == 300 * 200 && guards_ok(&large));
    nk_software_resize_fb(r, 0, 300, 200, 1200, argb()); /* must not crash */
    nk_fill_rect(paper(r), nk_rect(0, 0, 500, 500), 0, white);
    show(r, black);
    nk_software_resize_fb(r, large.pixels, 0, 0, 0, argb());
    show((paper(r), r), black);
    close_frame(r, &f);
    free(small.block);
    CHECK(guards_ok(&large));
    free(large.block);
}

/* The font can be replaced; a failure keeps the one before. */
static void test_set_font(void)
{
    static const char not_a_font[64] = "this is only text";
    struct frame f = frame_new(120, 40, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    const struct nk_user_font *before;
    int i;
    nk_software_set_font(r, 0, 0, 20);
    CHECK(r->ctx.style.font->height == 20);
    nk_draw_text(paper(r), nk_rect(0, 0, 120, 30), "Text", 4,
        r->ctx.style.font, black, white);
    show(r, black);
    CHECK(count_lit(&f) > 50);

    before = r->ctx.style.font;
    CHECK(!nk_software_set_font(r, not_a_font, sizeof(not_a_font), 13));
    CHECK(!nk_software_set_font(r, not_a_font, 3, 13));
    CHECK(!nk_software_set_font(r, 0, 0, 0));
    CHECK(!nk_software_set_font(r, 0, 0, 1000)); /* too large a picture */
    CHECK(!nk_software_set_font(0, 0, 0, 13));
    quiet_asserts = 1;
    for (i = 0; i < 5000; ++i) { /* memory runs out a little later each time */
        int ok;
        fail_after = i;
        ok = nk_software_set_font(r, 0, 0, 13);
        fail_after = -1;
        if (ok) break;
        CHECK(r->ctx.style.font == before);
    }
    quiet_asserts = 0;
    CHECK(i > 0 && i < 5000);
    CHECK(r->ctx.style.font->height == 13);
    close_frame(r, &f);
}

/* Nodes that nobody touches stay where they are and follow a drag exactly. */
static void test_node_editor(void)
{
    struct frame f = frame_new(900, 700, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_context *ctx = &r->ctx;
    struct nk_rect start = {0, 0, 0, 0}, now;
    int i;
    ctx->style.window.group_padding = nk_vec2(4, 4);
    for (i = 0; i < 60; ++i) {
        nk_input_begin(ctx);
        nk_input_motion(ctx, 890, 690);
        nk_input_end(ctx);
        node_editor(ctx);
        nk_software_render(r, black, 1);
        if (i == 0) start = node_demo.editor.nodes[0].bounds;
    }
    now = node_demo.editor.nodes[0].bounds;
    CHECK(now.x == start.x && now.y == start.y);
    CHECK(now.w == start.w && now.h == start.h);
    CHECK(start.x == 40 && start.y == 10 && start.w == 180 && start.h == 220);

    /* take the first node by its title and move it by 30, 20 */
    for (i = 0; i < 6; ++i) {
        const struct nk_rect w = nk_window_find(ctx, "NodeEdit")->bounds;
        const int x = (int)(w.x + start.x) + 60, y = (int)(w.y + start.y) + 45;
        nk_input_begin(ctx);
        nk_input_motion(ctx, i < 3 ? x : x + 30, i < 3 ? y : y + 20);
        if (i == 1) nk_input_button(ctx, NK_BUTTON_LEFT, x, y, 1);
        if (i == 5) nk_input_button(ctx, NK_BUTTON_LEFT, x + 30, y + 20, 0);
        nk_input_end(ctx);
        node_editor(ctx);
        nk_software_render(r, black, 1);
    }
    now = node_demo.editor.nodes[0].bounds;
    CHECK(now.x == start.x + 30 && now.y == start.y + 20);
    CHECK(now.w == start.w && now.h == start.h);
    close_frame(r, &f);
}

static void test_lifetime(void)
{
    struct frame f = frame_new(32, 32, 0, argb());
    struct nk_software_context *r;
    const long before = live_blocks;
    long n;
    int i;
    for (i = 0; i < 1000; ++i) {
        r = nk_software_init(f.pixels, 0, 32, 32, 128, f.pl);
        if (!r) break;
        nk_software_shutdown(r);
    }
    CHECK(i == 1000);
    CHECK(live_blocks == before);
    nk_software_shutdown(0);
    CHECK(!nk_software_init(0, 0, 32, 32, 128, f.pl));
    f.pl.bytesPerPixel = 3;
    CHECK(!nk_software_init(f.pixels, 0, 32, 32, 128, f.pl));
    f.pl.bytesPerPixel = 0;
    CHECK(!nk_software_init(f.pixels, 0, 32, 32, 128, f.pl));
    CHECK(live_blocks == before);

    /* let each allocation of init fail in turn */
    f.pl.bytesPerPixel = 4;
    quiet_asserts = 1;
    for (n = 0; n < 5000; ++n) {
        fail_after = n;
        r = nk_software_init(f.pixels, 0, 32, 32, 128, f.pl);
        fail_after = -1;
        if (r) break;
        if (live_blocks != before) {
            printf("  %ld blocks left when allocation %ld fails\n",
                live_blocks - before, n + 1);
            CHECK(!"leak");
            live_blocks = before;
        }
    }
    quiet_asserts = 0;
    CHECK(r != 0 && n > 3);
    nk_software_shutdown(r);
    CHECK(guards_ok(&f));
    free(f.block);
}
