/*
 * shapes.h - every shape, and the clipping of shapes. Part of test_software.c.
 */

static void test_rects_and_lines(void)
{
    struct frame f = frame_new(80, 80, 8, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b = paper(r);
    int x, y, t, n;

    nk_fill_rect(b, nk_rect(7, 9, 10, 5), 0, white);
    show(r, black);
    CHECK(count_lit(&f) == 50);
    CHECK(lit(&f, 7, 9) && lit(&f, 16, 13) && !lit(&f, 17, 13) && !lit(&f, 16, 14));

    for (t = 1; t <= 6; ++t) {
        b = paper(r);
        nk_stroke_rect(b, nk_rect(10, 10, 30, 20), 0, (float)t, white);
        show(r, black);
        CHECK(count_lit(&f) == 30 * 20 - rfb_max(30 - 2*t, 0) * rfb_max(20 - 2*t, 0));
        CHECK(lit(&f, 10, 10) && lit(&f, 39, 29) && !lit(&f, 40, 29));

        /* length zero is a dot, straight lines have the exact width */
        b = paper(r);
        nk_stroke_line(b, 40, 40, 40, 40, (float)t, white);
        show(r, black);
        n = count_lit(&f);
        CHECK(n >= t && n <= t * t && (t > 3 || n == t * t));
        b = paper(r);
        nk_stroke_line(b, 10, 40, 60, 40, (float)t, white);
        show(r, black);
        for (n = 0, y = 0; y < f.h; ++y) n += lit(&f, 35, y);
        CHECK(n == t && lit(&f, 10, 40) && lit(&f, 60, 40 - !(t & 1)));
    }

    /* thin lines in all directions: whole, and as much ink as they are long */
    for (y = 0; y <= 60; y += 3) for (x = 0; x <= 60; x += 3) {
        const double length = sqrt((x - 30.) * (x - 30) + (y - 30.) * (y - 30));
        b = paper(r);
        nk_stroke_line(b, 30, 30, (float)x, (float)y, 1, white);
        show(r, black);
        if (pieces(&f) != 1 || !lit(&f, 30, 30) || !lit(&f, x, y) ||
            fabs(ink(&f) - length - 0.8) > 0.4 + length * 0.14) {
            printf("  line to %d,%d: %g for %g\n", x, y, ink(&f), length);
            CHECK(!"thin line");
        }
    }
    close_frame(r, &f);
}

/* Fractions of a pixel arrive in the picture. */
static void test_fractions(void)
{
    struct frame f = frame_new(40, 40, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    float v[8];
    int i, x, y, grey = 0;
    for (i = 0; i <= 8; ++i) {
        const float part = (float)i / 8;
        v[0] = 10; v[1] = 10; v[2] = 20 + part; v[3] = 10;
        v[4] = 20 + part; v[5] = 20; v[6] = 10; v[7] = 20;
        nk_fill_polygon(paper(r), v, 4, white);
        show(r, black);
        CHECK(fabs(ink(&f) - (100 + 10 * part)) < 0.2);
        CHECK(near_to(channel(at(&f, 20, 15), 0), (int)(part * 255), 1));
        CHECK(at(&f, 10, 10) == 0xFFFFFFFFu && !lit(&f, 9, 10));
    }
    /* upright and level lines stay sharp wherever they are */
    nk_stroke_line(paper(r), 5.6f, 7.7f, 30.2f, 7.7f, 1, white);
    show(r, black);
    CHECK(count_lit(&f) == 26 && ink(&f) == 26 && lit(&f, 5, 7) && lit(&f, 30, 7));
    /* a slanted edge has pixels in between */
    nk_fill_triangle(paper(r), 5, 5, 35, 12, 9, 33, white);
    show(r, black);
    for (y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x)
        grey += lit(&f, x, y) && channel(at(&f, x, y), 0) != 255;
    CHECK(grey > 40);
    CHECK(fabs(ink(&f) - 406) < 1.5);
    close_frame(r, &f);
}

static void test_ellipses(void)
{
    struct frame f = frame_new(70, 70, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    static nk_byte solid[70 * 70];
    int w, h, x, y, bad = 0;
    for (h = 1; h <= 64; ++h) for (w = 1; w <= 64; ++w) {
        const double area = 3.14159265 * w * h / 4;
        int outline;
        for (outline = 0; outline < 2; ++outline) {
            struct nk_command_buffer *b = paper(r);
            const struct nk_rect where = nk_rect(3, 3, (float)w, (float)h);
            if (outline) nk_stroke_circle(b, where, 1, white);
            else nk_fill_circle(b, where, white);
            show(r, black);
            if (pieces(&f) != 1) ++bad;
            if (!outline && w > 3 && h > 3 &&
                fabs(ink(&f) - area) > 1 + area * 0.04) {
                printf("  %d x %d: %g for %g\n", w, h, ink(&f), area);
                ++bad;
            }
            for (y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x) {
                const int in = x >= 3 && y >= 3 && x < 3 + w && y < 3 + h;
                const int on = channel(at(&f, x, y), 0);
                if (on && !in) ++bad;
                if (in && on != channel(at(&f, 5 + w - x, y), 0)) ++bad;
                if (in && on != channel(at(&f, x, 5 + h - y), 0)) ++bad;
                if (!outline) solid[y * 70 + x] = (nk_byte)on;
                else if (on > solid[y * 70 + x]) ++bad; /* never outside */
            }
        }
        if (w == 1 && h == 1) CHECK(count_lit(&f) == 1);
    }
    CHECK(bad == 0);
    close_frame(r, &f);
}

static void test_gradient(void)
{
    struct frame f = frame_new(60, 40, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b = paper(r);
    const struct nk_color lt = nk_rgb(255,0,0), rt = nk_rgb(0,255,0);
    const struct nk_color rb = nk_rgb(0,0,255), lb = nk_rgb(255,255,0);
    nk_uint mid;
    nk_fill_rect_multi_color(b, nk_rect(5, 5, 51, 31), lt, rt, rb, lb);
    show(r, black);
    CHECK(at(&f, 5, 5) == 0xFFFF0000u);
    CHECK(at(&f, 55, 5) == 0xFF00FF00u);
    CHECK(at(&f, 55, 35) == 0xFF0000FFu);
    CHECK(at(&f, 5, 35) == 0xFFFFFF00u);
    mid = at(&f, 30, 20);
    CHECK(near_to(channel(mid, 16), 128, 1) && near_to(channel(mid, 8), 128, 1)
        && near_to(channel(mid, 0), 64, 1));
    b = paper(r); /* alpha is interpolated too */
    nk_fill_rect_multi_color(b, nk_rect(0, 0, 51, 10), nk_rgba(255,255,255,0),
        white, white, nk_rgba(255,255,255,0));
    show(r, black);
    CHECK(!lit(&f, 0, 5) && near_to(channel(at(&f, 25, 5), 0), 128, 1));
    CHECK(at(&f, 50, 5) == 0xFFFFFFFFu);
    b = paper(r);
    nk_fill_rect_multi_color(b, nk_rect(0, 0, 1, 1), lt, rt, rb, lb);
    show(r, black);
    CHECK(count_lit(&f) == 1 && at(&f, 0, 0) == 0xFFFF0000u);
    close_frame(r, &f);
}

static void test_sectors(void)
{
    struct frame f = frame_new(100, 100, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    int x, y, bad = 0;
    double error;
    nk_fill_arc(paper(r), 50, 50, 40, 0, NK_PI / 2, white);
    show(r, black);
    for (y = 0; y < 100; ++y) for (x = 0; x < 100; ++x)
        if (lit(&f, x, y) && (x < 50 || y < 50)) ++bad;
    CHECK(bad == 0);
    error = ink(&f) - 3.14159 * 40 * 40 / 4;
    CHECK(fabs(error) < 5);
    CHECK(lit(&f, 50, 50) && lit(&f, 88, 50) && lit(&f, 50, 88));

    nk_fill_arc(paper(r), 50, 50, 40, 0, 2 * NK_PI, white);
    show(r, black);
    error = ink(&f) - 3.14159 * 40 * 40;
    CHECK(fabs(error) < 15);

    nk_stroke_arc(paper(r), 50, 50, 40, 0, NK_PI / 2, 1, white);
    show(r, black);
    CHECK(pieces(&f) == 1);
    CHECK(lit(&f, 70, 50) && lit(&f, 50, 70) && lit(&f, 90, 50));
    CHECK(lit(&f, 78, 78) && !lit(&f, 30, 50) && !lit(&f, 60, 60));
    close_frame(r, &f);
}

static void test_polygons_and_curves(void)
{
    struct frame f = frame_new(200, 200, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    static float big[2 * 20000];
    float v[200];
    int i, x, y, bad = 0;
    double s;

    for (i = 0; i < 100; ++i) {
        v[2*i] = (float)(100 + 90 * cos(i * 6.2831853 / 100));
        v[2*i+1] = (float)(100 + 90 * sin(i * 6.2831853 / 100));
    }
    nk_fill_polygon(paper(r), v, 100, white);
    show(r, black);
    for (y = 0; y < 200; ++y) for (x = 0; x < 200; ++x) {
        const double d = sqrt((x+.5-100)*(x+.5-100) + (y+.5-100)*(y+.5-100));
        if ((d < 88 && !lit(&f, x, y)) || (d > 92 && lit(&f, x, y))) ++bad;
    }
    CHECK(bad == 0);

    for (i = 0; i < 5; ++i) { /* pentagram: its heart is outside */
        v[2*i] = (float)(100 + 90 * sin(i * 2 * 6.2831853 / 5));
        v[2*i+1] = (float)(100 - 90 * cos(i * 2 * 6.2831853 / 5));
    }
    nk_fill_polygon(paper(r), v, 5, white);
    show(r, black);
    CHECK(!lit(&f, 100, 100) && lit(&f, 100, 30) && !lit(&f, 20, 180));

    for (i = 0; i < 20000; ++i) { /* far more points than any fixed table */
        big[2*i] = (float)(i / 100);
        big[2*i+1] = (float)((i & 1) ? 150 : 50);
    }
    big[2*19998] = 199; big[2*19998+1] = 199;
    big[2*19999] = 0; big[2*19999+1] = 199;
    nk_fill_polygon(paper(r), big, 20000, white);
    show(r, black);
    CHECK(lit(&f, 100, 180));

    { /* curve: every exact point is near a pixel and the line is whole */
        nk_stroke_curve(paper(r), 10, 10, 250, 20, -60, 150, 190, 190, 1, white);
        show(r, black);
        CHECK(pieces(&f) == 1);
        for (bad = 0, s = 0; s <= 1; s += 0.001) {
            const double q = 1 - s;
            const double px = q*q*q*10 + 3*q*q*s*250 - 3*q*s*s*60 + s*s*s*190;
            const double py = q*q*q*10 + 3*q*q*s*20 + 3*q*s*s*150 + s*s*s*190;
            double best = 1e9;
            for (y = (int)py - 2; y <= (int)py + 2; ++y)
                for (x = (int)px - 2; x <= (int)px + 2; ++x)
                    if (lit(&f, x, y)) {
                        const double d = sqrt((x-px)*(x-px) + (y-py)*(y-py));
                        if (d < best) best = d;
                    }
            if (best > 1) ++bad;
        }
        CHECK(bad == 0);
    }
    close_frame(r, &f);
}

static void test_fill_matches_outline(void)
{
    struct frame f = frame_new(100, 100, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    static nk_byte solid[100 * 100];
    int i, x, y, dx, dy, bad = 0;
    for (i = 0; i <= 25; ++i) {
        nk_fill_rect(paper(r), nk_rect(10, 10, 60, 45), (float)i, white);
        show(r, black);
        for (y = 0; y < 100; ++y) for (x = 0; x < 100; ++x)
            solid[y * 100 + x] = (nk_byte)channel(at(&f, x, y), 0);
        nk_stroke_rect(paper(r), nk_rect(10, 10, 60, 45), (float)i, 1, white);
        show(r, black);
        CHECK(pieces(&f) == 1);
        for (y = 1; y < 99; ++y) for (x = 1; x < 99; ++x) {
            const int on = channel(at(&f, x, y), 0);
            int edge = 0;
            for (dy = -1; dy <= 1; ++dy) for (dx = -1; dx <= 1; ++dx)
                if (solid[(y + dy) * 100 + x + dx] != 255) edge = 1;
            if (on > solid[y * 100 + x]) ++bad;
            if (on > 60 && !edge) ++bad;
        }
    }
    CHECK(bad == 0);
    close_frame(r, &f);
}

static void test_clipping(void)
{
    struct frame f = frame_new(100, 80, 4, argb());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b;
    int kind, x, y, bad = 0;
    for (kind = 0; kind < SHAPES; ++kind) {
        static nk_uint whole[100 * 80];
        draw_shape(paper(r), kind, white);
        show(r, black);
        for (y = 0; y < 80; ++y) for (x = 0; x < 100; ++x)
            whole[y * 100 + x] = at(&f, x, y);
        b = paper(r);
        nk_push_scissor(b, nk_rect(20, 15, 40, 33));
        draw_shape(b, kind, white);
        show(r, black);
        for (y = 0; y < 80; ++y) for (x = 0; x < 100; ++x) {
            const int in = x >= 20 && x < 60 && y >= 15 && y < 48;
            if (at(&f, x, y) != (in ? whole[y * 100 + x] : 0xFF000000u)) ++bad;
        }
    }
    CHECK(bad == 0);
    b = paper(r); /* scissors that begin left of and above the frame */
    nk_push_scissor(b, nk_rect(-10, -10, 15, 14));
    nk_fill_rect(b, nk_rect(-50, -50, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&f) == 5 * 4);
    b = paper(r);
    nk_push_scissor(b, nk_rect(50, 50, 0, 0));
    nk_fill_rect(b, nk_rect(-50, -50, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&f) == 0);
    /* that scissor must not survive into the next frame: feed a command
     * buffer without the scissor Neuklear itself puts at the beginning */
    {
        struct rfb_canvas cv;
        memset(&cv, 0, sizeof(cv));
        cv.to = r->target; cv.atlas = r->atlas;
        cv.clip = rfb_box(0, 0, 0, 0);
        nk_software_render(r, white, 1);
        CHECK(count_lit(&f) == 100 * 80);
        nk_software_render(r, black, 0); /* no clearing: the content stays */
        CHECK(count_lit(&f) == 100 * 80);
        NK_UNUSED(cv);
    }
    b = paper(r);
    nk_fill_rect(b, nk_rect(-50, -50, 500, 500), 0, white);
    show(r, black);
    CHECK(count_lit(&f) == 100 * 80);
    close_frame(r, &f);
}
