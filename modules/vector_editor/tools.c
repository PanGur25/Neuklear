/* The buttons above the drawing and the lines below it. */

static void
nkve_tools_path(struct nk_context *ctx, struct nk_vector_editor *e, float line)
{
    const nk_bool was_closed = e->path.closed;
    nk_layout_row_dynamic(ctx, line, 4);
    nk_labelf(ctx, NK_TEXT_LEFT, "Anchors: %d", e->path.count);
    if (e->path.count > 1) {
        nk_checkbox_label(ctx, "Closed", &e->path.closed);
        if (!was_closed != !e->path.closed)
            nk_vector_editor_commit(e, e->path.closed ? NK_VECTOR_CLOSE : NK_VECTOR_OPEN);
    } else nk_spacer(ctx);
    if (nk_button_label(ctx, "Undo")) nk_vector_editor_undo(e);
    if (nk_button_label(ctx, "Redo")) nk_vector_editor_redo(e);
}

static void
nkve_tools_view(struct nk_context *ctx, struct nk_vector_editor *e, float line)
{
    nk_layout_row_dynamic(ctx, line, 3);
    nk_checkbox_label(ctx, "Grid", &e->show_grid);
    nk_checkbox_label(ctx, "Snap to grid", &e->snap);
    if (nk_button_label(ctx, "Reset view")) {
        e->zoom = 1;
        e->scrolling = nk_vec2(0, 0);
    }
    nk_layout_row_dynamic(ctx, line, 2);
    nk_property_float(ctx, "Grid size", 1, &e->grid_size, 500, 1, 0.5f);
    nk_property_float(ctx, "Zoom", e->zoom_min, &e->zoom, e->zoom_max, 0.1f, 0.01f);
}

static void
nkve_tools_style(struct nk_context *ctx, struct nk_vector_style *style, float line)
{
    nk_color_row(ctx, "Background", &style->background);
    nk_color_row(ctx, "Grid", &style->grid);
    nk_color_row(ctx, "Border", &style->border);
    nk_color_row(ctx, "Line", &style->line);
    nk_color_row(ctx, "Anchor", &style->anchor);
    nk_color_row(ctx, "Anchor border", &style->anchor_border);
    nk_color_row(ctx, "Selected anchor", &style->selected);
    nk_color_row(ctx, "Handle", &style->handle);
    nk_layout_row_dynamic(ctx, line, 3);
    nk_property_float(ctx, "Line", 1, &style->line_thickness, 20, 1, 0.1f);
    nk_property_float(ctx, "Anchor", 4, &style->anchor_size, 40, 1, 0.1f);
    nk_property_float(ctx, "Handle", 4, &style->handle_size, 40, 1, 0.1f);
}

/* Whether five elements fit beside each other, the longest with this word. */
static nk_bool
nkve_five_fit(const struct nk_context *ctx, const char *word)
{
    const struct nk_style_button *b = &ctx->style.button;
    const struct nk_user_font *font = ctx->style.font;
    const float width = font->width(font->userdata, font->height, word, (int)strlen(word)) +
        2 * (b->padding.x + b->border + b->rounding) + 2;
    return 5 * width + 4 * ctx->style.window.spacing.x <= nk_layout_widget_bounds(ctx).w;
}

NK_API void
nk_vector_editor_tools(struct nk_context *ctx, struct nk_vector_editor *e)
{
    static const char *const kinds[] = {"Corner", "Aligned", "Mirrored"};
    const float line = ctx->style.font->height + 10;
    const nk_bool five = nkve_five_fit(ctx, "Delete Handles");
    int i;
    nkve_new_frame(ctx, e);
    nk_layout_row_dynamic(ctx, line, 5);
    if (nk_option_label(ctx, "Select", e->tool == NK_VECTOR_SELECT)) e->tool = NK_VECTOR_SELECT;
    if (nk_option_label(ctx, "Pen", e->tool == NK_VECTOR_PEN)) e->tool = NK_VECTOR_PEN;
    nk_spacer(ctx);
    if (nk_button_label(ctx, "Clear")) nk_vector_editor_clear(e);
    if (nk_button_label(ctx, "Seed")) nk_vector_editor_seed(e);
    nk_layout_row_dynamic(ctx, line, five ? 5 : 3);
    for (i = 0; i < 3; ++i)
        if (nk_option_label(ctx, kinds[i], (int)e->kind == i) && (int)e->kind != i)
            nk_vector_editor_set_kind(e, (enum nk_vector_kind)i);
    if (!five) nk_layout_row_dynamic(ctx, line, 2);
    if (nk_button_label(ctx, "Add Handles")) nk_vector_editor_add_handles(e);
    if (nk_button_label(ctx, "Delete Handles")) nk_vector_editor_delete_handles(e);

    if (nk_tree_push(ctx, NK_TREE_NODE, "Path", NK_MINIMIZED)) {
        nkve_tools_path(ctx, e, line);
        nk_tree_pop(ctx);
    }
    if (nk_tree_push(ctx, NK_TREE_NODE, "View", NK_MINIMIZED)) {
        nkve_tools_view(ctx, e, line);
        nk_tree_pop(ctx);
    }
    if (nk_tree_push(ctx, NK_TREE_NODE, "Style", NK_MINIMIZED)) {
        nkve_tools_style(ctx, &e->style, line);
        nk_tree_pop(ctx);
    }
}

NK_API void
nk_vector_editor_status(struct nk_context *ctx, const struct nk_vector_editor *e)
{
    static const char *const words[] = {"false", "true"};
    const float line = ctx->style.font->height + 2;
    nk_layout_row_dynamic(ctx, line, 1);
    nk_labelf(ctx, NK_TEXT_LEFT, "changed=%s committed=%s capture mouse=%s keyboard=%s",
        words[e->changed != 0], words[e->committed != 0], words[e->wants_mouse != 0],
        words[e->wants_keyboard != 0]);
    nk_labelf(ctx, NK_TEXT_LEFT, "undo steps=%d last=%s active=%s anchor=%d",
        nk_vector_editor_undo_steps(e), nk_vector_action_name(e->last),
        nk_vector_action_name(e->active), e->active_anchor);
    nk_layout_row_dynamic(ctx, line * 2, 1);
    nk_label_wrap(ctx, "Select: drag anchors/handles, Shift-click or box-select anchors, "
        "Delete removes selection. Mouse wheel zooms, middle mouse pans.");
    nk_label_wrap(ctx, "Pen: click anchors, click-drag handles, hold Shift while dragging to "
        "snap handles to 45 degrees, click first anchor to close.");
}
