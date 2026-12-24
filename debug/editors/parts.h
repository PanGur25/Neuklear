/*
 * parts.h - what the editors share: zoom, rows of colors, curves. Part of
 * test_editors.c.
 */

/* ----------------------------------------------------------------- zoom slider */

static struct nk_zoom_slider slider;
static nk_bool upright;
static void build_slider(void)
{
    if (upright) place(100, 100, 20, 240);
    else place(100, 100, 240, 20); /* two ends of 20 and 200 for the whole */
    if (upright) nk_zoom_slider_vertical(&ctx, &slider);
    else nk_zoom_slider_horizontal(&ctx, &slider);
    nk_layout_space_end(&ctx);
}
static void slide(float from, float to)
{
    if (upright) drag(110, 100 + from, 110, 100 + to, LEFT);
    else drag(100 + from, 110, 100 + to, 110, LEFT);
}
static void test_slider(void)
{
    build = build_slider;
    for (upright = 0; upright < 2; ++upright) {
        nk_zoom_slider_init(&slider);
        CHECK(slider.begin == 0 && slider.end == 1);
        slide(10, 60);
        CHECK(NEAR(slider.begin, 0.25) && slider.end == 1);
        slide(230, 180);
        CHECK(NEAR(slider.begin, 0.25) && NEAR(slider.end, 0.75));
        slide(120, 140); /* the middle */
        CHECK(NEAR(slider.begin, 0.35) && NEAR(slider.end, 0.85));
        slide(140, 600); /* stops at the end and keeps its size */
        CHECK(NEAR(slider.begin, 0.5) && NEAR(slider.end, 1));
        slide(230, -500); /* the ends do not pass each other */
        CHECK(NEAR(slider.end - slider.begin, slider.smallest));
        slider.begin = 0.5f;
        slider.end = 1;
        if (upright) click(110, 160, 0); else click(160, 110, 0); /* beside it */
        CHECK(slider.begin == 0 && NEAR(slider.end, 0.5));
        if (upright) double_click(110, 150); else double_click(150, 110);
        CHECK(slider.begin == 0 && slider.end == 1);

        slider.begin = 0.4f;
        slider.end = 0.6f;
        focus_first();
        press_key(NK_KEY_ENTER);
        press_key(upright ? NK_KEY_DOWN : NK_KEY_RIGHT);
        CHECK(NEAR(slider.begin, 0.42) && NEAR(slider.end, 0.62));
        press_key(upright ? NK_KEY_RIGHT : NK_KEY_DOWN);
        CHECK(NEAR(slider.end - slider.begin, 0.18));
        press_key(NK_KEY_ENTER);
        press_key(upright ? NK_KEY_DOWN : NK_KEY_RIGHT);
        CHECK(NEAR(slider.end - slider.begin, 0.18) && NEAR(slider.begin, 0.43));
    }
}

/* ------------------------------------------------------------------- color row */

static struct nk_color color;
static nk_bool color_changed;
static void build_color(void) { color_changed = nk_color_row(&ctx, "Color", &color); }
static void test_color(void)
{
    build = build_color;
    color = nk_rgba(10, 20, 30, 40);
    go(899, 899, 0);
    CHECK(!color_changed && color.r == 10 && color.g == 20 && color.b == 30 && color.a == 40);
    drag(60, 10, 80, 10, LEFT); /* on the first number */
    CHECK(color.r > 10 && color.g == 20 && color.b == 30 && color.a == 40);
}

/* ---------------------------------------------------------------------- curves */

static struct nk_curve curves[2];
static struct nk_curve_editor curve_editor;
static nk_bool curve_changed;
static void build_curves(void)
{
    place(100, 100, 400, 200); /* 0 to 100 and 0 to 1 */
    curve_changed |= nk_curve_editor_show(&ctx, &curve_editor, curves, 2);
    nk_layout_space_end(&ctx);
}
static float curve_x(float x) { return 100 + ctx.style.window.padding.x + x * 4; }
static float curve_y(float y) { return 300 + ctx.style.window.padding.y - y * 200; }

static void reset_curves(void)
{
    nk_curve_init(&curves[0], "A", nk_rgb(255, 0, 0), NK_CURVE_LINEAR);
    nk_curve_init(&curves[1], "B", nk_rgb(0, 255, 0), NK_CURVE_SMOOTH);
    nk_curve_add(&curves[0], nk_vec2(50, 0.5f));
    nk_curve_add(&curves[0], nk_vec2(10, 0.1f));
    nk_curve_add(&curves[0], nk_vec2(90, 0.9f));
    nk_curve_add(&curves[1], nk_vec2(20, 0.8f));
    nk_curve_add(&curves[1], nk_vec2(80, 0.8f));
    nk_curve_editor_init(&curve_editor);
    curve_editor.high = nk_vec2(100, 1);
    curve_changed = nk_false;
}
static void test_curve_values(void)
{
    static struct nk_curve c;
    int i;
    nk_curve_init(&c, "a name that is much longer than its place", nk_rgb(0, 0, 0), NK_CURVE_LINEAR);
    CHECK(strlen(c.name) == sizeof(c.name) - 1);
    CHECK(nk_curve_value(&c, 5) == 0);
    CHECK(nk_curve_add(&c, nk_vec2(10, 2)) == 0);
    CHECK(nk_curve_value(&c, 5) == 2 && nk_curve_value(&c, 15) == 2);
    CHECK(nk_curve_add(&c, nk_vec2(0, 0)) == 0 && nk_curve_add(&c, nk_vec2(20, 0)) == 2);
    CHECK(NEAR(nk_curve_value(&c, 5), 1) && NEAR(nk_curve_value(&c, 10), 2));
    CHECK(NEAR(nk_curve_value(&c, 15), 1) && nk_curve_value(&c, 99) == 0);
    c.kind = NK_CURVE_STEP;
    CHECK(nk_curve_value(&c, 9.9f) == 0 && nk_curve_value(&c, 10) == 2);
    c.kind = NK_CURVE_SMOOTH;
    CHECK(NEAR(nk_curve_value(&c, 5), 1) && nk_curve_value(&c, 1) < 0.1f);
    nk_curve_remove(&c, 1);
    nk_curve_remove(&c, 7);
    nk_curve_remove(&c, -1);
    CHECK(c.count == 2 && c.points[1].x == 20);
    for (i = 0; i < 100; ++i) nk_curve_add(&c, nk_vec2(5, 5));
    CHECK(c.count == NK_CURVE_POINTS && nk_curve_add(&c, nk_vec2(5, 5)) == -1);
    CHECK(nk_curve_value(&c, 5) == 5); /* many at the same place */
}
static void test_curves(void)
{
    build = build_curves;
    reset_curves();
    CHECK(curves[0].points[0].x == 10 && curves[0].points[2].x == 90);
    drag(curve_x(50), curve_y(0.5f), curve_x(60), curve_y(0.7f), LEFT);
    CHECK(curve_changed && NEAR(curves[0].points[1].x, 60) && NEAR(curves[0].points[1].y, 0.7));
    drag(curve_x(60), curve_y(0.7f), curve_x(100), curve_y(0.7f), LEFT);
    CHECK(NEAR(curves[0].points[1].x, 90)); /* not past the next one */
    CHECK(curves[0].count == 3 && curves[1].count == 2 && curves[1].points[0].x == 20);

    /* a new point goes into the curve that is nearest */
    reset_curves();
    double_click(curve_x(60), curve_y(0.78f));
    CHECK(curves[1].count == 3 && NEAR(curves[1].points[1].x, 60));
    double_click(curve_x(30), curve_y(0.32f));
    CHECK(curves[0].count == 4 && NEAR(curves[0].points[1].x, 30));

    /* a box around two points, then both are moved, then removed */
    reset_curves();
    drag(curve_x(5), curve_y(0.99f), curve_x(85), curve_y(0.75f), LEFT);
    CHECK(curve_editor.chosen_count == 2);
    drag(curve_x(20), curve_y(0.8f), curve_x(25), curve_y(0.6f), LEFT);
    CHECK(NEAR(curves[1].points[0].x, 25) && NEAR(curves[1].points[1].x, 85));
    CHECK(NEAR(curves[1].points[1].y, 0.6) && NEAR(curves[0].points[0].x, 10));
    press_key(NK_KEY_DEL);
    CHECK(curves[1].count == 0 && curves[0].count == 3 && curve_editor.chosen_count == 0);

    /* Shift takes a point more or less */
    reset_curves();
    click(curve_x(10), curve_y(0.1f), 0);
    click(curve_x(50), curve_y(0.5f), SHIFT);
    CHECK(curve_editor.chosen_count == 2);
    click(curve_x(10), curve_y(0.1f), SHIFT);
    CHECK(curve_editor.chosen_count == 1 && curve_editor.chosen[0].point == 1);

    /* steps and limits */
    reset_curves();
    curve_editor.step = nk_vec2(5, 0);
    curve_editor.most = nk_vec2(100, 1);
    drag(curve_x(50), curve_y(0.5f), curve_x(58), curve_y(2), LEFT);
    CHECK(curves[0].points[1].x == 60 && curves[0].points[1].y == 1);

    /* the view: what is under the mouse stays there */
    reset_curves();
    go(curve_x(25), curve_y(0.5f), 0);
    frame_with(0, NK_KEY_NONE, 3);
    CHECK(curve_editor.low.x > 0 && curve_editor.high.x < 100);
    CHECK(NEAR(curve_editor.low.x + 0.25 * (curve_editor.high.x - curve_editor.low.x), 25));
    reset_curves();
    drag(curve_x(20), curve_y(0.5f), curve_x(30), curve_y(0.4f), MIDDLE);
    CHECK(NEAR(curve_editor.low.x, -10) && NEAR(curve_editor.high.y, 1.1));
    nk_curve_editor_fit(&curve_editor, curves, 2);
    CHECK(curve_editor.low.x < 10 && curve_editor.high.x > 90 && curve_editor.low.y < 0.1f);

    /* only the keyboard: choose a point, go to the next one, move it, remove it */
    reset_curves();
    focus_first();
    press_key(NK_KEY_ENTER);
    CHECK(curve_editor.chosen_count == 1 && curve_editor.chosen[0].point == 0);
    frame_with(SHIFT, NK_KEY_RIGHT, 0);
    CHECK(curve_editor.chosen_count == 1 && curve_editor.chosen[0].point == 1);
    press_key(NK_KEY_RIGHT);
    CHECK(curves[0].points[1].x > 50.5f && NEAR(curves[0].points[1].y, 0.5));
    press_key(NK_KEY_UP);
    CHECK(curves[0].points[1].y > 0.51f);
    press_key(NK_KEY_DEL);
    CHECK(curves[0].count == 2);

    /* the program takes a curve away while its points are chosen */
    reset_curves();
    drag(curve_x(5), curve_y(0.99f), curve_x(95), curve_y(0), LEFT);
    CHECK(curve_editor.chosen_count == 5);
    curves[1].hidden = nk_true;
    curves[0].count = 1;
    frame(0);
    CHECK(curve_editor.chosen_count == 1);
    curves[0].count = 0;
    frame(0);
    focus_first();
    press_key(NK_KEY_ENTER);
    CHECK(curve_editor.chosen_count == 0);
}
