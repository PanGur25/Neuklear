/*
 * stage.h - the window with five panels, and a mouse for it. Part of
 * test_dock.c.
 */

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
/* a bar above the area with a menu that hangs into it; less than 0: none */
enum { MENU_ITEMS = 5 };
static float menu_x = -1, slider_value = 50;
static int menu_chosen;
static nk_bool dock_first, hovered_button[PANELS];
static struct nk_rect menu_button, menu_items[MENU_ITEMS];

static float text_width(nk_handle h, float height, const char *s, int len)
{
    (void)h; (void)height; (void)s;
    return (float)len * 7;
}
static int combo_in, chosen;
static nk_bool own_windows;
static nk_bool key_frame; /* the keys of this frame are there already */
static int scene_presses;
static void build_menu(void)
{
    int i;
    memset(menu_items, 0, sizeof(menu_items));
    if (menu_x < 0) return;
    if (nk_begin(&ctx, "Bar", nk_rect(menu_x, -40, 300, 40),
        NK_WINDOW_BACKGROUND | NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_static(&ctx, 25, 100, 1);
        menu_button = nk_widget_bounds(&ctx);
        if (nk_menu_begin_label(&ctx, "Edit", NK_TEXT_LEFT, nk_vec2(150, 300))) {
            nk_layout_row_dynamic(&ctx, 20, 1);
            for (i = 0; i < MENU_ITEMS; ++i) {
                menu_items[i] = nk_widget_bounds(&ctx);
                if (nk_menu_item_label(&ctx, "Item", NK_TEXT_LEFT)) menu_chosen = i;
            }
            nk_menu_end(&ctx);
        }
    }
    nk_end(&ctx);
}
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
    if (!dock_first) build_menu();
    nk_dock_begin(&ctx, &dock, "Host", nk_rect(0, 0, area_w, area_h));
    for (i = 0; i < PANELS; ++i) {
        shown[i] = pressed_button[i] = hovered_button[i] = nk_false;
        if (!built[i]) continue;
        shown[i] = nk_dock_panel_begin(&ctx, &dock, names[i], 0);
        if (shown[i]) {
            nk_layout_row_dynamic(&ctx, 30, 1);
            button[i] = nk_widget_bounds(&ctx);
            pressed_button[i] = nk_button_label(&ctx, "Button");
            hovered_button[i] = nk_item_is_hovered(&ctx);
            if (menu_x >= 0) nk_slider_float(&ctx, 0, &slider_value, 100, 1);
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
    if (dock_first) build_menu();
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
