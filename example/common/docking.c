/* The panels of a small level editor. Call docking_setup() once and
 * docking_panels() between nk_dock_begin() and nk_dock_end(). */

struct docking_object {
    const char *name;
    float x, y, size; /* parts of the scene, 0..1 */
    struct nk_colorf color;
    nk_bool round;
};

static struct docking_object docking_objects[] = {
    {"Wall", 0.50f, 0.20f, 0.12f, {0.55f, 0.55f, 0.60f, 1}, nk_false},
    {"Door", 0.30f, 0.50f, 0.08f, {0.60f, 0.40f, 0.20f, 1}, nk_false},
    {"Lamp", 0.70f, 0.45f, 0.05f, {0.95f, 0.85f, 0.35f, 1}, nk_true},
    {"Player", 0.50f, 0.75f, 0.06f, {0.30f, 0.65f, 0.90f, 1}, nk_true}
};
static int docking_selected = 3;

/* The default layout: the program shows it until the user changes it. */
static void
docking_setup(struct nk_dock *dock)
{
    nk_dock_place(dock, "Text editor", 0, NK_DOCK_CENTER, 0);
    nk_dock_place(dock, "Scene", "Text editor", NK_DOCK_CENTER, 0);
    nk_dock_place(dock, "Files", 0, NK_DOCK_BOTTOM, 0.25f);
    nk_dock_place(dock, "Console", "Files", NK_DOCK_CENTER, 0);
    nk_dock_place(dock, "Objects", 0, NK_DOCK_LEFT, 0.18f);
    nk_dock_place(dock, "Properties", 0, NK_DOCK_RIGHT, 0.22f);
    nk_dock_place(dock, "Style", "Properties", NK_DOCK_BOTTOM, 0.6f);
    nk_dock_place(dock, "Windows", "Properties", NK_DOCK_CENTER, 0);
    nk_dock_set_default(dock);
}

static void
docking_scene(struct nk_context *ctx)
{
    const struct nk_input *in = &ctx->input;
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    struct nk_rect all;
    float unit;
    int i;
    nk_layout_row_dynamic(ctx, nk_window_get_content_region(ctx).h - 8, 1);
    if (!nk_widget(&all, ctx)) return;
    unit = NK_MIN(all.w, all.h);
    nk_fill_rect(out, all, 0, nk_rgb(32, 34, 38));
    for (i = 1; i < 16; ++i) {
        const float x = all.x + all.w * (float)i / 16;
        const float y = all.y + all.h * (float)i / 16;
        nk_stroke_line(out, x, all.y, x, all.y + all.h, 1, nk_rgb(45, 48, 54));
        nk_stroke_line(out, all.x, y, all.x + all.w, y, 1, nk_rgb(45, 48, 54));
    }
    for (i = 0; i < (int)NK_LEN(docking_objects); ++i) {
        const struct docking_object *o = &docking_objects[i];
        const float s = o->size * unit;
        const struct nk_rect r = nk_rect(all.x + o->x * all.w - s,
            all.y + o->y * all.h - s, 2 * s, 2 * s);
        if (o->round) nk_fill_circle(out, r, nk_rgba_cf(o->color));
        else nk_fill_rect(out, r, 0, nk_rgba_cf(o->color));
        if (i == docking_selected)
            nk_stroke_rect(out, nk_rect(r.x - 4, r.y - 4, r.w + 8, r.h + 8),
                0, 2, nk_rgb(255, 160, 40));
        if (!(ctx->current->layout->flags & NK_WINDOW_ROM) &&
            nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT) &&
            nk_input_is_mouse_click_in_rect(in, NK_BUTTON_LEFT, r))
            docking_selected = i;
    }
}

static void
docking_properties(struct nk_context *ctx)
{
    struct docking_object *o = &docking_objects[docking_selected];
    const float row = ctx->style.font->height + 12;
    nk_layout_row_dynamic(ctx, row, 1);
    nk_label(ctx, o->name, NK_TEXT_LEFT);
    nk_property_float(ctx, "X:", 0, &o->x, 1, 0.05f, 0.005f);
    nk_property_float(ctx, "Y:", 0, &o->y, 1, 0.05f, 0.005f);
    nk_property_float(ctx, "Size:", 0.02f, &o->size, 0.4f, 0.02f, 0.002f);
    nk_checkbox_label(ctx, "Round", &o->round);
    nk_layout_row_dynamic(ctx, 120, 1);
    o->color = nk_color_picker(ctx, o->color, NK_RGB);
}

static void
docking_panels(struct nk_context *ctx, struct nk_dock *dock)
{
    const float row = ctx->style.font->height + 10;
    int i;
    if (nk_dock_panel_begin(ctx, dock, "Scene", NK_WINDOW_NO_SCROLLBAR))
        docking_scene(ctx);
    nk_dock_panel_end(ctx, dock);

    if (nk_dock_panel_begin(ctx, dock, "Objects", 0)) {
        nk_layout_row_dynamic(ctx, row, 1);
        for (i = 0; i < (int)NK_LEN(docking_objects); ++i)
            if (nk_select_label(ctx, docking_objects[i].name, NK_TEXT_LEFT,
                i == docking_selected)) docking_selected = i;
    }
    nk_dock_panel_end(ctx, dock);

    if (nk_dock_panel_begin(ctx, dock, "Properties", 0))
        docking_properties(ctx);
    nk_dock_panel_end(ctx, dock);

    if (nk_dock_panel_begin(ctx, dock, "Console", 0)) {
        nk_layout_row_dynamic(ctx, row, 1);
        nk_label(ctx, "Drag a tab or title: the panel comes loose.", NK_TEXT_LEFT);
        nk_label(ctx, "Drop it on an arrow to dock it, anywhere else it floats.", NK_TEXT_LEFT);
        nk_label(ctx, "The pin hides a panel at the edge.", NK_TEXT_LEFT);
        nk_labelf(ctx, NK_TEXT_LEFT, "Selected: %s", docking_objects[docking_selected].name);
    }
    nk_dock_panel_end(ctx, dock);

    if (nk_dock_panel_begin(ctx, dock, "Files", 0)) {
        nk_layout_row_dynamic(ctx, row, 1);
        if (nk_tree_push(ctx, NK_TREE_NODE, "levels", NK_MAXIMIZED)) {
            nk_label(ctx, "first.map", NK_TEXT_LEFT);
            nk_label(ctx, "second.map", NK_TEXT_LEFT);
            nk_tree_pop(ctx);
        }
        if (nk_tree_push(ctx, NK_TREE_NODE, "textures", NK_MINIMIZED)) {
            for (i = 1; i <= 20; ++i)
                nk_labelf(ctx, NK_TEXT_LEFT, "stone_%02d.png", i);
            nk_tree_pop(ctx);
        }
    }
    nk_dock_panel_end(ctx, dock);
}
