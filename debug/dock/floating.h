/*
 * floating.h - panels that float, also as windows of the system. Part of
 * test_dock.c.
 */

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
