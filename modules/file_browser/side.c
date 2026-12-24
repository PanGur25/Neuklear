/* The column at the left with the places. */
#define NKFB_SIDE_ROW 24.0f

/* Heading of a card; returns whether the card is open. */
static int
nkfb_side_heading(struct nk_context *ctx, struct nkfb_place_list *list, const char *title,
    int rows)
{
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    struct nk_rect r;
    struct nkfb_touch t;
    float height = 30;
    if (!list->closed) height += (float)rows * NKFB_SIDE_ROW + (rows ? 8 : 0);
    nk_layout_row_dynamic(ctx, 30, 1);
    t = nkfb_touch_next(ctx, &r, title);
    if (t.visible) {
        nk_fill_rect(out, nk_rect(r.x, r.y, r.w, height), nkfb_look.rounding, nkfb_look.card);
        nkfb_draw_icon(out, list->closed ? NKFB_ICON_CLOSED : NKFB_ICON_OPENED,
            nk_rect(r.x + 8, r.y + 9, 12, 12), nkfb_look.dim);
        nkfb_draw_label(ctx, nk_rect(r.x + 28, r.y, r.w - 34, r.h), title,
            NK_TEXT_ALIGN_LEFT, nkfb_look.text);
        if (t.clicked) list->closed = !list->closed;
    }
    return !list->closed;
}

/* One place. Returns 1 if it was clicked, 2 if it shall be removed. */
static int
nkfb_side_row(struct nk_context *ctx, const struct nkfb_place *place, int chosen,
    int removable)
{
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    struct nk_rect r, cross;
    struct nkfb_touch t;
    nk_layout_row_dynamic(ctx, NKFB_SIDE_ROW, 1);
    t = nkfb_touch_next(ctx, &r, place->path);
    if (!t.visible) return 0;
    if (removable && t.focused && nk_input_is_key_pressed(&ctx->input, NK_KEY_DEL))
        return 2;
    r.x += 6; r.w -= 12;
    if (chosen) nk_fill_rect(out, r, nkfb_look.rounding, nkfb_look.accent);
    else if (t.hover) nk_fill_rect(out, r, nkfb_look.rounding, nkfb_look.hover);
    nkfb_draw_icon(out, place->icon, nk_rect(r.x + 8, r.y + 3, 18, 18),
        place->icon == NKFB_ICON_FOLDER && !chosen ? nkfb_look.folder : nkfb_look.text);
    removable = removable && t.hover;
    nkfb_draw_label(ctx, nk_rect(r.x + 34, r.y, r.w - (removable ? 60 : 38), r.h),
        place->name, NK_TEXT_ALIGN_LEFT, nkfb_look.text);
    if (removable) {
        cross = nk_rect(r.x + r.w - 21, r.y + 4, 16, 16);
        t.clicked = t.clicked && !nkfb_touch_rect(ctx, cross).clicked;
        nkfb_draw_icon(out, NKFB_ICON_REMOVE, cross,
            nkfb_touch_rect(ctx, cross).hover ? nkfb_look.text : nkfb_look.dim);
        if (nkfb_touch_rect(ctx, cross).clicked) return 2;
    }
    return t.clicked;
}

static void
nkfb_side_draw(struct nk_context *ctx, struct nk_file_browser *b, struct nk_rect place)
{
    static const char *const titles[] =
        {"Bookmarks", "System", "Volumes", "Recent"};
    int g, i;
    nk_layout_space_push(ctx, place);
    if (!nk_group_begin(ctx, "Places", 0)) return;
    for (g = 0; g < NKFB_PLACES_GROUPS; ++g) {
        struct nkfb_place_list *list = &b->places.lists[g];
        const int is_open = nkfb_side_heading(ctx, list, titles[g],
            list->count + (g == NKFB_PLACES_BOOKMARKS));
        for (i = 0; is_open && i < list->count; ++i) {
            const int action = nkfb_side_row(ctx, &list->items[i],
                !strcmp(list->items[i].path, b->folder.path),
                g == NKFB_PLACES_BOOKMARKS);
            if (action == 2) {
                nkfb_place_remove(list, i);
                break;
            }
            if (action == 1) { /* this may change the list */
                nkfb_browser_go(b, list->items[i].path);
                break;
            }
        }
        if (is_open && g == NKFB_PLACES_BOOKMARKS) {
            nk_layout_space_begin(ctx, NK_STATIC, NKFB_SIDE_ROW, 1);
            if (nkfb_draw_button(ctx, nk_rect(6, 0,
                nk_layout_space_bounds(ctx).w - 12, NKFB_SIDE_ROW), NKFB_ICON_ADD,
                "Add bookmark", nkfb_place_find(list, b->folder.path) < 0 ?
                NKFB_BUTTON_PLAIN : NKFB_BUTTON_OFF, 0))
                nkfb_place_add(list, b->folder.path, 0, NKFB_ICON_FOLDER);
            nk_layout_space_end(ctx);
        }
        nk_layout_row_dynamic(ctx, is_open && (list->count ||
            g == NKFB_PLACES_BOOKMARKS) ? 14.0f : 6.0f, 1);
        nk_spacer(ctx);
    }
    nk_group_end(ctx);
}

/* The gap beside the column changes its width. */
static void
nkfb_side_splitter(struct nk_context *ctx, struct nk_file_browser *b, struct nk_rect place,
    float widest)
{
    struct nk_rect r;
    nk_layout_space_push(ctx, place);
    if (!nkfb_touch_next(ctx, &r, 0).usable) return;
    if (nk_input_has_mouse_click_down_in_rect(&ctx->input, NK_BUTTON_LEFT, r,
        nk_true))
    {
        b->side_width += ctx->input.mouse.delta.x;
        ctx->input.mouse.buttons[NK_BUTTON_LEFT].clicked_pos.x +=
            ctx->input.mouse.delta.x;
    }
    b->side_width = NK_CLAMP(150, b->side_width, NK_MAX(widest, 150));
}
