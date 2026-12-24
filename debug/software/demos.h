/*
 * demos.h - all demos with random clicks. Part of test_software.c.
 */

static void save_ppm(const struct frame *f, const char *dir, const char *name)
{
    char path[512];
    FILE *out;
    int x, y;
    sprintf(path, "%.400s/%s.ppm", dir, name);
    out = fopen(path, "wb");
    CHECK(out != 0);
    if (!out) return;
    fprintf(out, "P6\n%d %d\n255\n", f->w, f->h);
    for (y = 0; y < f->h; ++y) for (x = 0; x < f->w; ++x) {
        const nk_uint p = at(f, x, y);
        fputc((int)rfb_get(p, f->pl.rshift, f->pl.rloss), out);
        fputc((int)rfb_get(p, f->pl.gshift, f->pl.gloss), out);
        fputc((int)rfb_get(p, f->pl.bshift, f->pl.bloss), out);
    }
    fclose(out);
}

static void run_demo(struct nk_context *ctx, int which)
{
    if (which == 0) overview(ctx);
    if (which == 1) calculator(ctx);
    if (which == 2) canvas(ctx);
    if (which == 3) style_configurator(ctx);
    if (which == 4) node_editor(ctx);
}

/* Random clicks open trees, menus and popups of all demos. */
static void test_demos(const char *dir)
{
    static const char *const names[] =
        {"overview", "calculator", "canvas", "configurator", "node_editor"};
    int which, format_no, i;
    dice_state = 12345;
    for (which = 0; which < 5; ++which)
    for (format_no = 0; format_no < 2; ++format_no) {
        struct frame f = frame_new(900, 700, 16, format_no ? rgb565() : argb());
        struct nk_software_context *r = nk_software_init(f.pixels, 0,
            (unsigned)f.w, (unsigned)f.h, (unsigned)f.pitch, f.pl);
        int first;
        CHECK(r != 0);
        if (!r) return;
        for (i = 0; i < 400; ++i) {
            run_demo(&r->ctx, which);
            nk_software_render(r, nk_rgb(30, 30, 30), 1);
            if (i == 2) {
                char name[64];
                sprintf(name, "%s%s", names[which], format_no ? "_565" : "");
                first = rfb_get(at(&f, 899, 699), f.pl.rshift, f.pl.rloss) > 20;
                CHECK(first);
                if (dir) save_ppm(&f, dir, name);
            }
            nk_input_begin(&r->ctx);
            if (i > 2) {
                const int x = (int)(dice() % 600), y = 45 + (int)(dice() % 650);
                nk_input_motion(&r->ctx, x, y);
                nk_input_button(&r->ctx, NK_BUTTON_LEFT, x, y, i & 1);
                if (dice() % 4 == 0)
                    nk_input_scroll(&r->ctx, nk_vec2(0, (float)(dice() % 7) - 3));
                if (dice() % 4 == 0) nk_input_char(&r->ctx, 'x');
            }
            nk_input_end(&r->ctx);
        }
        if (dir && !format_no) {
            char name[64];
            sprintf(name, "%s_clicked", names[which]);
            save_ppm(&f, dir, name);
        }
        close_frame(r, &f);
    }
}
