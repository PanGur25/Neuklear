/*
 * groups.h - guides, splitters, tabs and hidden panels. Part of test_dock.c.
 */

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
