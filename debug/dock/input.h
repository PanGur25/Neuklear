/*
 * input.h - mouse and keyboard. Part of test_dock.c.
 */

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
