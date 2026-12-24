/*
 * Tests of the modules zoom_slider, color_row, curve_editor, sequencer, vector_editor
 * and node_editor without a window: a mouse and a keyboard that are only numbers.
 *
 *     cl debug\test_editors.c
 *     cc debug/test_editors.c -lm
 */
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"

#define NK_SEQUENCER_IMPLEMENTATION
#include "../modules/sequencer/nk_sequencer.h"
#define NK_VECTOR_EDITOR_IMPLEMENTATION
#include "../modules/vector_editor/nk_vector_editor.h"
#define NK_NODE_EDITOR_IMPLEMENTATION
#include "../modules/node_editor/nk_node_editor.h"
#define NK_NODE_EDITOR_SETTINGS_IMPLEMENTATION
#include "../modules/node_editor/nk_node_editor_settings.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)
#define NEAR(a, b) (fabs((double)(a) - (double)(b)) < 0.01)

/* ------------------------------------------------------------------- one frame */

static struct nk_context ctx;
static struct nk_user_font font;
static float width(nk_handle handle, float height, const char *s, int len)
{ NK_UNUSED(handle); NK_UNUSED(s); return (float)len * (height > 13 ? 9.0f : 7.0f); }

enum { LEFT = 1, RIGHT = 2, MIDDLE = 4, SHIFT = 8, CTRL = 16, DOUBLE = 32 };

/* Fills the window; everything lies in it without any space around. */
static void (*build)(void);
static struct nk_vec2 pointer;
static struct nk_style style_before;

static void frame_with(int held, enum nk_keys key, float wheel)
{
    const int x = (int)pointer.x, y = (int)pointer.y;
    nk_input_begin(&ctx);
    nk_input_motion(&ctx, x, y);
    nk_input_button(&ctx, NK_BUTTON_LEFT, x, y, (held & LEFT) != 0);
    nk_input_button(&ctx, NK_BUTTON_RIGHT, x, y, (held & RIGHT) != 0);
    nk_input_button(&ctx, NK_BUTTON_MIDDLE, x, y, (held & MIDDLE) != 0);
    nk_input_button(&ctx, NK_BUTTON_DOUBLE, x, y, (held & DOUBLE) != 0);
    nk_input_key(&ctx, NK_KEY_SHIFT, (held & SHIFT) != 0);
    nk_input_key(&ctx, NK_KEY_CTRL, (held & CTRL) != 0);
    if (key) nk_input_key(&ctx, key, 1);
    if (wheel != 0) nk_input_scroll(&ctx, nk_vec2(0, wheel));
    nk_input_end(&ctx);
    if (nk_begin(&ctx, "W", nk_rect(0, 0, 900, 900), NK_WINDOW_NO_SCROLLBAR)) {
        style_before = ctx.style;
        build();
        CHECK(!memcmp(&style_before, &ctx.style, sizeof(style_before)));
    }
    nk_end(&ctx);
    nk_clear(&ctx);
    if (key) {
        nk_input_begin(&ctx);
        nk_input_key(&ctx, key, 0);
        nk_input_end(&ctx);
    }
}
static void frame(int held) { frame_with(held, NK_KEY_NONE, 0); }
static void press_key(enum nk_keys key) { frame_with(0, key, 0); }
static void go(float x, float y, int held)
{
    pointer = nk_vec2(x, y);
    frame(held);
}
static void click(float x, float y, int more)
{
    go(x, y, more);
    frame(LEFT | more);
    frame(more);
}
static void double_click(float x, float y)
{
    click(x, y, 0);
    frame(LEFT | DOUBLE);
    frame(0);
}
static void drag(float x, float y, float to_x, float to_y, int button)
{
    go(x, y, 0);
    frame(button);
    go((x + to_x) / 2, (y + to_y) / 2, button);
    go(to_x, to_y, button);
    frame(0);
}
/* The first element of the window gets the focus. */
static void focus_first(void)
{
    go(899, 899, 0);
    ctx.active->focus.item.id = 0;
    memset(&ctx.active->focus.bounds, 0, sizeof(ctx.active->focus.bounds));
    press_key(NK_KEY_TAB);
    frame(0);
}
static void place(float x, float y, float w, float h)
{
    nk_layout_space_begin(&ctx, NK_STATIC, 890, 1);
    nk_layout_space_push(&ctx, nk_rect(x, y, w, h));
}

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

/* ------------------------------------------------------------------- sequencer */

static struct nk_sequencer sequencer;
static struct nk_sequence_item kinds[2];
static int sequencer_changes;
static struct nk_rect sequencer_at = {0, 0, 710, 400};
static void build_sequencer(void)
{
    place(sequencer_at.x, sequencer_at.y, sequencer_at.w, sequencer_at.h);
    sequencer_changes |= nk_sequencer_show(&ctx, "sequencer", &sequencer);
    nk_layout_space_end(&ctx);
}
static float left_of_time, pixels;
static float time_x(float frame_number) { return left_of_time + frame_number * pixels; }

static void reset_sequencer(void)
{
    struct nk_curve *curve;
    struct nk_sequence_item *item;
    struct nksq_time t;
    nk_sequence_item_init(&kinds[0], "Camera", 0, 30);
    nk_sequence_item_init(&kinds[1], "Music", 0, 10);
    nk_sequencer_init(&sequencer, 0, 100);
    sequencer.kinds = kinds;
    sequencer.kind_count = 2;
    item = nk_sequencer_add(&sequencer, &kinds[0]);
    item->start = 20;
    item->end = 40;
    curve = nk_sequence_item_curve(item, "X", nk_rgb(255, 0, 0));
    nk_curve_add(curve, nk_vec2(20, 0));
    nk_curve_add(curve, nk_vec2(60, 1));
    nk_curve_editor_fit(&item->editor, item->curves, 1);
    nk_sequencer_add(&sequencer, &kinds[1]);
    build = build_sequencer;
    go(899, 899, 0);
    sequencer_changes = 0;
    /* the group has a border, but no padding */
    left_of_time = sequencer.names_width + ctx.style.window.padding.x +
        ctx.style.window.group_border;
    t = nksq_time(&sequencer, left_of_time, sequencer_at.w - 2 * ctx.style.window.group_border -
        sequencer.names_width - ctx.style.window.scrollbar_size.x);
    pixels = t.scale;
}
#define ROW(n) (ctx.style.window.padding.y + 22 + (float)(n) * 20 + 10)

static void test_items(void)
{
    static struct nk_sequencer s;
    struct nk_sequence_item item;
    int i;
    nk_sequencer_init(&s, 0, 100);
    nk_sequence_item_init(&item, "A", 5, 5);
    CHECK(item.end == 6);
    for (i = 0; i < NK_SEQUENCER_CURVES; ++i)
        CHECK(nk_sequence_item_curve(&item, "c", nk_rgb(0, 0, 0)) != 0);
    CHECK(!nk_sequence_item_curve(&item, "c", nk_rgb(0, 0, 0)));
    for (i = 0; i < NK_SEQUENCER_ITEMS; ++i) CHECK(nk_sequencer_add(&s, &item) != 0);
    CHECK(!nk_sequencer_add(&s, &item) && s.count == NK_SEQUENCER_ITEMS);
    s.selected = 5;
    nk_sequencer_remove(&s, 2);
    CHECK(s.selected == 4 && s.count == NK_SEQUENCER_ITEMS - 1);
    nk_sequencer_insert(&s, 0, &s.items[3]);
    CHECK(s.selected == 5);
    nk_sequencer_remove(&s, 5);
    CHECK(s.selected == -1);
    nk_sequencer_remove(&s, -1);
    nk_sequencer_remove(&s, 1000);
    while (s.count) nk_sequencer_remove(&s, 0);
    nk_sequencer_look_at(&s, 25, 50);
    CHECK(NEAR(s.view.begin, 0.25) && NEAR(s.view.end, 0.5));
}
static void test_sequencer(void)
{
    struct nk_sequence_item *item = &sequencer.items[0];
    const float header = ctx.style.window.padding.y + 10;
    reset_sequencer();

    /* the ruler sets the frame */
    click(time_x(50), header, 0);
    CHECK(sequencer.frame == 50 && sequencer_changes == NK_SEQUENCER_FRAME);
    drag(time_x(50), header, time_x(500), header, LEFT);
    CHECK(sequencer.frame == 100);

    /* the bar: its middle, its ends, and its borders */
    sequencer_changes = 0;
    drag(time_x(30), ROW(0), time_x(40), ROW(0), LEFT);
    CHECK(item->start == 30 && item->end == 50);
    CHECK(sequencer_changes == (NK_SEQUENCER_ITEMS_CHANGED | NK_SEQUENCER_SELECTED));
    CHECK(sequencer.selected == 0);
    drag(time_x(30) + 1, ROW(0), time_x(25) + 1, ROW(0), LEFT);
    CHECK(item->start == 25 && item->end == 50);
    drag(time_x(50) - 1, ROW(0), time_x(10), ROW(0), LEFT);
    CHECK(item->start == 25 && item->end == 26); /* never empty */
    drag(time_x(26) - 1, ROW(0), time_x(60), ROW(0), LEFT);
    drag(time_x(40), ROW(0), time_x(-90), ROW(0), LEFT);
    CHECK(item->start == 0 && item->end == 35);
    CHECK(sequencer.items[1].start == 0 && sequencer.items[1].end == 10);

    /* + and - of a row */
    click(ctx.style.window.padding.x + 200 - 32, ROW(0), 0);
    CHECK(sequencer.count == 3 && sequencer.items[1].end == 35);
    CHECK(!strcmp(sequencer.items[1].name, "Camera") && !strcmp(sequencer.items[2].name, "Music"));
    click(ctx.style.window.padding.x + 200 - 12, ROW(0), 0);
    CHECK(sequencer.count == 2 && !strcmp(sequencer.items[1].name, "Music"));

    /* copy and paste */
    click(ctx.style.window.padding.x + 60, ROW(1), 0);
    CHECK(sequencer.selected == 1);
    click(ctx.style.window.padding.x + 200 - 22 - 96 + 20, header, 0);
    CHECK(sequencer.has_copy);
    click(ctx.style.window.padding.x + 200 - 22 - 48 + 20, header, 0);
    CHECK(sequencer.count == 3 && sequencer.selected == 2);
    CHECK(!strcmp(sequencer.items[2].name, "Music"));

    /* the menu adds at the present frame, but not over the end */
    sequencer.frame = 95;
    click(ctx.style.window.padding.x + 200 - 12, header, 0);
    frame(0);
    click(ctx.style.window.padding.x + 200, header + 30, 0);
    CHECK(sequencer.count == 4 && !strcmp(sequencer.items[3].name, "Camera"));
    CHECK(sequencer.items[3].start == 70 && sequencer.items[3].end == 100);

    /* zoom and move */
    reset_sequencer();
    go(time_x(50), ROW(5), 0);
    frame_with(CTRL, NK_KEY_NONE, 4);
    CHECK(sequencer.view.end - sequencer.view.begin < 0.6f);
    CHECK(NEAR((sequencer.view.begin + sequencer.view.end) / 2, 0.5));
    {
        const float before = sequencer.view.begin;
        drag(time_x(50), ROW(5), time_x(60), ROW(5), MIDDLE);
        CHECK(sequencer.view.begin < before - 0.02f);
    }

    /* open a row: its curve can be changed there */
    reset_sequencer();
    double_click(ctx.style.window.padding.x + 60, ROW(0));
    CHECK(item->open);
    {
        const struct nk_curve_editor *e = &item->editor;
        const float y = ROW(1) - 10 + e->high.y / (e->high.y - e->low.y) * sequencer.curves_height;
        drag(time_x(20), y, time_x(30), y, LEFT);
        CHECK(item->curves[0].points[0].x == 30 && item->curves[0].points[1].x == 60);
        CHECK(item->start == 20);
    }
    click(ctx.style.window.padding.x + 5, ROW(0), 0);
    CHECK(!item->open);
    click(ctx.style.window.padding.x + 8, header, 0);
    CHECK(sequencer.closed);
    frame(0);

    /* nonsense from the program, and places that are too small */
    reset_sequencer();
    sequencer.frame_max = -5;
    sequencer.selected = 99;
    frame(0);
    CHECK(sequencer.frame_max == 1 && sequencer.selected == -1);
    sequencer_at.w = 60;
    frame(0);
    sequencer_at.h = 10;
    frame(0);
    sequencer_at.w = 710;
    sequencer_at.h = 400;
    while (sequencer.count) nk_sequencer_remove(&sequencer, 0);
    frame(0);
}

/* --------------------------------------------------------------- vector editor */

static struct nk_vector_editor vector_editor;
static int vector_commits;
static void build_vector(void)
{
    place(100, 100, 600, 400);
    nk_vector_editor_canvas(&ctx, &vector_editor);
    nk_layout_space_end(&ctx);
    vector_commits += vector_editor.committed != 0;
}
static float vector_x, vector_y; /* of the corner */
static void vector_click(float x, float y, int more) { click(vector_x + x, vector_y + y, more); }
static void vector_drag(float x, float y, float to_x, float to_y)
{ drag(vector_x + x, vector_y + y, vector_x + to_x, vector_y + to_y, LEFT); }

static void reset_vector(void)
{
    nk_vector_editor_init(&vector_editor);
    build = build_vector;
    go(899, 899, 0);
    vector_x = 100 + ctx.style.window.padding.x;
    vector_y = 100 + ctx.style.window.padding.y;
    vector_commits = 0;
}
static void test_path(void)
{
    static struct nk_vector_path path;
    struct nk_vec2 points[64];
    CHECK(nk_vector_path_pieces(&path) == 0 && nk_vector_path_flatten(&path, 8, points, 64) == 0);
    path.count = 3;
    path.anchors[0].at = nk_vec2(0, 0);
    path.anchors[1].at = nk_vec2(30, 0);
    path.anchors[2].at = nk_vec2(30, 30);
    CHECK(nk_vector_path_pieces(&path) == 2);
    CHECK(nk_vector_path_flatten(&path, 8, points, 64) == 3);
    path.closed = nk_true;
    CHECK(nk_vector_path_pieces(&path) == 3);
    CHECK(nk_vector_path_flatten(&path, 8, points, 64) == 4 && points[3].x == 0);
    path.anchors[0].out = nk_vec2(0, -30);
    path.anchors[1].in = nk_vec2(0, -30);
    CHECK(NEAR(nk_vector_path_point(&path, 0, 0.5f).x, 15));
    CHECK(NEAR(nk_vector_path_point(&path, 0, 0.5f).y, -22.5));
    CHECK(nk_vector_path_flatten(&path, 8, points, 64) == 11);
    CHECK(nk_vector_path_flatten(&path, 8, points, 5) == 5);
}
static void test_vector(void)
{
    struct nk_vector_editor *e = &vector_editor;
    int i;
    reset_vector();
    e->tool = NK_VECTOR_PEN;
    vector_click(50, 50, 0);
    CHECK(e->path.count == 1 && NEAR(e->path.anchors[0].at.x, 50) && vector_commits == 1);
    vector_drag(150, 50, 180, 90); /* pulls the handles out */
    CHECK(e->path.count == 2 && vector_commits == 2);
    CHECK(NEAR(e->path.anchors[1].out.x, 30) && NEAR(e->path.anchors[1].in.y, -40));
    go(vector_x + 150, vector_y + 200, 0);
    frame(LEFT);
    go(vector_x + 190, vector_y + 203, LEFT | SHIFT); /* nearly to the right: exactly */
    frame(SHIFT);
    CHECK(e->path.count == 3 && NEAR(e->path.anchors[2].out.y, 0));
    CHECK(e->path.anchors[2].out.x > 39);
    vector_click(50, 50, 0);
    CHECK(e->path.closed && e->path.count == 3 && e->last == NK_VECTOR_CLOSE);
    vector_click(400, 300, 0); /* it is closed: nothing more */
    CHECK(e->path.count == 3);
    CHECK(nk_vector_editor_undo_steps(e) == 4);
    nk_vector_editor_undo(e);
    CHECK(!e->path.closed && e->path.count == 3);
    nk_vector_editor_undo(e);
    nk_vector_editor_undo(e);
    CHECK(e->path.count == 1);
    nk_vector_editor_redo(e);
    CHECK(e->path.count == 2);

    /* a new step after undoing: the others are gone */
    nk_vector_editor_clear(e);
    nk_vector_editor_redo(e);
    CHECK(e->path.count == 0);

    /* select, move, handles */
    reset_vector();
    nk_vector_editor_seed(e);
    vector_drag(230, 170, 250, 190);
    CHECK(NEAR(e->path.anchors[0].at.x, 250) && NEAR(e->path.anchors[1].at.x, 322));
    CHECK(e->path.anchors[0].selected && e->last == NK_VECTOR_MOVE_ANCHOR);
    vector_drag(200, 100, 340, 210); /* a box */
    CHECK(e->path.anchors[0].selected && e->path.anchors[1].selected);
    CHECK(!e->path.anchors[2].selected);
    vector_drag(250, 190, 260, 190);
    CHECK(NEAR(e->path.anchors[0].at.x, 260) && NEAR(e->path.anchors[1].at.x, 332));
    vector_click(322 + 10, 170, SHIFT);
    CHECK(e->path.anchors[0].selected && !e->path.anchors[1].selected);
    i = nk_vector_editor_undo_steps(e);
    vector_click(332, 170, 0); /* a click alone is no step */
    CHECK(nk_vector_editor_undo_steps(e) == i && e->path.anchors[1].selected);
    vector_drag(332 + 31, 170 + 46, 332 + 60, 170);
    CHECK(NEAR(e->path.anchors[1].out.x, 60) && NEAR(e->path.anchors[1].out.y, 0));
    CHECK(NEAR(e->path.anchors[1].in.x, -35)); /* a corner */
    nk_vector_editor_set_kind(e, NK_VECTOR_ALIGNED);
    CHECK(NEAR(e->path.anchors[1].in.y, 0) && NEAR(e->path.anchors[1].in.x, -57.8));
    nk_vector_editor_set_kind(e, NK_VECTOR_MIRRORED);
    vector_drag(332 + 60, 170, 332, 170 + 50);
    CHECK(NEAR(e->path.anchors[1].in.y, -50) && NEAR(e->path.anchors[1].in.x, 0));
    nk_vector_editor_delete_handles(e);
    CHECK(e->path.anchors[1].in.y == 0 && e->path.anchors[0].out.y != 0);
    nk_vector_editor_add_handles(e);
    CHECK(e->path.anchors[1].out.x > 0);
    press_key(NK_KEY_DEL);
    CHECK(e->path.count == 2);
    press_key(NK_KEY_TEXT_UNDO);
    CHECK(e->path.count == 3);
    press_key(NK_KEY_TEXT_REDO);
    CHECK(e->path.count == 2);

    /* the view */
    reset_vector();
    nk_vector_editor_seed(e);
    go(vector_x + 230, vector_y + 170, 0);
    frame_with(0, NK_KEY_NONE, 5);
    CHECK(e->zoom > 1.5f && NEAR(e->scrolling.x + 230 / e->zoom, 230));
    {
        const struct nk_vec2 before = e->scrolling;
        const float zoom = e->zoom;
        drag(vector_x + 10, vector_y + 10, vector_x + 40, vector_y + 30, MIDDLE);
        CHECK(NEAR(e->scrolling.x, before.x - 30 / zoom));
        CHECK(NEAR(e->scrolling.y, before.y - 20 / zoom));
    }
    frame_with(0, NK_KEY_NONE, 100);
    CHECK(e->zoom == e->zoom_max);

    /* snapping, and only the keyboard */
    reset_vector();
    nk_vector_editor_seed(e);
    e->snap = nk_true;
    vector_drag(230, 170, 247, 183);
    CHECK(NEAR(e->path.anchors[0].at.x, 240) && NEAR(e->path.anchors[0].at.y, 180));
    e->snap = nk_false;
    nkve_select_only(e, -1);
    focus_first();
    press_key(NK_KEY_ENTER);
    press_key(NK_KEY_RIGHT);
    CHECK(e->path.anchors[0].selected && e->wants_keyboard);
    frame_with(SHIFT, NK_KEY_RIGHT, 0);
    CHECK(e->path.anchors[1].selected && !e->path.anchors[0].selected);
    press_key(NK_KEY_DOWN);
    CHECK(NEAR(e->path.anchors[1].at.y, 171));

    /* more steps than there is room for, more anchors than there is room for */
    reset_vector();
    e->tool = NK_VECTOR_PEN;
    for (i = 0; i < NK_VECTOR_ANCHORS + 5; ++i)
        vector_click((float)(20 + i % 20 * 25), (float)(20 + i / 20 * 25), 0);
    CHECK(e->path.count == NK_VECTOR_ANCHORS);
    CHECK(nk_vector_editor_undo_steps(e) == NK_VECTOR_UNDO);
    for (i = 0; i < NK_VECTOR_UNDO + 5; ++i) nk_vector_editor_undo(e);
    CHECK(e->path.count == NK_VECTOR_ANCHORS - NK_VECTOR_UNDO);
    for (i = 0; i < NK_VECTOR_UNDO + 5; ++i) nk_vector_editor_redo(e);
    CHECK(e->path.count == NK_VECTOR_ANCHORS);
}
static void build_vector_tools(void)
{
    nk_vector_editor_tools(&ctx, &vector_editor);
    nk_layout_row_dynamic(&ctx, 300, 1);
    nk_vector_editor_canvas(&ctx, &vector_editor);
    nk_vector_editor_status(&ctx, &vector_editor);
    vector_commits += vector_editor.committed != 0;
}
static void test_vector_tools(void)
{
    reset_vector();
    build = build_vector_tools;
    click(800, 15, 0); /* Seed */
    CHECK(vector_editor.path.count == 3 && vector_commits == 1);
    CHECK(!vector_editor.changed); /* only in one frame */
    click(620, 15, 0); /* Clear */
    CHECK(vector_editor.path.count == 0 && vector_commits == 2);
    click(200, 15, 0);
    CHECK(vector_editor.tool == NK_VECTOR_PEN);
    click(200, 42, 0);
    CHECK(vector_editor.kind == NK_VECTOR_ALIGNED);
}

/* ----------------------------------------------------------------- node editor */

static struct nk_node_editor nodes;
static int content_presses;
static void node_content(struct nk_context *c, struct nk_node *node, float zoom, void *userdata)
{
    NK_UNUSED(userdata);
    NK_UNUSED(node);
    nk_layout_row_dynamic(c, 30 * zoom, 1);
    content_presses += nk_button_label(c, "press");
}
static void build_nodes(void)
{
    struct nk_node_program program;
    program.content = node_content;
    program.menu = 0;
    program.userdata = 0;
    nk_node_editor_show(&ctx, &nodes, &program);
}
static void build_settings(void) { nk_node_editor_settings(&ctx, &nodes); }

static void test_node_editor(void)
{
    struct nk_node *a, *b, *c;
    nk_node_editor_init(&nodes);
    nodes.style.snap = 0;
    nodes.style.zoom_lerp_factor = 1;
    a = nk_node_editor_add(&nodes, "A", nk_rect(100, 100, 100, 100), 0, 1);
    b = nk_node_editor_add(&nodes, "B", nk_rect(300, 100, 100, 100), 1, 1);
    c = nk_node_editor_add(&nodes, "C", nk_rect(100, 400, 100, 100), 1, 0);
    build = build_nodes;
    go(899, 5, 0);

    drag(150, 112, 170, 142, LEFT); /* by the title */
    CHECK(NEAR(a->bounds.x, 120) && NEAR(a->bounds.y, 130) && NEAR(b->bounds.x, 300));
    CHECK(nodes.selected == a && a->chosen && nodes.end == a);
    drag(170, 210, 190, 230, LEFT); /* not by its inside */
    CHECK(NEAR(a->bounds.x, 120));
    nodes.style.snap = 5;
    drag(170, 142, 178, 142, LEFT);
    CHECK(NEAR(a->bounds.x, 130) && NEAR(a->bounds.y, 130));

    /* several: with a box, with Shift */
    drag(60, 80, 420, 260, LEFT);
    CHECK(a->chosen && b->chosen && !c->chosen);
    drag(350, 112, 360, 112, LEFT);
    CHECK(NEAR(a->bounds.x, 140) && NEAR(b->bounds.x, 310) && NEAR(c->bounds.x, 100));
    click(150, 412, SHIFT);
    CHECK(a->chosen && b->chosen && c->chosen);
    click(150, 412, SHIFT);
    CHECK(!c->chosen);
    click(600, 600, 0);
    CHECK(!nodes.selected && !a->chosen && !b->chosen);
    nodes.style.allow_box = nk_false;
    drag(60, 80, 600, 600, LEFT);
    CHECK(!a->chosen);

    /* links: from the output of A to the input of B, then off again */
    drag(244, 184, 314, 154, LEFT);
    CHECK(nodes.link_count == 1 && nodes.links[0].from_id == a->id && nodes.links[0].to_id == b->id);
    drag(314, 154, 500, 600, LEFT);
    CHECK(nodes.link_count == 0 && !nodes.held);

    /* what lies below does not notice the mouse */
    content_presses = 0;
    b->bounds = a->bounds;
    click(190, 175, 0);
    CHECK(content_presses == 1);
    b->bounds.x = 400;

    /* zoom: at once, slowly, and set by the program */
    go(200, 200, 0);
    frame_with(0, NK_KEY_NONE, 2);
    CHECK(NEAR(nodes.zoom, 1.21));
    nodes.style.zoom_lerp_factor = 0.25f;
    frame_with(0, NK_KEY_NONE, 2);
    CHECK(nodes.zoom > 1.21f && nodes.zoom < 1.4f);
    {
        int i;
        for (i = 0; i < 60; ++i) frame(0);
        CHECK(NEAR(nodes.zoom, 1.4641));
    }
    nodes.zoom = 0.5f;
    frame(0);
    frame(0);
    CHECK(nodes.zoom == 0.5f);

    /* the map: a click brings the place into the middle */
    nk_node_editor_fit(&nodes);
    frame(0);
    CHECK(nodes.scrolling.x < 100 && nodes.scrolling.y < 100 && nodes.zoom <= 1);
    {
        const struct nk_vec2 before = nodes.scrolling;
        click(700, 760, 0);
        CHECK(nodes.scrolling.x != before.x || nodes.scrolling.y != before.y);
        CHECK(!nodes.held);
    }
    nodes.style.straight_links = nk_true;
    nk_node_editor_link(&nodes, a->id, 0, b->id, 0);
    frame(0);
    while (nodes.begin) nk_node_editor_remove(&nodes, nodes.begin->id);
    nk_node_editor_fit(&nodes);
    frame(0);

    build = build_settings;
    go(899, 899, 0);
    {
        const struct nk_node_editor_style before = nodes.style;
        frame(0); /* looking at the numbers does not change them */
        CHECK(!memcmp(&before, &nodes.style, sizeof(before)));
    }
}

/* ------------------------------------------------ a large font, a narrow window */

/* How often this text is drawn as a whole; what does not fit is cut off. */
static int written(const char *text)
{
    const struct nk_command *cmd;
    int found = 0;
    nk_foreach(cmd, &ctx) {
        const struct nk_command_text *t = (const struct nk_command_text*)cmd;
        if (cmd->type == NK_COMMAND_TEXT && t->length == (int)strlen(text) &&
            !memcmp(t->string, text, (size_t)t->length)) ++found;
    }
    return found;
}
static void show_narrow(void (*show)(void), float w)
{
    nk_input_begin(&ctx);
    nk_input_motion(&ctx, 1500, 1500);
    nk_input_end(&ctx);
    if (nk_begin(&ctx, "N", nk_rect(0, 0, w, 900), 0)) {
        style_before = ctx.style;
        show();
        CHECK(!memcmp(&style_before, &ctx.style, sizeof(style_before)));
    }
    nk_end(&ctx);
}
static void narrow_sequencer(void)
{
    nk_layout_row_dynamic(&ctx, 400, 1);
    nk_sequencer_show(&ctx, "sequencer", &sequencer);
}
static void narrow_tools(void) { nk_vector_editor_tools(&ctx, &vector_editor); }
static void narrow_settings(void) { nk_node_editor_settings(&ctx, &nodes); }

/* The map of the nodes was cut off at the bottom: the space was told too high. */
static struct nk_rect told, region;
static void build_space(void)
{
    nk_layout_space_begin(&ctx, NK_STATIC, 123, 1);
    told = nk_layout_space_bounds(&ctx);
    nk_layout_space_end(&ctx);
    nk_layout_row_dynamic(&ctx, 500, 1);
    if (nk_group_begin(&ctx, "nodes", NK_WINDOW_NO_SCROLLBAR)) {
        region = nk_window_get_content_region(&ctx);
        build_nodes();
        nk_group_end(&ctx);
    }
}
static void test_space(void)
{
    const struct nk_command *cmd;
    int maps = 0;
    nk_node_editor_init(&nodes);
    nk_node_editor_add(&nodes, "A", nk_rect(10, 10, 100, 80), 0, 0);
    show_narrow(build_space, 540);
    CHECK(told.h == 123);
    nk_foreach(cmd, &ctx) {
        const struct nk_command_rect *r = (const struct nk_command_rect*)cmd;
        if (cmd->type != NK_COMMAND_RECT || r->x <= region.x + region.w * 0.7f ||
            r->y <= region.y + region.h * 0.7f) continue;
        ++maps;
        CHECK((float)(r->y + r->h) < region.y + region.h);
        /* as far from the bottom as the style wants it, 1% */
        if (maps == 1) CHECK(NK_ABS((float)(r->y + r->h) - (region.y + region.h * 0.99f)) <= 1.5f);
    }
    CHECK(maps > 0);
    nk_clear(&ctx);
}
static void test_narrow(void)
{
    static const int fonts[] = {13, 17};
    int i;
    for (i = 0; i < 2; ++i) {
        font.height = (float)fonts[i];
        nk_sequencer_init(&sequencer, 0, 100);
        show_narrow(narrow_sequencer, 540);
        CHECK(written("Copy") == 1 && written("Paste") == 1);
        nk_clear(&ctx);
        nk_vector_editor_init(&vector_editor);
        show_narrow(narrow_tools, 540);
        CHECK(written("Add Handles") == 1 && written("Delete Handles") == 1);
        CHECK(written("Mirrored") == 1 && written("Seed") == 1);
        nk_clear(&ctx);
        nk_node_editor_init(&nodes);
        show_narrow(narrow_settings, 540);
        CHECK(written("255") == 9 && written("0.75") == 1 && written("0.99") == 2);
        CHECK(written("Quad Selection Border") == 1 && written("Frame when has focus") == 1);
        CHECK(written("Border Selection Thickness") == 1);
        nk_clear(&ctx);
        show_narrow(narrow_settings, 420); /* the names have lines of their own */
        CHECK(written("255") == 9 && written("Quad Selection Border") == 1);
        nk_clear(&ctx);
        show_narrow(narrow_settings, 60); /* too small for anything */
        nk_clear(&ctx);
    }
    font.height = 13;
}

int main(void)
{
    font.height = 13;
    font.width = width;
    nk_init_default(&ctx, &font);
    test_slider();
    test_color();
    test_curve_values();
    test_curves();
    test_items();
    test_sequencer();
    test_path();
    test_vector();
    test_vector_tools();
    test_node_editor();
    test_space();
    test_narrow();
    nk_free(&ctx);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
