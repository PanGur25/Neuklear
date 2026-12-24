/*
 * nodes.h - the node editor. Part of test_modules.c.
 */

static int nodes_filled;
static void fill_node(struct nk_context *c, struct nk_node *node, float zoom, void *userdata)
{
    CHECK(userdata == (void*)&nodes_filled);
    nk_layout_row_dynamic(c, 25 * zoom, 1);
    nk_label(c, node->title, NK_TEXT_LEFT);
    ++nodes_filled;
}
static void show_nodes(struct nk_node_editor *e, const struct nk_node_program *program)
{
    static struct nk_style before;
    input(890, 590, 0, NK_KEY_NONE);
    before = ctx.style;
    if (nk_begin(&ctx, "Nodes", nk_rect(0, 0, 900, 600), NK_WINDOW_NO_SCROLLBAR))
        nk_node_editor_show(&ctx, e, program);
    CHECK(!memcmp(&before, &ctx.style, sizeof(before)));
    nk_end(&ctx);
    nk_clear(&ctx);
}
static struct nk_vec2 menu_at;
static void node_menu(struct nk_context *c, struct nk_node_editor *e, struct nk_vec2 at,
    void *userdata)
{
    NK_UNUSED(userdata);
    if (!nk_contextual_item_label(c, "New", NK_TEXT_CENTERED)) return;
    menu_at = at;
    nk_node_editor_add(e, "New", nk_rect(at.x, at.y, 100, 80), 1, 1);
}
/* The right button opens the menu, the left one takes its first line. */
static void test_node_menu(void)
{
    static struct nk_node_editor e;
    struct nk_node_program program = {0, node_menu, 0};
    int i;
    nk_node_editor_init(&e);
    e.zoom = 0.5f;
    e.scrolling = nk_vec2(30, 40);
    for (i = 0; i < 12; ++i) {
        const int x = i < 6 ? 400 : 440, y = i < 6 ? 300 : 316;
        nk_input_begin(&ctx);
        nk_input_motion(&ctx, x, y);
        nk_input_button(&ctx, NK_BUTTON_RIGHT, x, y, i == 2);
        nk_input_button(&ctx, NK_BUTTON_LEFT, x, y, i == 8);
        nk_input_end(&ctx);
        if (nk_begin(&ctx, "Nodes", nk_rect(0, 0, 900, 600), NK_WINDOW_NO_SCROLLBAR))
            nk_node_editor_show(&ctx, &e, &program);
        nk_end(&ctx);
        nk_clear(&ctx);
    }
    CHECK(e.node_count == 1);
    /* the place in the window without its padding, then zoom and scrolling */
    CHECK(menu_at.x == (400 - ctx.style.window.padding.x) * 2 + 30);
    CHECK(menu_at.y > 300 * 2 && menu_at.y <= 300 * 2 + 40);
}
/* With the middle button held, a node and the grid follow the mouse. */
static void drag_view(struct nk_node_editor *e, int x, int y, nk_bool down)
{
    nk_input_begin(&ctx);
    nk_input_motion(&ctx, x, y);
    nk_input_button(&ctx, NK_BUTTON_MIDDLE, x, y, down);
    nk_input_end(&ctx);
    if (nk_begin(&ctx, "Nodes", nk_rect(0, 0, 900, 600), NK_WINDOW_NO_SCROLLBAR))
        nk_node_editor_show(&ctx, e, 0);
    nk_end(&ctx);
    nk_clear(&ctx);
}
static void test_node_view(void)
{
    static const float zooms[] = {1, 0.5f, 2};
    int i;
    for (i = 0; i < 3; ++i) {
        static struct nk_node_editor e;
        const struct nk_node *node;
        struct nk_vec2 before;
        nk_node_editor_init(&e);
        e.zoom = zooms[i];
        node = nk_node_editor_add(&e, "A", nk_rect(300, 200, 100, 80), 0, 0);
        drag_view(&e, 200, 200, nk_false);
        drag_view(&e, 200, 200, nk_true);
        before = nk_vec2((node->bounds.x - e.scrolling.x) * e.zoom,
            (node->bounds.y - e.scrolling.y) * e.zoom);
        drag_view(&e, 260, 170, nk_true);
        drag_view(&e, 240, 220, nk_true);
        drag_view(&e, 240, 220, nk_false);
        CHECK(NK_ABS((node->bounds.x - e.scrolling.x) * e.zoom - before.x - 40) < 0.01f);
        CHECK(NK_ABS((node->bounds.y - e.scrolling.y) * e.zoom - before.y - 20) < 0.01f);
    }
}
static void test_nodes(void)
{
    static struct nk_node_editor e, other;
    struct nk_node_program program;
    struct nk_node *a, *b, *c;
    int i, id;
    program.content = fill_node;
    program.menu = 0;
    program.userdata = &nodes_filled;
    nk_node_editor_init(&e);
    nk_node_editor_init(&other);
    show_nodes(&e, 0); /* nothing inside, nothing from the program */
    a = nk_node_editor_add(&e, "A", nk_rect(10, 10, 180, 100), 0, 1);
    b = nk_node_editor_add(&e, "a title that is much longer than the place for it",
        nk_rect(300, 10, 180, 100), 2, 1);
    c = nk_node_editor_add(&e, "C", nk_rect(600, 10, 180, 100), 1, 0);
    CHECK(a && b && c && a->id && a->id != b->id && b->id != c->id);
    CHECK(strlen(b->title) == sizeof(b->title) - 1);
    CHECK(nk_node_editor_link(&e, a->id, 0, b->id, 0));
    CHECK(nk_node_editor_link(&e, a->id, 0, b->id, 1));
    CHECK(nk_node_editor_link(&e, b->id, 0, c->id, 0));
    CHECK(!nk_node_editor_link(&e, a->id, 1, b->id, 0)); /* no such slot */
    CHECK(!nk_node_editor_link(&e, a->id, 0, b->id, 2));
    CHECK(!nk_node_editor_link(&e, 77, 0, b->id, 0));
    CHECK(e.link_count == 3);
    CHECK(nk_node_editor_link(&e, a->id, 0, c->id, 0)); /* takes the place */
    CHECK(e.link_count == 3);
    nk_node_editor_unlink(&e, b->id, 1);
    nk_node_editor_unlink(&e, b->id, 1);
    CHECK(e.link_count == 2);

    nk_node_editor_add(&other, "Other", nk_rect(10, 10, 100, 100), 1, 1);
    e.zoom = 0.5f;
    show_nodes(&e, &program);
    CHECK(nodes_filled == 3);
    show_nodes(&other, &program);
    CHECK(nodes_filled == 4);

    id = a->id;
    e.selected = a;
    nk_node_editor_remove(&e, id);
    CHECK(e.node_count == 2 && e.link_count == 0 && !e.selected);
    CHECK(!nk_node_editor_find(&e, id) && nk_node_editor_find(&e, b->id) == b);
    show_nodes(&e, &program);
    for (i = 0; nk_node_editor_add(&e, "", nk_rect(0, 0, 50, 50), 0, 0); ++i);
    CHECK(e.node_count == NK_NODE_EDITOR_NODES && i == NK_NODE_EDITOR_NODES - 2);
    while (e.begin) nk_node_editor_remove(&e, e.begin->id);
    CHECK(!e.end && !e.node_count);
    show_nodes(&e, &program);
}
