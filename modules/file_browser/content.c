/* The content of the folder: as a table or as big symbols. */
#define NKFB_LIST_ROW 24
#define NKFB_TILE_WIDTH 116.0f
#define NKFB_TILE_HEIGHT 104
#define NKFB_COLUMN_COUNT 4

/* Where the columns begin; a column without width is not shown. */
struct nkfb_columns { float x[NKFB_COLUMN_COUNT], w[NKFB_COLUMN_COUNT]; };

static struct nkfb_columns
nkfb_content_columns(float width)
{
    /* name, date, kind, size; in a small window the last ones go first */
    struct nkfb_columns c = {{0,0,0,0}, {0,150,120,84}};
    int i;
    if (width < 600) c.w[2] = 0;
    if (width < 480) c.w[1] = 0;
    if (width < 330) c.w[3] = 0;
    c.w[0] = width - c.w[1] - c.w[2] - c.w[3];
    for (i = 1; i < NKFB_COLUMN_COUNT; ++i) c.x[i] = c.x[i-1] + c.w[i-1];
    return c;
}

/* A click sorts by a column, another one turns the order around. */
static void
nkfb_content_heading(struct nk_context *ctx, struct nk_file_browser *b,
    struct nk_rect place, const struct nkfb_columns *columns)
{
    static const char *const titles[] = {"Name", "Date modified", "Type", "Size"};
    static const enum nkfb_folder_order orders[] =
        {NKFB_ORDER_NAME, NKFB_ORDER_DATE, NKFB_ORDER_KIND, NKFB_ORDER_SIZE};
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    struct nkfb_folder *f = &b->folder;
    int i;
    nk_fill_rect(out, nk_layout_space_rect_to_screen(ctx, place), 0, nkfb_look_window);
    for (i = 0; i < NKFB_COLUMN_COUNT; ++i) {
        struct nk_rect r;
        struct nkfb_touch t;
        if (columns->w[i] <= 0) continue;
        nk_layout_space_push(ctx, nk_rect(place.x + columns->x[i], place.y,
            columns->w[i], place.h));
        t = nkfb_touch_next(ctx, &r, titles[i]);
        if (!t.visible) continue;
        if (t.hover) nk_fill_rect(out, r, 0, nkfb_look_hover);
        if (i) nk_stroke_line(out, r.x + 0.5f, r.y + 5, r.x + 0.5f,
            r.y + r.h - 5, 1, nkfb_look_button);
        nkfb_draw_label(ctx, nk_rect(r.x + 10, r.y, r.w - 36, r.h), titles[i],
            i == NKFB_COLUMN_COUNT - 1 ? NK_TEXT_ALIGN_RIGHT : NK_TEXT_ALIGN_LEFT,
            nkfb_look_text);
        if (f->order == orders[i]) {
            const float x = r.x + r.w - 15, y = r.y + r.h / 2;
            const float d = f->backwards ? 3.0f : -3.0f;
            nk_fill_triangle(out, x - 5, y - d, x + 5, y - d, x, y + d, nkfb_look_dim);
        }
        if (t.clicked) {
            f->backwards = f->order == orders[i] && !f->backwards;
            f->order = orders[i];
            nkfb_browser_arrange(b);
        }
    }
}

/* Returns 1 if the content has changed and must not be drawn any further. */
static int
nkfb_content_touched(struct nk_file_browser *b, int index, const struct nkfb_touch *t)
{
    if (t->pressed || (t->focused && b->selected != index)) nkfb_browser_select(b, index);
    if (!t->twice && !t->entered) return 0;
    nkfb_browser_select(b, index);
    nkfb_browser_open_selected(b);
    return 1;
}

static int
nkfb_content_row(struct nk_context *ctx, struct nk_file_browser *b, int index,
    const struct nkfb_columns *columns)
{
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    const struct nkfb_entry *e = b->folder.shown[index];
    const struct nkfb_file_kind_look *look = &nkfb_file_kinds[e->kind];
    const int chosen = index == b->selected;
    const struct nk_color dim = chosen ? nkfb_look_text : nkfb_look_dim;
    char text[64];
    struct nk_rect r, cell;
    struct nkfb_touch t;
    nk_layout_row_dynamic(ctx, NKFB_LIST_ROW, 1);
    t = nkfb_touch_next(ctx, &r, e->name);
    if (!t.visible) return 0;
    cell = r;
    if (chosen) nk_fill_rect(out, r, NKFB_LOOK_ROUND, nkfb_look_accent);
    else if (t.hover) nk_fill_rect(out, r, 0, nkfb_look_hover);
    nkfb_draw_icon(out, look->icon, nk_rect(r.x + 9, r.y + 3, 18, 18), look->color);
    nkfb_draw_label(ctx, nk_rect(r.x + 34, r.y, columns->w[0] - 42, r.h), e->name,
        NK_TEXT_ALIGN_LEFT, nkfb_look_text);
    cell.x = r.x + columns->x[1] + 10; cell.w = columns->w[1] - 16;
    nkfb_entry_date_text(text, e);
    nkfb_draw_label(ctx, cell, text, NK_TEXT_ALIGN_LEFT, dim);
    cell.x = r.x + columns->x[2] + 10; cell.w = columns->w[2] - 16;
    nkfb_entry_kind_text(text, sizeof(text), e);
    nkfb_draw_label(ctx, cell, text, NK_TEXT_ALIGN_LEFT, dim);
    cell.x = r.x + columns->x[3] + 10; cell.w = columns->w[3] - 20;
    nkfb_entry_size_text(text, e);
    nkfb_draw_label(ctx, cell, text, NK_TEXT_ALIGN_RIGHT, dim);
    return nkfb_content_touched(b, index, &t);
}

static int
nkfb_content_tile(struct nk_context *ctx, struct nk_file_browser *b, int index)
{
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    const struct nkfb_entry *e = b->folder.shown[index];
    const struct nkfb_file_kind_look *look = &nkfb_file_kinds[e->kind];
    struct nk_rect r;
    const struct nkfb_touch t = nkfb_touch_next(ctx, &r, e->name);
    if (!t.visible) return 0;
    r = nk_rect(r.x + 4, r.y + 4, r.w - 8, r.h - 8);
    if (index == b->selected) nk_fill_rect(out, r, NKFB_LOOK_ROUND, nkfb_look_accent);
    else if (t.hover) nk_fill_rect(out, r, NKFB_LOOK_ROUND, nkfb_look_hover);
    nkfb_draw_icon(out, look->icon, nk_rect(r.x, r.y + 8, r.w, 52), look->color);
    nkfb_draw_label(ctx, nk_rect(r.x + 6, r.y + r.h - 28, r.w - 12, 22), e->name,
        NK_TEXT_ALIGN_CENTERED, nkfb_look_text);
    return nkfb_content_touched(b, index, &t);
}

/* Scrolls just as far as needed to see the selected row. */
static void
nkfb_content_scroll(struct nk_context *ctx, const char *id, int row, int row_height,
    int height)
{
    nk_uint x, y;
    const int top = row * row_height, bottom = top + row_height;
    nk_group_get_scroll(ctx, id, &x, &y);
    if (top < (int)y) nk_group_set_scroll(ctx, id, x, (nk_uint)top);
    else if (bottom > (int)y + height)
        nk_group_set_scroll(ctx, id, x, (nk_uint)(bottom - height));
}

static void
nkfb_content_draw(struct nk_context *ctx, struct nk_file_browser *b, struct nk_rect place)
{
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    const float width = place.w - ctx->style.window.scrollbar_size.x;
    const struct nkfb_columns columns = nkfb_content_columns(width);
    /* every folder and view scrolls for itself */
    const char *id = b->tiles ? "Tiles" : "List";
    const int row_height = b->tiles ? NKFB_TILE_HEIGHT : NKFB_LIST_ROW;
    struct nk_list_view view;
    struct nk_rect area;
    int rows, i, k;

    if (!b->tiles) {
        nkfb_content_heading(ctx, b, nk_rect(place.x, place.y, place.w, 28), &columns);
        place.y += 28; place.h -= 28;
    }
    b->columns = b->tiles ? NK_MAX((int)(width / NKFB_TILE_WIDTH), 1) : 1;
    rows = (b->folder.shown_count + b->columns - 1) / b->columns;
    if (b->show_selected && b->selected >= 0)
        nkfb_content_scroll(ctx, id, b->selected / b->columns, row_height, (int)place.h);
    b->show_selected = 0;

    nk_style_push_style_item(ctx, &ctx->style.window.fixed_background,
        nk_style_item_color(nkfb_look_row));
    area = nk_layout_space_rect_to_screen(ctx, place);
    nk_layout_space_push(ctx, place);
    if (nk_list_view_begin(ctx, &view, id, 0, row_height, rows)) {
        if (!b->tiles) /* the stripes go on below the last row */
            for (i = 0; i * NKFB_LIST_ROW < place.h; ++i) if ((view.begin + i) & 1)
                nk_fill_rect(out, nk_rect(area.x, area.y +
                    (float)(i * NKFB_LIST_ROW), width, NKFB_LIST_ROW), 0, nkfb_look_row_odd);
        /* one more: the last one is seen in part */
        for (i = view.begin; i <= view.end && i < rows; ++i) {
            if (!b->tiles) {
                if (nkfb_content_row(ctx, b, i, &columns)) break;
                continue;
            }
            nk_layout_row_dynamic(ctx, NKFB_TILE_HEIGHT, b->columns);
            for (k = i * b->columns; k < (i + 1) * b->columns &&
                k < b->folder.shown_count; ++k)
                if (nkfb_content_tile(ctx, b, k)) goto finish;
        }
finish:
        nk_list_view_end(&view);
    }
    nk_style_pop_style_item(ctx);
    if (!b->folder.shown_count) nkfb_draw_label(ctx, area, b->folder.count ?
        "Nothing fits the search" : "This folder is empty",
        NK_TEXT_ALIGN_CENTERED, nkfb_look_dim);
}
