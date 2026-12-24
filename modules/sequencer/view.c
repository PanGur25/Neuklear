/* The whole of it: the line on top, the rows below, the slider at the bottom. */

/* The new item begins at the present frame. */
static void
nksq_add_kind(struct nk_sequencer *s, const struct nk_sequence_item *kind,
    struct nksq_wish *wish)
{
    const int length = kind->end - kind->start;
    struct nk_sequence_item *item = nk_sequencer_add(s, kind);
    if (!item) return;
    item->start = NK_MAX(NK_MIN(s->frame, s->frame_max - length), s->frame_min);
    item->end = item->start + length;
    s->selected = s->count - 1;
    wish->changes |= NK_SEQUENCER_ITEMS_CHANGED | NK_SEQUENCER_SELECTED;
}

/* The width of a button with this word. */
static float
nksq_word(const struct nk_context *ctx, const char *word)
{
    const struct nk_style_button *b = &ctx->style.button;
    const struct nk_user_font *font = ctx->style.font;
    return font->width(font->userdata, font->height, word, (int)strlen(word)) +
        2 * (b->padding.x + b->border + b->rounding) + 2;
}

/* The place for the names: "Copy" and "Paste" have to fit above them. */
static float
nksq_left(const struct nk_context *ctx, const struct nk_sequencer *s, float h, float width)
{
    const float least = 2 * h + 8 + nksq_word(ctx, "Copy") + nksq_word(ctx, "Paste");
    return NK_MIN(NK_MAX(s->names_width, least), width * 0.6f);
}

static void
nksq_header(struct nk_context *ctx, struct nk_sequencer *s, const struct nksq_time *t,
    float left, float h, struct nksq_wish *wish)
{
    const float room = NK_MAX(left - 2 * h - 8, 2), all = nksq_word(ctx, "Copy") +
        nksq_word(ctx, "Paste");
    const float paste = nksq_word(ctx, "Paste") * NK_MIN(room / all, 1);
    const float copy = nksq_word(ctx, "Copy") * NK_MIN(room / all, 1);
    const nk_bool can_copy = s->selected >= 0 && s->selected < s->count;
    int i;
    nk_layout_space_begin(ctx, NK_STATIC, h, 5);
    nk_layout_space_push(ctx, nk_rect(0, 1, h - 2, h - 2));
    if (nksq_button(ctx, s->closed ? NK_SYMBOL_PLUS : NK_SYMBOL_MINUS))
        s->closed = !s->closed;

    nk_layout_space_push(ctx, nk_rect(left - h - 6 - paste - copy, 1, copy, h - 2));
    if (!can_copy) nk_widget_disable_begin(ctx);
    if (nk_button_label(ctx, "Copy") && can_copy) {
        s->copied = s->items[s->selected];
        s->has_copy = nk_true;
    }
    if (!can_copy) nk_widget_disable_end(ctx);
    nk_layout_space_push(ctx, nk_rect(left - h - 4 - paste, 1, paste, h - 2));
    if (!s->has_copy) nk_widget_disable_begin(ctx);
    if (nk_button_label(ctx, "Paste") && s->has_copy) {
        const int at = can_copy ? s->selected + 1 : s->count;
        if (nk_sequencer_insert(s, at, &s->copied)) {
            s->selected = at;
            wish->changes |= NK_SEQUENCER_ITEMS_CHANGED | NK_SEQUENCER_SELECTED;
        }
    }
    if (!s->has_copy) nk_widget_disable_end(ctx);

    nk_layout_space_push(ctx, nk_rect(left - h - 2, 1, h - 2, h - 2));
    if (s->kinds && s->kind_count > 0) {
        const float line = ctx->style.font->height + 10;
        if (nk_menu_begin_symbol(ctx, "add", NK_SYMBOL_PLUS,
            nk_vec2(160, (float)s->kind_count * (line + 6) + 12))) {
            nk_layout_row_dynamic(ctx, line, 1);
            for (i = 0; i < s->kind_count; ++i)
                if (nk_menu_item_label(ctx, s->kinds[i].name, NK_TEXT_LEFT))
                    nksq_add_kind(s, &s->kinds[i], wish);
            nk_menu_end(ctx);
        }
    } else nk_spacer(ctx);

    nk_layout_space_push(ctx, nk_rect(left, 0, t->w, h));
    if (nksq_ruler(ctx, s, t)) wish->changes |= NK_SEQUENCER_FRAME;
    nk_layout_space_end(ctx);
}

/* Zooming and moving the view with the mouse. */
static void
nksq_navigate(struct nk_context *ctx, struct nk_sequencer *s, const struct nksq_time *t,
    struct nk_rect area)
{
    struct nk_input *in = &ctx->input;
    const float x = in->mouse.pos.x, size = s->view.end - s->view.begin;
    if (s->held && !nk_input_is_mouse_down(in, s->held == NKSQ_VIEW ?
        NK_BUTTON_MIDDLE : NK_BUTTON_LEFT)) s->held = NKSQ_NOTHING;
    if (s->held == NKSQ_VIEW)
        nk_zoom_slider_move(&s->view, s->held_begin - (x - s->held_at) / t->w * size, size);
    if (s->held || nk_window_get_panel(ctx)->flags & NK_WINDOW_ROM || x < t->x ||
        !nk_input_is_mouse_hovering_rect(in, area)) return;
    if (in->mouse.scroll_delta.y != 0 && nk_input_is_key_down(in, NK_KEY_CTRL)) {
        const float at = (x - t->x) / t->w;
        const float larger = NK_CLAMP(s->view.smallest,
            size * (float)pow(0.85, in->mouse.scroll_delta.y), 1.0f);
        nk_zoom_slider_move(&s->view, s->view.begin + at * (size - larger), larger);
        in->mouse.scroll_delta.y = 0; /* used up */
    } else if (nk_input_is_mouse_pressed(in, NK_BUTTON_MIDDLE)) {
        s->held = NKSQ_VIEW;
        s->held_at = x;
        s->held_begin = s->view.begin;
    }
}

static void
nksq_check(struct nk_sequencer *s)
{
    const float all = (float)NK_MAX(s->frame_max - s->frame_min, 1);
    if (s->frame_max <= s->frame_min) s->frame_max = s->frame_min + 1;
    s->frame = NK_CLAMP(s->frame_min, s->frame, s->frame_max);
    s->count = NK_CLAMP(0, s->count, NK_SEQUENCER_ITEMS);
    if (s->selected >= s->count) s->selected = -1;
    s->view.smallest = NK_MIN(5 / all, 1.0f); /* a few frames are always seen */
}

NK_API int
nk_sequencer_frames(struct nk_context *ctx, struct nk_sequencer *s)
{
    const int frame = s->frame;
    const float first = (float)s->frame_min, all = (float)(s->frame_max - s->frame_min);
    const float from = first + s->view.begin * all, to = first + s->view.end * all;
    const int old_min = s->frame_min, old_max = s->frame_max;
    nk_layout_row_dynamic(ctx, ctx->style.font->height + 10, 3);
    nk_property_int(ctx, "Frame Min", -1000000, &s->frame_min, s->frame_max - 1, 1, 1);
    nk_property_int(ctx, "Frame", s->frame_min, &s->frame, s->frame_max, 1, 1);
    nk_property_int(ctx, "Frame Max", s->frame_min + 1, &s->frame_max, 1000000, 1, 1);
    /* the same frames stay in view */
    if (old_min != s->frame_min || old_max != s->frame_max) nk_sequencer_look_at(s, from, to);
    nksq_check(s);
    return s->frame != frame ? NK_SEQUENCER_FRAME : 0;
}

NK_API int
nk_sequencer_show(struct nk_context *ctx, const char *id, struct nk_sequencer *s)
{
    struct nk_style_window *style = &ctx->style.window;
    const float bar = style->scrollbar_size.x;
    const float head = NK_MAX(s->row_height, ctx->style.font->height + 6);
    struct nksq_wish wish;
    struct nk_rect area;
    struct nksq_time time;
    struct nksq_look look;
    float left, rows;
    int i;
    wish.copy_of = wish.remove = -1;
    wish.changes = 0;
    nk_style_own(ctx, &nksq_look_own, &look);
    nksq_check(s);
    nk_style_push_vec2(ctx, &style->group_padding, nk_vec2(0, 0));
    nk_style_push_vec2(ctx, &style->spacing, nk_vec2(0, 0));
    if (nk_group_begin(ctx, id, NK_WINDOW_NO_SCROLLBAR)) {
        area = nk_window_get_content_region(ctx);
        left = nksq_left(ctx, s, head, area.w);
        time = nksq_time(s, area.x + left, area.w - left - bar);
        nksq_navigate(ctx, s, &time, area);
        time = nksq_time(s, area.x + left, area.w - left - bar);
        nksq_header(ctx, s, &time, left, head, &wish);
        rows = area.h - head - bar - 4;
        if (!s->closed && rows > 1) {
            nk_layout_row_dynamic(ctx, rows, 1);
            if (nk_group_begin(ctx, "rows", 0)) {
                for (i = 0; i < s->count; ++i) nksq_row(ctx, s, &time, i, left, &wish);
                nk_group_end(ctx);
            }
            if (s->frame >= time.first) { /* over all of them */
                struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
                const struct nk_rect clip = nksq_clip(canvas,
                    nk_rect(time.x, area.y, time.w, head + rows));
                const float x = nksq_x(&time, (float)s->frame);
                nk_stroke_line(canvas, x, area.y, x, area.y + head + rows, 2,
                    look.frame);
                nk_push_scissor(canvas, clip);
            }
            nk_layout_space_begin(ctx, NK_STATIC, bar + 4, 1);
            nk_layout_space_push(ctx, nk_rect(left, 4, time.w, bar));
            nk_zoom_slider_horizontal(ctx, &s->view);
            nk_layout_space_end(ctx);
        }
        nk_group_end(ctx);
    }
    nk_style_pop_vec2(ctx);
    nk_style_pop_vec2(ctx);

    if (wish.copy_of >= 0 &&
        nk_sequencer_insert(s, wish.copy_of + 1, &s->items[wish.copy_of]))
        wish.changes |= NK_SEQUENCER_ITEMS_CHANGED;
    if (wish.remove >= 0) {
        nk_sequencer_remove(s, wish.remove);
        wish.changes |= NK_SEQUENCER_ITEMS_CHANGED;
    }
    return wish.changes;
}
