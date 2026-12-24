/*
 * Tests of docking: a simulated mouse drags, drops, pins and resizes panels.
 *
 *     cl /Zi /fsanitize=address debug\test_dock.c
 *     cc -g -fsanitize=address,undefined debug/test_dock.c -lm
 */
#ifdef _MSC_VER
  #define _CRT_SECURE_NO_WARNINGS
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Counting allocator: finds leaks and can fail on request. */
static long live_blocks;
static long fail_after = -1; /* number of allocations that still succeed */
static void *test_malloc(size_t n)
{
    void *p;
    if (fail_after == 0) return 0;
    if (fail_after > 0) --fail_after;
    p = malloc(n);
    if (p) ++live_blocks;
    return p;
}
static void test_free(void *p)
{
    if (p) --live_blocks;
    free(p);
}
#define malloc test_malloc
#define free test_free

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

/* ------------------------------------------------------------------ stage */

enum { SCENE, OBJECTS, FILES, CONSOLE, COLORS, PANELS };
static const char *names[PANELS] =
    {"Scene", "Objects", "Files", "Console", "Colors"};

static struct nk_context ctx;
static struct nk_dock dock;
static struct nk_user_font font;
static float area_w = 1000, area_h = 700;
static nk_bool built[PANELS], shown[PANELS], pressed_button[PANELS];
static struct nk_rect button[PANELS];
static nk_uint scroll[PANELS];
static nk_bool extra_window, extra_pressed, reset_inside;
static float wheel;

static float text_width(nk_handle h, float height, const char *s, int len)
{
    (void)h; (void)height; (void)s;
    return (float)len * 7;
}
static int combo_in, chosen;
static nk_bool own_windows;
static nk_bool key_frame; /* the keys of this frame are there already */
static int scene_presses;
static void frame(float x, float y, nk_bool down)
{
    int i, row;
    if (!key_frame) nk_input_begin(&ctx);
    key_frame = nk_false;
    nk_input_motion(&ctx, (int)x, (int)y);
    if (ctx.input.mouse.buttons[NK_BUTTON_LEFT].down != down)
        nk_input_button(&ctx, NK_BUTTON_LEFT, (int)x, (int)y, down);
    if (wheel != 0) nk_input_scroll(&ctx, nk_vec2(0, wheel));
    wheel = 0;
    nk_input_end(&ctx);
    ctx.delta_time_seconds = 1.0f / 60;

    if (own_windows)
        nk_dock_use_windows(&dock, nk_rect(-2000, -1000, 5000, 3000));
    nk_dock_begin(&ctx, &dock, "Host", nk_rect(0, 0, area_w, area_h));
    for (i = 0; i < PANELS; ++i) {
        shown[i] = pressed_button[i] = nk_false;
        if (!built[i]) continue;
        shown[i] = nk_dock_panel_begin(&ctx, &dock, names[i], 0);
        if (shown[i]) {
            nk_layout_row_dynamic(&ctx, 30, 1);
            button[i] = nk_widget_bounds(&ctx);
            pressed_button[i] = nk_button_label(&ctx, "Button");
            if (i == SCENE) scene_presses += pressed_button[i];
            if (i == combo_in && nk_combo_begin_label(&ctx, "Choice", nk_vec2(150, 400))) {
                nk_layout_row_dynamic(&ctx, 25, 1);
                for (row = 0; row < 4; ++row)
                    if (nk_combo_item_label(&ctx, "Item", NK_TEXT_LEFT)) chosen = row;
                nk_combo_end(&ctx);
            }
            for (row = 0; row < 40; ++row) nk_label(&ctx, "row", NK_TEXT_LEFT);
            nk_window_get_scroll(&ctx, 0, &scroll[i]);
            if (reset_inside) nk_dock_reset(&dock);
            reset_inside = nk_false;
        }
        nk_dock_panel_end(&ctx, &dock);
    }
    nk_dock_end(&ctx, &dock);
    extra_pressed = nk_false;
    if (extra_window) {
        if (nk_begin(&ctx, "Extra", nk_rect(400, 200, 200, 150), NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(&ctx, 100, 1);
            extra_pressed = nk_button_label(&ctx, "Extra");
        }
        nk_end(&ctx);
    }
}
/* What the program would draw; every command has to be reachable. */
static int count_commands(void)
{
    const struct nk_command *cmd;
    int n = 0;
    nk_foreach(cmd, &ctx) if (++n > 100000) break;
    return n;
}
static void step(float x, float y, nk_bool down)
{
    frame(x, y, down);
    CHECK(count_commands() < 100000);
    nk_clear(&ctx);
}
static void rest(int frames)
{
    while (frames--) step(ctx.input.mouse.pos.x, ctx.input.mouse.pos.y, nk_false);
}
static void click(float x, float y)
{
    step(x, y, nk_false);
    step(x, y, nk_true);
    step(x, y, nk_false);
    rest(1);
}
/* Presses, goes there in several frames and stays with the button down. */
static void drag(float x0, float y0, float x1, float y1)
{
    int i;
    step(x0, y0, nk_false);
    step(x0, y0, nk_true);
    for (i = 1; i <= 10; ++i)
        step(x0 + (x1 - x0) * (float)i / 10, y0 + (y1 - y0) * (float)i / 10, nk_true);
}
static struct nk_vec2 middle(struct nk_rect r)
{
    return nk_vec2(r.x + r.w / 2, r.y + r.h / 2);
}
static int find(int name)
{
    return nk_dock_find_panel(&dock, names[name], (int)strlen(names[name]));
}
static struct nk_dock_node *group(int name)
{
    const int node = dock.panels[find(name)].node;
    return node == NK_DOCK_NONE ? 0 : &dock.nodes[node];
}
/* The floating window of a panel, or NK_DOCK_NONE. */
static int home(int name)
{
    const int node = dock.panels[find(name)].node;
    return node == NK_DOCK_NONE ? NK_DOCK_NONE : nk_dock_home(&dock, node);
}
static nk_bool floats(int name) { return home(name) != NK_DOCK_NONE; }
static struct nk_rect frame_of(int name)
{
    CHECK(floats(name));
    return floats(name) ? dock.floats[home(name)].shown : nk_rect(0,0,0,0);
}
static struct nk_rect tab(int name) { return dock.panels[find(name)].tab; }
static nk_bool same(struct nk_rect a, struct nk_rect b)
{
    return NK_ABS(a.x - b.x) < 1 && NK_ABS(a.y - b.y) < 1 &&
        NK_ABS(a.w - b.w) < 1 && NK_ABS(a.h - b.h) < 1;
}
static const char *layout(void)
{
    static char text[2][4096];
    static int turn;
    turn = !turn;
    CHECK(nk_dock_save(&dock, text[turn], sizeof(text[0])) < sizeof(text[0]));
    return text[turn];
}
/*  Objects,Files | Scene            Colors floats
 *                | Console          */
static void open_stage(void)
{
    int i;
    font.height = 13;
    font.width = text_width;
    nk_init_default(&ctx, &font);
    nk_dock_init_default(&dock);
    CHECK(nk_dock_place(&dock, "Scene", 0, NK_DOCK_CENTER, 0));
    CHECK(nk_dock_place(&dock, "Objects", 0, NK_DOCK_LEFT, 0.25f));
    CHECK(nk_dock_place(&dock, "Files", "Objects", NK_DOCK_CENTER, 0));
    CHECK(nk_dock_place(&dock, "Console", "Scene", NK_DOCK_BOTTOM, 0.3f));
    CHECK(nk_dock_float(&dock, "Colors", nk_rect(600, 100, 200, 200)));
    CHECK(nk_dock_set_default(&dock));
    area_w = 1000; area_h = 700;
    extra_window = own_windows = nk_false;
    combo_in = chosen = -1;
    for (i = 0; i < PANELS; ++i) built[i] = nk_true;
    ctx.input.mouse.pos = nk_vec2(990, 690);
    rest(3);
}
static void close_stage(void)
{
    nk_dock_free(&dock);
    nk_free(&ctx);
    CHECK(live_blocks == 0);
    live_blocks = 0;
}
/* The tree has to be sound after everything that can be done to it. */
static int check_node(int index, int parent, int *panels)
{
    const struct nk_dock_node *node = &dock.nodes[index];
    int i, active = 0, count = 0;
    CHECK(node->used && node->parent == parent);
    if (node->child[0] != NK_DOCK_NONE)
        return 1 + check_node(node->child[0], index, panels) +
            check_node(node->child[1], index, panels);
    for (i = node->first; i != NK_DOCK_NONE; i = dock.panels[i].next) {
        CHECK(dock.panels[i].node == index);
        active += i == node->active;
        if (++count > dock.panel_count) break;
    }
    CHECK(count > 0 && count <= dock.panel_count && active == 1);
    *panels += count;
    return 1;
}
static void check_tree(void)
{
    int i, used = 0, docked = 0, reached = 0, panels = 0;
    for (i = 0; i < dock.node_count; ++i) used += dock.nodes[i].used != 0;
    for (i = 0; i < dock.panel_count; ++i) docked += dock.panels[i].node != NK_DOCK_NONE;
    if (dock.root != NK_DOCK_NONE) reached = check_node(dock.root, NK_DOCK_NONE, &panels);
    for (i = 0; i < dock.float_count; ++i)
        if (dock.floats[i].used)
            reached += check_node(dock.floats[i].root, NK_DOCK_NONE, &panels);
    CHECK(used == reached && docked == panels);
}

/* ------------------------------------------------------------------ tests */

static void test_layout(void)
{
    struct nk_rect a, b, c;
    open_stage();
    a = group(OBJECTS)->bounds; b = group(SCENE)->bounds; c = group(CONSOLE)->bounds;
    CHECK(group(OBJECTS) == group(FILES));
    CHECK(a.x == 0 && a.y == 0 && a.h == 700 && NK_ABS(a.w - 249) < 2);
    CHECK(b.x == a.w + ctx.style.dock.splitter_size && b.x + b.w == 1000);
    CHECK(c.x == b.x && c.y + c.h == 700 && c.y == b.h + ctx.style.dock.splitter_size);
    CHECK(shown[FILES] && !shown[OBJECTS] && shown[SCENE] && shown[COLORS]);

    /* proportions stay when the main window changes, and come back exactly */
    area_w = 2000; area_h = 1400; rest(1);
    CHECK(NK_ABS(group(OBJECTS)->bounds.w - 499) < 2);
    CHECK(NK_ABS(group(CONSOLE)->bounds.h - 418) < 3);
    area_w = 60; area_h = 40; rest(2); /* smaller than all minimums */
    area_w = 0; area_h = 0; rest(2);
    area_w = 1000; area_h = 700; rest(1);
    CHECK(same(a, group(OBJECTS)->bounds) && same(c, group(CONSOLE)->bounds));

    /* a panel that is not built leaves its place to the others, not forever */
    built[CONSOLE] = nk_false; rest(2);
    CHECK(group(SCENE)->bounds.h == 700);
    built[CONSOLE] = nk_true; rest(2);
    CHECK(same(c, group(CONSOLE)->bounds) && shown[CONSOLE]);
    built[FILES] = nk_false; rest(2);
    CHECK(shown[OBJECTS]);
    close_stage();
}
static void test_undock(void)
{
    struct nk_vec2 p;
    struct nk_rect old, now;
    open_stage();
    nk_dock_has_changed(&dock);
    /* by the tab */
    p = middle(tab(FILES));
    drag(p.x, p.y, p.x + 3, p.y + 3);
    CHECK(!floats(FILES)); /* too short */
    step(p.x, p.y, nk_false);
    drag(p.x, p.y, 500, 300);
    CHECK(floats(FILES) && shown[FILES] && shown[OBJECTS]);
    CHECK(!nk_dock_has_changed(&dock)); /* the mouse is still down */
    old = frame_of(FILES);
    CHECK(NK_INBOX(500, 300, old.x, old.y, old.w, 30));
    step(560, 340, nk_true);
    now = frame_of(FILES);
    CHECK(now.x == old.x + 60 && now.y == old.y + 40);
    step(560, 340, nk_false);
    rest(1);
    CHECK(floats(FILES) && nk_dock_has_changed(&dock) && !nk_dock_has_changed(&dock));
    CHECK(same(now, frame_of(FILES)));
    check_tree();

    /* by the free part of the bar; the neighbour takes the space */
    now = nk_dock_bar(&ctx.style, group(CONSOLE));
    drag(now.x + now.w - 60, now.y + 5, 700, 600);
    step(900, 420, nk_false);
    CHECK(floats(CONSOLE) && group(SCENE)->bounds.h == 700);
    check_tree();

    /* a floating window is moved by its title and resized at its corner */
    old = frame_of(COLORS);
    click(old.x + 100, old.y + 10);
    drag(old.x + 100, old.y + 10, old.x + 60, old.y + 50);
    step(old.x + 60, old.y + 50, nk_false);
    now = frame_of(COLORS);
    CHECK(now.x == old.x - 40 && now.y == old.y + 40 && now.w == old.w);
    drag(now.x + now.w - 2, now.y + now.h - 2, now.x + now.w + 48, now.y + now.h + 28);
    step(now.x + now.w + 48, now.y + now.h + 28, nk_false);
    rest(1);
    old = frame_of(COLORS);
    CHECK(old.w == now.w + 50 && old.h == now.h + 30 && old.x == now.x);
    CHECK(dock.panels[find(COLORS)].bounds.w == old.w);
    /* the left edge moves, the right one stays; not below the minimum */
    drag(old.x + 1, old.y + 60, old.x + 900, old.y + 70);
    step(old.x + 900, old.y + 70, nk_false);
    now = frame_of(COLORS);
    CHECK(now.x + now.w == old.x + old.w && now.h == old.h);
    CHECK(now.w == ctx.style.dock.min_size.x + 2 * ctx.style.dock.float_border);
    close_stage();
}
static struct nk_vec2 blank(int name) /* the free part of the bar */
{
    const struct nk_rect bar = nk_dock_bar(&ctx.style, group(name));
    return nk_vec2(bar.x + bar.w - 2 * bar.h, bar.y + bar.h / 2);
}
static struct nk_vec2 guide_of(int name, enum nk_dock_side side)
{
    return middle(nk_dock_cross_guide(&dock, &ctx.style,
        dock.panels[find(name)].node, side));
}
/* Holds something with the mouse and lets it go on a guide of a group. */
static void dock_to(struct nk_vec2 from, int name, enum nk_dock_side side)
{
    struct nk_vec2 p = middle(group(name)->bounds);
    drag(from.x, from.y, p.x, p.y);
    p = guide_of(name, side);
    step(p.x, p.y, nk_true);
    CHECK(dock.has_target && dock.target_side == side);
    step(p.x, p.y, nk_false);
    rest(1);
    check_tree();
}
/* Several panels in one floating window. */
static void test_floating(void)
{
    static char text[4096];
    struct nk_vec2 p;
    struct nk_rect r, gap, before;
    int node, i;
    open_stage();
    CHECK(nk_dock_float(&dock, "Colors", nk_rect(450, 80, 400, 400)));
    rest(2);
    /* below, as a tab, and a single panel of a group beside it */
    dock_to(blank(CONSOLE), COLORS, NK_DOCK_BOTTOM);
    CHECK(home(CONSOLE) == home(COLORS) && group(CONSOLE) != group(COLORS));
    CHECK(shown[CONSOLE] && shown[COLORS] && nk_dock_is_split(&dock, home(COLORS)));
    dock_to(middle(tab(FILES)), COLORS, NK_DOCK_CENTER);
    CHECK(group(FILES) == group(COLORS) && shown[FILES] && !shown[COLORS]);
    CHECK(!floats(OBJECTS) && !floats(SCENE));
    r = frame_of(COLORS);
    CHECK(r.x == 450 && r.y == 80 && r.w == 400 && r.h == 400);

    /* widgets, tabs, splitter and wheel work there */
    for (i = FILES; i <= CONSOLE; ++i) {
        nk_bool hit;
        p = middle(button[i]);
        step(p.x, p.y, nk_false);
        step(p.x, p.y, nk_true);
        hit = pressed_button[i];
        step(p.x, p.y, nk_false);
        CHECK(hit || pressed_button[i]);
        CHECK(!pressed_button[SCENE]);
        wheel = -2;
        step(p.x, p.y, nk_false);
        rest(1);
        CHECK(scroll[i] > 0);
    }
    click(middle(tab(COLORS)).x, middle(tab(COLORS)).y);
    CHECK(shown[COLORS] && !shown[FILES]);
    node = dock.floats[home(COLORS)].root;
    gap = dock.nodes[node].splitter;
    drag(gap.x + 50, gap.y + 2, gap.x + 50, gap.y - 58);
    step(gap.x + 50, gap.y - 58, nk_false);
    CHECK(dock.nodes[node].splitter.y == gap.y - 60);

    /* the title moves all of it */
    before = group(CONSOLE)->bounds;
    p = middle(nk_dock_float_title(&dock, &ctx.style, home(COLORS)));
    drag(p.x, p.y, p.x - 100, p.y + 30);
    step(p.x - 100, p.y + 30, nk_false);
    CHECK(frame_of(COLORS).x == r.x - 100 && frame_of(COLORS).y == r.y + 30);
    CHECK(group(CONSOLE)->bounds.x == before.x - 100);
    CHECK(nk_dock_has_changed(&dock));

    /* there and back as text */
    strcpy(text, layout());
    CHECK(nk_dock_load(&dock, text, strlen(text)) && !strcmp(text, layout()));
    rest(2);
    CHECK(!strcmp(text, layout()) && home(FILES) == home(CONSOLE) && floats(FILES));

    /* the free part of a bar takes the whole group along */
    p = blank(COLORS);
    drag(p.x, p.y, 700, 640);
    CHECK(group(COLORS) == group(FILES) && home(COLORS) != home(CONSOLE));
    step(700, 640, nk_false);
    rest(1);
    CHECK(floats(COLORS) && floats(CONSOLE) && !nk_dock_is_split(&dock, home(CONSOLE)));
    check_tree();
    /* one floating window into the other, then the whole into the area */
    nk_dock_float(&dock, "Console", nk_rect(20, 20, 300, 300));
    rest(2);
    p = blank(COLORS);
    dock_to(p, CONSOLE, NK_DOCK_RIGHT);
    CHECK(home(COLORS) == home(CONSOLE) && dock.floats[home(COLORS)].shown.x == 20);
    p = middle(nk_dock_float_title(&dock, &ctx.style, home(COLORS)));
    dock_to(p, SCENE, NK_DOCK_CENTER);
    CHECK(group(COLORS) == group(SCENE) && group(CONSOLE) == group(SCENE) &&
        group(FILES) == group(SCENE));
    CHECK(shown[CONSOLE] || shown[COLORS]);
    for (i = 0; i < dock.float_count; ++i) CHECK(!dock.floats[i].used);
    CHECK(strcmp(text, layout()));
    close_stage();

    /* which window is on top */
    open_stage();
    nk_dock_float(&dock, "Colors", nk_rect(400, 100, 300, 300));
    nk_dock_float(&dock, "Console", nk_rect(500, 150, 300, 300));
    rest(2);
    p = nk_vec2(600, 300); /* in both */
    step(p.x, p.y, nk_false);
    CHECK(dock.floats[home(CONSOLE)].stack > dock.floats[home(COLORS)].stack);
    r = frame_of(COLORS);
    click(r.x + 30, r.y + 200);
    CHECK(dock.floats[home(CONSOLE)].stack < dock.floats[home(COLORS)].stack);
    p = middle(button[COLORS]);
    p.x = 600;
    step(p.x, p.y, nk_false);
    step(p.x, p.y, nk_true);
    CHECK(pressed_button[COLORS] && !pressed_button[CONSOLE]);
    step(p.x, p.y, nk_false);
    /* above an ordinary window after a click, and below it after the next */
    nk_dock_float(&dock, "Colors", nk_rect(380, 180, 160, 300));
    extra_window = nk_true;
    rest(2);
    click(390, 440);
    CHECK(ctx.end == nk_window_find(&ctx, "Colors"));
    click(590, 340);
    CHECK(ctx.end == nk_window_find(&ctx, "Extra"));
    close_stage();
}
static int commands_on(int surface)
{
    nk_select_surface(&ctx, surface);
    return count_commands();
}
/* Floating windows that are windows of the system. */
static void test_windows(void)
{
    struct nk_dock_window window, popup;
    struct nk_rect r;
    struct nk_vec2 p;
    int inside, main_part, i;
    open_stage();
    nk_dock_float(&dock, "Colors", nk_rect(1300, -200, 200, 200));
    combo_in = COLORS;
    rest(2);
    frame(500, 300, nk_false);
    CHECK(!nk_dock_get_window(&ctx, &dock, 0, &window)); /* nobody asked for it */
    CHECK(frame_of(COLORS).x < 1000 && frame_of(COLORS).y == 0);
    inside = count_commands();
    CHECK(commands_on(2) == 0 && commands_on(0) == inside);
    nk_clear(&ctx);

    own_windows = nk_true;
    rest(2);
    frame(500, 300, nk_false);
    CHECK(nk_dock_get_window(&ctx, &dock, 0, &window) && !window.popup);
    CHECK(!nk_dock_get_window(&ctx, &dock, 1, &popup));
    CHECK(same(window.bounds, nk_rect(1300, -200, 200, 200)));
    CHECK(window.surface && !strcmp(window.title, "Colors"));
    main_part = commands_on(0);
    CHECK(main_part > 0 && main_part < inside);
    CHECK(commands_on(window.surface) == inside - main_part);
    CHECK(commands_on(0) == main_part); /* as often as you like */
    nk_clear(&ctx);

    /* a menu that is larger than the window gets a window as well */
    p = middle(button[COLORS]);
    click(p.x, p.y + 32);
    frame(p.x, p.y + 32, nk_false);
    CHECK(nk_dock_get_window(&ctx, &dock, 1, &popup) && popup.popup);
    CHECK(popup.surface != window.surface && popup.bounds.h > 100 && popup.bounds.h < 150);
    CHECK(popup.bounds.y + popup.bounds.h > window.bounds.y + window.bounds.h);
    CHECK(commands_on(popup.surface) > 0);
    CHECK(commands_on(0) == main_part);
    nk_clear(&ctx);
    p = nk_vec2(popup.bounds.x + 50, popup.bounds.y + popup.bounds.h - 15);
    click(p.x, p.y);
    CHECK(chosen == 3);
    frame(p.x, p.y, nk_false);
    CHECK(!nk_dock_get_window(&ctx, &dock, 1, &popup));
    nk_clear(&ctx);

    /* it always lies above ordinary windows, and these feel no mouse there */
    combo_in = -1;
    extra_window = nk_true;
    nk_dock_float(&dock, "Colors", nk_rect(480, 180, 300, 300));
    rest(2);
    click(420, 300); /* raises the ordinary window */
    p = nk_vec2(550, 270);
    step(p.x, p.y, nk_false);
    step(p.x, p.y, nk_true);
    CHECK(!extra_pressed);
    step(p.x, p.y, nk_false);
    CHECK(!extra_pressed);
    p = middle(button[COLORS]);
    step(p.x, p.y, nk_false);
    step(p.x, p.y, nk_true);
    inside = pressed_button[COLORS];
    step(p.x, p.y, nk_false);
    CHECK(inside || pressed_button[COLORS]);
    for (i = 0; i < 3; ++i) { /* and still works beside it, every time */
        step(440, 270, nk_false);
        step(440, 270, nk_true);
        inside = extra_pressed;
        step(440, 270, nk_false);
        CHECK(inside + extra_pressed == 1);
    }
    extra_window = nk_false;

    /* far outside, docked into and moved back into the area */
    r = nk_rect(-900, 100, 300, 300);
    nk_dock_float(&dock, "Colors", r);
    nk_dock_float(&dock, "Console", nk_rect(-1400, 100, 300, 300));
    rest(2);
    CHECK(same(frame_of(COLORS), r));
    nk_dock_move_windows(&dock, nk_vec2(10, 20));
    rest(1);
    CHECK(frame_of(COLORS).x == -890 && frame_of(COLORS).y == 120);
    dock_to(blank(CONSOLE), COLORS, NK_DOCK_RIGHT);
    CHECK(home(CONSOLE) == home(COLORS));
    p = middle(nk_dock_float_title(&dock, &ctx.style, home(COLORS)));
    dock_to(p, SCENE, NK_DOCK_TOP);
    CHECK(!floats(COLORS) && !floats(CONSOLE));
    close_stage();
}
/* Drops Colors on a guide: the preview has to be the place it gets. */
static void drop_on(int target, enum nk_dock_side side)
{
    struct nk_rect title, guide, preview;
    int node;
    open_stage();
    title = frame_of(COLORS);
    drag(title.x + 50, title.y + 10, 400, 60);
    if (target >= 0) { /* over the group, then to the guide */
        struct nk_vec2 p = middle(group(target)->bounds);
        step(p.x, p.y, nk_true);
        guide = nk_dock_cross_guide(&dock, &ctx.style, dock.panels[find(target)].node, side);
    } else guide = nk_dock_edge_guide(&dock, &ctx.style, side);
    step(middle(guide).x, middle(guide).y, nk_true);
    CHECK(dock.has_target && dock.target_side == side && ctx.overlay.end == 0);
    node = dock.target == NK_DOCK_NONE ? dock.root : dock.target;
    preview = nk_dock_cut(&ctx.style, dock.nodes[node].bounds, dock.nodes[node].min,
        side, nk_dock_target_share(&dock, &ctx.style));
    CHECK(floats(COLORS));
    step(middle(guide).x, middle(guide).y, nk_false);
    rest(1);
    CHECK(!floats(COLORS) && shown[COLORS]);
    if (!floats(COLORS)) CHECK(same(preview, group(COLORS)->bounds));
    if (target >= 0 && side == NK_DOCK_CENTER) CHECK(group(COLORS) == group(target));
    check_tree();
    close_stage();
}
static void test_guides(void)
{
    int side, target;
    struct nk_rect title;
    for (side = NK_DOCK_LEFT; side <= NK_DOCK_CENTER; ++side)
        for (target = SCENE; target <= CONSOLE; ++target)
            drop_on(target, (enum nk_dock_side)side);
    for (side = NK_DOCK_LEFT; side < NK_DOCK_CENTER; ++side)
        drop_on(-1, (enum nk_dock_side)side);

    /* beside the guides it stays floating */
    open_stage();
    title = frame_of(COLORS);
    drag(title.x + 50, title.y + 10, 320, 60);
    CHECK(!dock.has_target);
    step(320, 60, nk_false);
    CHECK(floats(COLORS));

    /* guides are drawn while dragging, and the cursor above them */
    frame(320, 60, nk_false);
    side = count_commands();
    nk_clear(&ctx);
    drag(320, 60, 330, 90);
    frame(330, 90, nk_true);
    CHECK(count_commands() > side + 20);
    nk_clear(&ctx);
    {static struct nk_cursor arrow;
    const struct nk_command *cmd, *last = 0;
    arrow.size = nk_vec2(10, 10);
    nk_style_load_cursor(&ctx, NK_CURSOR_ARROW, &arrow);
    nk_style_show_cursor(&ctx);
    ctx.style.cursor_active = &arrow;
    frame(330, 90, nk_true);
    nk_foreach(cmd, &ctx) last = cmd;
    CHECK(last && last->type == NK_COMMAND_IMAGE);
    nk_clear(&ctx);
    nk_style_hide_cursor(&ctx);}
    step(330, 90, nk_false);

    /* everything taken out: one guide in the middle brings it back */
    for (target = 0; target < PANELS; ++target)
        nk_dock_float(&dock, names[target], nk_rect(10 + 40.0f * target, 10, 200, 200));
    rest(2);
    CHECK(dock.root == NK_DOCK_NONE);
    title = frame_of(COLORS);
    drag(title.x + 180, title.y + 10, 500, 350); /* the others cover the rest */
    CHECK(dock.has_target);
    step(500, 350, nk_false);
    rest(1);
    CHECK(!floats(COLORS) && group(COLORS)->bounds.w == 1000);
    check_tree();
    close_stage();
}
static void test_splitter(void)
{
    struct nk_rect gap, a;
    int root;
    open_stage();
    root = dock.root;
    gap = dock.nodes[root].splitter;
    drag(gap.x + 2, 300, gap.x + 102, 300);
    CHECK(dock.nodes[root].splitter.x == gap.x + 100);
    step(gap.x + 102, 300, nk_false);
    a = group(OBJECTS)->bounds;
    CHECK(NK_ABS(a.w - (gap.x + 100)) < 1 && group(SCENE)->bounds.x == a.w + gap.w);
    /* neither side becomes smaller than the minimum */
    drag(a.w + 2, 300, -500, 300);
    step(-500, 300, nk_false);
    CHECK(group(OBJECTS)->bounds.w == ctx.style.dock.min_size.x);
    drag(82, 300, 3000, 300);
    step(3000, 300, nk_false);
    CHECK(group(SCENE)->bounds.w == ctx.style.dock.min_size.x);
    check_tree();
    close_stage();
}
static void test_tabs(void)
{
    struct nk_vec2 p, q;
    int first;
    nk_uint before;
    open_stage();
    /* the wheel works in every docked panel, also in the last window */
    for (first = SCENE; first <= CONSOLE; ++first) {
        if (first == OBJECTS) continue;
        p = middle(group(first)->bounds);
        if (first == SCENE) p.x -= 200; /* Colors lies in the middle */
        step(p.x, p.y + 20, nk_false);
        step(p.x, p.y + 20, nk_false);
        wheel = -2;
        step(p.x, p.y + 20, nk_false);
        rest(1);
        CHECK(scroll[first] > 0);
    }
    before = scroll[FILES];

    p = middle(tab(OBJECTS));
    click(p.x, p.y);
    CHECK(shown[OBJECTS] && !shown[FILES]);
    rest(5);
    p = middle(tab(FILES));
    click(p.x, p.y);
    CHECK(shown[FILES] && scroll[FILES] == before); /* not forgotten */

    /* order: Objects, Files -> Files, Objects -> back */
    first = group(FILES)->first;
    CHECK(first == find(OBJECTS));
    p = middle(tab(FILES)); q = middle(tab(OBJECTS));
    drag(p.x, p.y, q.x - 15, q.y);
    step(q.x - 15, q.y, nk_false);
    CHECK(group(FILES)->first == find(FILES) && shown[FILES]);
    p = middle(tab(FILES)); q = middle(tab(OBJECTS));
    drag(p.x, p.y, q.x + 25, q.y);
    step(q.x + 25, q.y, nk_false);
    CHECK(group(FILES)->first == find(OBJECTS) && !floats(FILES));
    check_tree();
    close_stage();
}
static void test_hide(void)
{
    static char before[4096];
    struct nk_rect pin, r;
    struct nk_vec2 p;
    int name, i;
    for (name = SCENE; name <= CONSOLE; ++name) {
        if (name == OBJECTS) continue;
        open_stage();
        strcpy(before, layout());
        pin = nk_dock_pin(nk_dock_bar(&ctx.style, group(name)));
        click(middle(pin).x, middle(pin).y);
        step(500, 400, nk_false);
        rest(60);
        CHECK(group(name)->hidden && !shown[name]);
        if (name == FILES) CHECK(group(name)->edge == NK_DOCK_LEFT);
        if (name == CONSOLE) CHECK(group(name)->edge == NK_DOCK_BOTTOM);
        /* slides out in several frames */
        p = middle(tab(name));
        step(p.x, p.y, nk_false);
        CHECK(dock.flyout == find(name) && dock.slide < 1);
        rest(20);
        CHECK(shown[name] && dock.slide == 1);
        /* stays open while the mouse is on it, closes after it has left */
        r = nk_window_find(&ctx, names[name])->bounds;
        for (i = 0; i < 60; ++i) step(middle(r).x, middle(r).y, nk_false);
        CHECK(shown[name]);
        CHECK(nk_dock_nearest_edge(&dock, group(name)->bounds) <= NK_DOCK_BOTTOM);
        built[COLORS] = nk_false; /* it would be in the way */
        step(900, name == SCENE ? 650.0f : 100.0f, nk_false);
        rest(60);
        CHECK(!shown[name] && dock.flyout == NK_DOCK_NONE);
        built[COLORS] = nk_true;
        /* the pin brings it back to the very same place */
        step(p.x, p.y, nk_false);
        rest(20);
        r = nk_window_find(&ctx, names[name])->bounds;
        r.h = nk_dock_title_height(&ctx.style);
        pin = nk_dock_pin(r);
        click(middle(pin).x, middle(pin).y);
        CHECK(!group(name)->hidden && shown[name]);
        group(name)->size = 0;
        CHECK(!strcmp(before, layout()));
        close_stage();
    }
    /* a flyout can be pulled out by its title */
    open_stage();
    pin = nk_dock_pin(nk_dock_bar(&ctx.style, group(CONSOLE)));
    click(middle(pin).x, middle(pin).y);
    p = middle(tab(CONSOLE));
    step(p.x, p.y, nk_false);
    rest(20);
    r = nk_window_find(&ctx, "Console")->bounds;
    drag(r.x + 50, r.y + 10, 500, 200);
    step(500, 200, nk_false);
    CHECK(floats(CONSOLE));
    check_tree();
    close_stage();
}
static void test_input(void)
{
    struct nk_vec2 p;
    struct nk_rect r;
    int hits = 0, i;
    open_stage();
    /* widgets work in every docked panel */
    for (i = SCENE; i <= CONSOLE; ++i) {
        if (i == OBJECTS) continue;
        p = middle(button[i]);
        if (i == SCENE) p.x = button[i].x + 20;
        step(p.x, p.y, nk_false);
        step(p.x, p.y, nk_true);
        hits += pressed_button[i];
        step(p.x, p.y, nk_false);
        hits += pressed_button[i];
        CHECK(hits == 1);
        hits = 0;
    }
    /* a floating panel covers the docked one, also after a click below */
    r = button[SCENE];
    nk_dock_float(&dock, "Colors", nk_rect(r.x + 100, r.y - 40, 300, 200));
    rest(2);
    click(r.x + 20, r.y + 60);
    p = middle(button[COLORS]);
    CHECK(NK_INBOX(p.x, p.y, r.x, r.y - 20, r.w, r.h + 40));
    step(p.x, p.y, nk_false);
    step(p.x, p.y, nk_true);
    CHECK(pressed_button[COLORS] && !pressed_button[SCENE]);
    step(p.x, p.y, nk_false);

    /* ordinary windows lie above the docked panels and keep working */
    nk_dock_float(&dock, "Colors", nk_rect(700, 300, 200, 200));
    extra_window = nk_true;
    rest(3);
    step(500, 260, nk_false);
    step(500, 260, nk_true);
    hits = extra_pressed;
    step(500, 260, nk_false);
    CHECK(hits + extra_pressed == 1);
    click(300, 600); /* a docked panel is clicked: the order stays */
    step(500, 260, nk_false);
    step(500, 260, nk_true);
    hits = extra_pressed;
    step(500, 260, nk_false);
    CHECK(hits + extra_pressed == 1);

    /* the layout may be replaced while a panel is being built */
    nk_dock_float(&dock, "Scene", nk_rect(0, 0, 200, 200));
    rest(1);
    reset_inside = nk_true;
    rest(3);
    CHECK(!floats(SCENE) && shown[SCENE] && shown[CONSOLE] && shown[COLORS]);
    check_tree();
    close_stage();
}
/* Keyboard only: the mouse lies still in a corner. */
static void key(enum nk_keys k, nk_bool ctrl)
{
    int i;
    for (i = 0; i < 3; ++i) {
        nk_input_begin(&ctx);
        if (ctrl) nk_input_key(&ctx, NK_KEY_CTRL, i == 0);
        nk_input_key(&ctx, k, i == 0);
        key_frame = nk_true;
        step(ctx.input.mouse.pos.x, ctx.input.mouse.pos.y, nk_false);
    }
}
static nk_bool in_window(const char *name)
{
    return ctx.active && ctx.active == nk_window_find(&ctx, name);
}
static nk_bool go_to_window(const char *name)
{
    int i;
    for (i = 0; i < 12 && !in_window(name); ++i) key(NK_KEY_TAB, nk_true);
    return in_window(name);
}
/* Goes on with Tab until the frame is around this. */
static nk_bool go_to(struct nk_rect r)
{
    int i;
    for (i = 0; i < 30; ++i) {
        if (same(ctx.active->focus.bounds, r) && ctx.active->focus.item.id) return nk_true;
        key(NK_KEY_TAB, nk_false);
    }
    return nk_false;
}
static void test_keyboard(void)
{
    const char *const windows[] = {"Host", "Scene", "Files", "Console", "Colors"};
    struct nk_dock_node *node;
    float before;
    int i, root;
    open_stage();
    rest(2);
    for (i = 0; i < 5; ++i) CHECK(go_to_window(windows[i])); /* all have their turn */

    /* a tab: once shows it, twice goes in */
    CHECK(go_to_window("Host"));
    CHECK(go_to(tab(OBJECTS)));
    CHECK(shown[FILES] && !shown[OBJECTS]);
    key(NK_KEY_ENTER, nk_false);
    CHECK(shown[OBJECTS] && !shown[FILES] && in_window("Host"));
    CHECK(nk_dock_has_changed(&dock));
    key(NK_KEY_RIGHT, nk_false);
    CHECK(same(ctx.active->focus.bounds, tab(FILES)));
    key(NK_KEY_ENTER, nk_false);
    CHECK(shown[FILES] && in_window("Host"));
    key(NK_KEY_ENTER, nk_false);
    CHECK(in_window("Files") && !pressed_button[FILES]);
    key(NK_KEY_TAB, nk_false);
    CHECK(same(ctx.active->focus.bounds, button[FILES]));

    /* the border */
    CHECK(go_to_window("Host"));
    root = dock.root;
    CHECK(go_to(dock.nodes[root].splitter));
    before = dock.nodes[root].splitter.x;
    key(NK_KEY_ENTER, nk_false);
    for (i = 0; i < 3; ++i) key(NK_KEY_RIGHT, nk_false);
    CHECK(NK_ABS(dock.nodes[root].splitter.x - before - 30) < 2);
    for (i = 0; i < 200; ++i) key(NK_KEY_RIGHT, nk_false); /* there is an end */
    CHECK(shown[SCENE] && button[SCENE].x + button[SCENE].w <= area_w);
    for (i = 0; i < 200; ++i) key(NK_KEY_LEFT, nk_false);
    CHECK(shown[FILES]);
    key(NK_KEY_TEXT_RESET_MODE, nk_false);
    before = dock.nodes[root].splitter.x;
    key(NK_KEY_RIGHT, nk_false);
    CHECK(NK_ABS(dock.nodes[root].splitter.x - before) < 1);

    /* hides, slides out, goes back, stays again */
    CHECK(go_to_window("Host"));
    node = group(FILES);
    CHECK(go_to(nk_dock_pin(nk_dock_bar(&ctx.style, node))));
    key(NK_KEY_ENTER, nk_false);
    CHECK(group(FILES)->hidden && !shown[FILES] && in_window("Host"));
    CHECK(go_to(tab(FILES)));
    key(NK_KEY_ENTER, nk_false);
    rest(120);
    CHECK(shown[FILES] && in_window("Files"));
    CHECK(same(ctx.active->focus.bounds, button[FILES]));
    key(NK_KEY_ENTER, nk_false);
    rest(120);
    CHECK(shown[FILES]);
    key(NK_KEY_TEXT_RESET_MODE, nk_false);
    rest(2);
    CHECK(!shown[FILES] && in_window("Host"));
    key(NK_KEY_ENTER, nk_false);
    rest(120);
    CHECK(shown[FILES] && in_window("Files"));
    {   struct nk_rect title = ctx.active->bounds;
        title.h = nk_dock_title_height(&ctx.style);
        CHECK(go_to(nk_dock_pin(title)));
    }
    key(NK_KEY_ENTER, nk_false);
    rest(2);
    CHECK(!group(FILES)->hidden && shown[FILES]);

    /* a floating window */
    for (i = 0; i < 12; ++i) {
        key(NK_KEY_TAB, nk_true);
        if (ctx.active == nk_dock_float_window(&ctx, &dock, home(COLORS))) break;
    }
    CHECK(i < 12);
    CHECK(go_to(tab(COLORS)));
    key(NK_KEY_ENTER, nk_false);
    CHECK(in_window("Colors"));

    /* the mouse lies on the floating window, the keyboard works below it */
    dock.floats[home(COLORS)].bounds = nk_rect(300, 60, 400, 300);
    step(400, 120, nk_false);
    CHECK(go_to_window("Scene"));
    CHECK(go_to(button[SCENE]));
    scene_presses = 0;
    key(NK_KEY_ENTER, nk_false);
    CHECK(in_window("Scene") && scene_presses == 1);
    close_stage();
}
static void test_text(void)
{
    static char text[4096], broken[4096];
    nk_size len, i;
    int k;
    struct nk_rect pin;
    open_stage();
    pin = nk_dock_pin(nk_dock_bar(&ctx.style, group(CONSOLE)));
    click(middle(pin).x, middle(pin).y);
    CHECK(nk_dock_float(&dock, "a \\ b\nc", nk_rect(-5, 7, 100, 100)));
    CHECK(nk_dock_place(&dock, "\xD0\x9E\xD0\xB1\xD1\x94\xD0\xBA\xD1\x82\xD0\xB8",
        "Scene", NK_DOCK_RIGHT, 0.4f));
    len = nk_dock_save(&dock, 0, 0);
    CHECK(nk_dock_save(&dock, text, sizeof(text)) == len && strlen(text) == len);
    CHECK(nk_dock_save(&dock, broken, len) == len && !broken[0]); /* one too few */
    CHECK(nk_dock_save(&dock, broken, len + 1) == len && !strcmp(text, broken));

    /* there and back */
    CHECK(nk_dock_reset(&dock) && strcmp(text, layout()));
    CHECK(nk_dock_load(&dock, text, len) && !strcmp(text, layout()));
    check_tree();
    rest(2);
    CHECK(!strcmp(text, layout()));
    /* line ends of Windows */
    for (i = 0, k = 0; i <= len; ++i) {
        if (text[i] == '\n') broken[k++] = '\r';
        broken[k++] = text[i];
    }
    CHECK(nk_dock_load(&dock, broken, (nk_size)k - 1) && !strcmp(text, layout()));

    /* missing or cut off: the default layout */
    nk_dock_reset(&dock);
    strcpy(broken, layout());
    CHECK(!nk_dock_load(&dock, 0, 0) && !strcmp(broken, layout()));
    for (i = 0; i < len - 1; ++i) {
        char *copy = (char*)malloc(i + 1); /* finds reads behind the end */
        memcpy(copy, text, i);
        CHECK(!nk_dock_load(&dock, copy, i));
        free(copy);
        CHECK(!strcmp(broken, layout()));
    }
    {static const char *bad[] = {
        "neuklear-dock 1\nempty\nfloating 0\nend\n",
        "neuklear-dock 2\ntabs 0 0 open 0\nfloating 0\nend\n",
        "neuklear-dock 2\ntabs 1 1 open 0\npanel 0 0 0 0 A\nfloating 0\nend\n",
        "neuklear-dock 2\ntabs 1 0 open 0\npanel 0 0 0 0 A\nfloating 1\nwindow 0 0 9 9\ntabs 1 0 open 0\npanel 0 0 0 0 A\nend\n",
        "neuklear-dock 2\ncolumns 0\ntabs 1 0 open 0\npanel 0 0 0 0 A\ntabs 1 0 open 0\npanel 0 0 0 0 B\nfloating 0\nend\n",
        "neuklear-dock 2\ntabs 1 0 open 99999999999999999999\npanel 0 0 0 0 A\nfloating 0\nend\n",
        "neuklear-dock 2\nempty\nfloating 1\npanel 0 0 0 0 A\nend\n",
        "neuklear-dock 2\nempty\nfloating 1\nwindow 0 0 9 9\ntabs 1 0 left 90\npanel 0 0 0 0 A\nend\n",
        "neuklear-dock 2\nempty\nfloating 1\nwindow 0 0 9\ntabs 1 0 open 0\npanel 0 0 0 0 A\nend\n",
        "neuklear-dock 2\nempty\nfloating 1\nwindow 0 0 9 9\ntabs 1 0 open 0\npanel 0 0 0 0 \nend\n"};
    for (k = 0; k < (int)NK_LEN(bad); ++k)
        CHECK(!nk_dock_load(&dock, bad[k], strlen(bad[k])));}
    /* a tree that is far too deep */
    {char *deep = (char*)malloc(200000);
    strcpy(deep, "neuklear-dock 2\n");
    for (k = 0, i = strlen(deep); k < 15000; ++k, i += 11) memcpy(deep + i, "columns 50 ", 11);
    CHECK(!nk_dock_load(&dock, deep, i));
    free(deep);}
    /* random damage: refused or sound, never a crash */
    srand(1);
    for (k = 0; k < 20000; ++k) {
        int n = 1 + rand() % 3;
        memcpy(broken, text, len);
        while (n--) broken[(nk_size)rand() % len] = (char)(rand() % 4 ? "0159 \n-"[rand() % 7] : rand());
        nk_dock_load(&dock, broken, len);
        if (k % 50 == 0) {check_tree(); rest(2);}
    }
    /* without a default everything floats */
    nk_dock_free(&dock);
    nk_dock_init_default(&dock);
    CHECK(!nk_dock_load(&dock, "x", 1));
    rest(3);
    CHECK(dock.root == NK_DOCK_NONE && shown[SCENE] && shown[CONSOLE]);
    close_stage();
}
static void test_memory(void)
{
    static char text[4096], other[4096];
    int i;
    open_stage();
    strcpy(text, layout());
    nk_dock_place(&dock, "Scene", "Console", NK_DOCK_CENTER, 0);
    strcpy(other, layout());
    for (i = 0; i < 20; ++i) { /* each allocation of a load fails once */
        nk_bool ok;
        fail_after = i;
        ok = nk_dock_replace_layout(&dock, text, strlen(text));
        fail_after = -1;
        if (ok) break;
        CHECK(!strcmp(other, layout()));
    }
    CHECK(i > 1 && i < 20 && !strcmp(text, layout()));
    fail_after = 0;
    CHECK(!nk_dock_set_default(&dock));
    for (i = 0; i < 12; ++i) {
        char name[16];
        sprintf(name, "New %d", i);
        nk_dock_place(&dock, name, 0, NK_DOCK_LEFT, 0.5f);
        check_tree();
    }
    fail_after = -1;
    rest(2);
    close_stage();
}
static nk_bool own_windows_wanted;
/* Somebody drags wildly for a long time. */
static void test_random(void)
{
    int i;
    float x = 500, y = 350;
    nk_bool down = nk_false;
    open_stage();
    own_windows = own_windows_wanted;
    srand(7);
    for (i = 0; i < 60000; ++i) {
        switch (rand() % 12) {
        case 0: down = !down; break;
        case 1: { /* go where something happens */
            const int p = rand() % dock.panel_count;
            struct nk_rect r = dock.panels[p].tab;
            const struct nk_window *win = nk_window_find(&ctx, dock.panels[p].name);
            if (dock.panels[p].node == NK_DOCK_NONE) break;
            if (rand() % 4 == 0 && win) {r = win->bounds; r.h = 25;}
            else if (rand() % 3 == 0) r = nk_dock_pin(nk_dock_bar(&ctx.style, &dock.nodes[dock.panels[p].node]));
            x = middle(r).x; y = middle(r).y;
        } break;
        case 2: {
            const int g = nk_dock_group_at(&dock, nk_vec2(x, y));
            const struct nk_rect r = rand() % 2 && g != NK_DOCK_NONE ?
                nk_dock_cross_guide(&dock, &ctx.style, g, (enum nk_dock_side)(rand() % 5)) :
                nk_dock_edge_guide(&dock, &ctx.style, (enum nk_dock_side)(rand() % 4));
            x = middle(r).x; y = middle(r).y;
        } break;
        case 3: x = (float)(rand() % 1200 - 100); y = (float)(rand() % 900 - 100); break;
        case 4: if (rand() % 20 == 0) built[rand() % PANELS] ^= 1; break;
        case 5: if (rand() % 20 == 0) {area_w = (float)(rand() % 1400); area_h = (float)(rand() % 1000);} break;
        case 6: if (rand() % 100 == 0) extra_window = !extra_window; break;
        default: x += (float)(rand() % 21 - 10); y += (float)(rand() % 21 - 10);
        }
        step(x, y, down);
        if (i % 20 == 0) check_tree();
        if (i % 500 == 0) {
            static char text[4096];
            strcpy(text, layout());
            CHECK(nk_dock_load(&dock, text, strlen(text)) && !strcmp(text, layout()));
        }
    }
    close_stage();
}
static void run(const char *name, void (*test)(void))
{
    const int before = failures;
    printf("%s\n", name);
    test();
    if (before == failures) printf("  ok\n");
}
int main(void)
{
    setvbuf(stdout, 0, _IONBF, 0);
    run("layout", test_layout);
    run("undock", test_undock);
    run("floating", test_floating);
    run("windows", test_windows);
    run("guides", test_guides);
    run("splitter", test_splitter);
    run("tabs", test_tabs);
    run("auto-hide", test_hide);
    run("input", test_input);
    run("keyboard", test_keyboard);
    run("text", test_text);
    run("memory", test_memory);
    run("random", test_random);
    own_windows_wanted = nk_true;
    run("random windows", test_random);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
