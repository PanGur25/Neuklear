/*
 * pixels.h - formats of the target, blending and clipping of single pixels.
 * Part of test_software.c.
 */

static void test_formats(void)
{
    struct frame f = frame_new(20, 10, 6, rgb565());
    struct nk_software_context *r = open_frame(&f);
    struct nk_command_buffer *b = paper(r);
    int x, y, same = 1;
    nk_fill_rect(b, nk_rect(0, 0, 5, 5), 0, nk_rgb(255, 0, 0));
    nk_fill_rect(b, nk_rect(5, 0, 5, 5), 0, white);
    show(r, black);
    CHECK(at(&f, 2, 2) == 0xF800);
    CHECK(at(&f, 7, 2) == 0xFFFF);
    CHECK(at(&f, 15, 7) == 0);
    /* blending white over white must not darken short channels */
    b = paper(r);
    nk_fill_rect(b, nk_rect(0, 0, 20, 10), 0, nk_rgba(255, 255, 255, 77));
    show(r, white);
    CHECK(at(&f, 3, 3) == 0xFFFF);
    close_frame(r, &f);

    f = frame_new(33, 17, 12, argb());
    r = open_frame(&f);
    paper(r);
    show(r, nk_rgba(30, 30, 30, 255));
    for (y = 0; y < f.h; ++y)
        for (x = 0; x < f.w; ++x) same = same && at(&f, x, y) == 0xFF1E1E1E;
    CHECK(same);
    close_frame(r, &f);

    f = frame_new(33, 17, 3, rgb332());
    r = open_frame(&f);
    b = paper(r);
    nk_fill_rect(b, nk_rect(0, 0, 9, 9), 0, nk_rgb(255, 0, 255));
    show(r, black);
    CHECK(at(&f, 8, 8) == 0xE3 && at(&f, 9, 9) == 0);
    close_frame(r, &f);

    CHECK(rfb_get(0xFFFF0000u, 0, 8) == 255); /* no such channel */
    CHECK(rfb_get(0xFFFFFF00u, 0, 0) == 0);   /* neighbours are masked */
}

/* Draws one half transparent white shape on black: each pixel of it has to
 * be blended exactly once, those at the edge with less than the color. */
static void draw_shape(struct nk_command_buffer *b, int kind, struct nk_color c)
{
    static const float star[] = {10,10, 80,70, 80,10, 10,70, 45,0};
    switch (kind) {
    case 0: nk_fill_rect(b, nk_rect(5, 5, 70, 50), 0, c); break;
    case 1: nk_fill_rect(b, nk_rect(5, 5, 70, 50), 15, c); break;
    case 2: nk_fill_rect(b, nk_rect(5, 5, 71, 51), 500, c); break;
    case 3: nk_stroke_rect(b, nk_rect(5, 5, 70, 50), 12, 1, c); break;
    case 4: nk_stroke_rect(b, nk_rect(5, 5, 70, 50), 12, 5, c); break;
    case 5: nk_stroke_rect(b, nk_rect(5, 5, 70, 50), 12, 20, c); break;
    case 6: nk_fill_circle(b, nk_rect(5, 5, 70, 50), c); break;
    case 7: nk_stroke_circle(b, nk_rect(5, 5, 70, 50), 4, c); break;
    case 8: nk_fill_arc(b, 45, 40, 30, 0.3f, 5.5f, c); break;
    case 9: nk_stroke_arc(b, 45, 40, 30, 0.3f, 5.5f, 1, c); break;
    case 10: nk_stroke_arc(b, 45, 40, 30, 0.3f, 5.5f, 6, c); break;
    case 11: nk_stroke_polygon(b, star, 5, 1, c); break;
    case 12: nk_stroke_polyline(b, star, 5, 7, c); break;
    case 13: nk_fill_polygon(b, star, 5, c); break;
    case 14: nk_stroke_curve(b, 5, 5, 90, 5, 5, 70, 90, 70, 3, c); break;
    case 15: nk_stroke_curve(b, 5, 5, 200, 70, -100, 70, 90, 5, 1, c); break;
    case 16: nk_stroke_line(b, 5, 5, 80, 40, 6, c); break;
    case 17: nk_stroke_triangle(b, 40, 5, 80, 70, 5, 60, 3, c); break;
    case 18: nk_fill_triangle(b, 40, 5, 80, 70, 5, 60, c); break;
    case 19: nk_stroke_line(b, 5, 5, 80, 40, 1, c); break;
    default: break;
    }
}
#define SHAPES 20

static void test_blending(void)
{
    struct frame f = frame_new(100, 80, 0, argb());
    struct nk_software_context *r = open_frame(&f);
    int kind, x, y;
    for (kind = 0; kind < SHAPES; ++kind) {
        int bad = 0, n = 0, full = 0;
        draw_shape(paper(r), kind, nk_rgba(255, 255, 255, 128));
        show(r, black);
        for (y = 0; y < f.h; ++y) for (x = 0; x < f.w; ++x) {
            const nk_uint p = at(&f, x, y);
            if (p == 0xFF000000u) continue;
            ++n;
            full += near_to(channel(p, 0), 128, 1);
            if ((p >> 24) != 255 || channel(p, 0) > 129 ||
                channel(p, 8) != channel(p, 0) ||
                channel(p, 16) != channel(p, 0)) ++bad;
        }
        if (bad || !n) printf("  shape %d: %d pixels, %d wrong\n", kind, n, bad);
        CHECK(!bad && n && full);
    }
    draw_shape(paper(r), 1, nk_rgba(255, 255, 255, 0));
    show(r, black);
    CHECK(count_lit(&f) == 0);
    close_frame(r, &f);
}

/* Number of 8-connected groups of lit pixels. */
static int pieces(const struct frame *f)
{
    static int stack[256 * 256];
    static nk_byte seen[256 * 256];
    int x, y, n = 0;
    memset(seen, 0, sizeof(seen));
    for (y = 0; y < f->h; ++y) for (x = 0; x < f->w; ++x) {
        int top = 0;
        if (!lit(f, x, y) || seen[y * 256 + x]) continue;
        ++n;
        seen[y * 256 + x] = 1;
        stack[top++] = y * 256 + x;
        while (top) {
            const int p = stack[--top];
            int i, j;
            for (j = -1; j <= 1; ++j) for (i = -1; i <= 1; ++i) {
                const int qx = p % 256 + i, qy = p / 256 + j;
                if (!lit(f, qx, qy) || seen[qy * 256 + qx]) continue;
                seen[qy * 256 + qx] = 1;
                stack[top++] = qy * 256 + qx;
            }
        }
    }
    return n;
}
