/*
 * nodes.h - the node editor, a large font and a narrow window. Part of
 * test_editors.c.
 */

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
