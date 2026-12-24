/* One item: its name with two buttons, its bar and, if it is open, its curves. */

/* What the buttons want; it is done when all rows are finished. */
struct nksq_wish {
    int copy_of, remove; /* -1: none */
    int changes;         /* enum nk_sequencer_change */
};

static nk_bool
nksq_usable(const struct nk_context *ctx, enum nk_widget_layout_states state)
{
    return state == NK_WIDGET_VALID && !(nk_window_get_panel(ctx)->flags & NK_WINDOW_ROM);
}

/* There is little room in it, the usual space around the symbol would be too much. */
static nk_bool
nksq_button(struct nk_context *ctx, enum nk_symbol_type symbol)
{
    struct nk_style_button style = ctx->style.button;
    style.padding = nk_vec2(1, 1);
    return nk_button_symbol_styled(ctx, &style, symbol);
}

static void
nksq_name(struct nk_context *ctx, struct nk_sequencer *s, int index, struct nksq_wish *wish)
{
    const struct nk_input *in = &ctx->input;
    const struct nk_user_font *font = ctx->style.font;
    struct nk_sequence_item *item = &s->items[index];
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    const struct nk_color color = ctx->style.text.color;
    char text[48];
    int length;
    struct nk_rect r;
    const enum nk_widget_layout_states state = nk_widget(&r, ctx);
    nk_bool pressed = nk_focus_widget(ctx, "name", r, state);
    nk_bool turn = pressed;

    if (state == NK_WIDGET_INVALID) return;
    if (nksq_usable(ctx, state) && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
        pressed = nk_true;
        turn = in->mouse.pos.x < r.x + r.h || nk_input_is_mouse_pressed(in, NK_BUTTON_DOUBLE);
    }
    if (pressed && s->selected != index) {
        s->selected = index;
        wish->changes |= NK_SEQUENCER_SELECTED;
    }
    if (turn && item->curve_count) item->open = !item->open;

    if (s->selected == index) nk_fill_rect(canvas, r, 0, nksq_faint(ctx, 40));
    if (item->curve_count) {
        const float x = r.x + r.h * 0.5f, y = r.y + r.h * 0.5f, d = r.h * 0.2f;
        if (item->open) nk_fill_triangle(canvas, x - d, y - d, x + d, y - d, x, y + d, color);
        else nk_fill_triangle(canvas, x - d, y - d, x + d, y, x - d, y + d, color);
    }
    length = sprintf(text, "[%02d] %s", index, item->name);
    nk_draw_text(canvas, nk_rect(r.x + r.h, r.y + (r.h - font->height) * 0.5f,
        NK_MAX(r.w - r.h, 0), font->height), text, length, font, nk_rgba(0, 0, 0, 0), color);
}

/* Moves the bar or one of its ends. */
static nk_bool
nksq_change_bar(struct nk_sequencer *s, struct nk_sequence_item *item, int part, int start,
    int end, int by)
{
    const int old_start = item->start, old_end = item->end;
    if (part == NKSQ_START) {
        item->start = NK_CLAMP(s->frame_min, start + by, item->end - 1);
    } else if (part == NKSQ_END) {
        item->end = NK_CLAMP(item->start + 1, end + by, s->frame_max);
    } else {
        by = NK_MIN(by, s->frame_max - end);
        by = NK_MAX(by, s->frame_min - start);
        item->start = start + by;
        item->end = end + by;
    }
    return item->start != old_start || item->end != old_end;
}

/* A style changes them in a block "module sequencer". */
struct nksq_look {struct nk_color point, frame;};
static const struct nk_style_own_value nksq_look_values[] = {
    {"point", NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct nksq_look, point), "#23232d"},
    {"frame", NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct nksq_look, frame), "#dc3c32"},
    {0, NK_STYLE_VALUE_NONE, 0, 0}
};
static const struct nk_style_own nksq_look_own = {"sequencer", nk_true, nksq_look_values};

static void
nksq_draw_bar(struct nk_context *ctx, const struct nksq_time *t, struct nk_rect r,
    const struct nk_sequence_item *item, nk_bool bright)
{
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    const float from = nksq_x(t, (float)item->start), to = nksq_x(t, (float)item->end);
    const struct nk_rect bar = nk_rect(from, r.y + 2, NK_MAX(to - from, 2), r.h - 4);
    struct nk_color color = item->color;
    struct nksq_look look;
    int i, k;
    nk_style_own(ctx, &nksq_look_own, &look);
    if (bright) {
        color.r = (nk_byte)NK_MIN(color.r + 25, 255);
        color.g = (nk_byte)NK_MIN(color.g + 25, 255);
        color.b = (nk_byte)NK_MIN(color.b + 25, 255);
    }
    nk_fill_rect(canvas, bar, 2, color);
    /* the points of the curves */
    for (i = 0; i < item->curve_count; ++i) for (k = 0; k < item->curves[i].count; ++k) {
        const float frame = item->curves[i].points[k].x, x = nksq_x(t, frame);
        if (item->curves[i].hidden || frame < (float)item->start || frame > (float)item->end)
            continue;
        nk_fill_rect(canvas, nk_rect(NK_CLAMP(bar.x, x - 2, bar.x + bar.w - 4), bar.y + 3, 4,
            bar.h - 6), 0, look.point);
    }
}

static void
nksq_bar(struct nk_context *ctx, struct nk_sequencer *s, const struct nksq_time *t, int index,
    struct nksq_wish *wish)
{
    const struct nk_input *in = &ctx->input;
    struct nk_sequence_item *item = &s->items[index];
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    struct nk_rect r, clip;
    const enum nk_widget_layout_states state = nk_widget(&r, ctx);
    const float from = nksq_x(t, (float)item->start), to = nksq_x(t, (float)item->end);
    const float mouse = in->mouse.pos.x, reach = NK_MIN(6.0f, (to - from) / 3);
    int part = NKSQ_NOTHING, x, y;
    nk_bool changed = nk_false;

    nk_focus_adjust(ctx, nk_focus_widget(ctx, "bar", r, state), &x, &y);
    if (x || y) changed = nksq_change_bar(s, item, nk_input_is_key_down(in, NK_KEY_SHIFT) ?
        NKSQ_END : NKSQ_BAR, item->start, item->end, x + y * 10);
    if (s->held_item == index && s->held >= NKSQ_START && s->held <= NKSQ_BAR) {
        part = s->held;
        changed |= nksq_change_bar(s, item, part, s->held_start, s->held_end,
            nksq_round((mouse - s->held_at) / t->scale));
    } else if (!s->held && nksq_usable(ctx, state) && mouse >= from - 2 && mouse <= to + 2) {
        part = mouse < from + reach ? NKSQ_START : mouse > to - reach ? NKSQ_END : NKSQ_BAR;
        if (nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
            s->held = part;
            s->held_item = index;
            s->held_at = mouse;
            s->held_start = item->start;
            s->held_end = item->end;
            if (s->selected != index) wish->changes |= NK_SEQUENCER_SELECTED;
            s->selected = index;
        }
    }
    if (changed) wish->changes |= NK_SEQUENCER_ITEMS_CHANGED;
    if (state == NK_WIDGET_INVALID) return;

    clip = nksq_clip(canvas, r);
    nk_fill_rect(canvas, r, 0, nksq_faint(ctx, index % 2 ? 14 : 24));
    nksq_lines(canvas, t, r, nksq_faint(ctx, 18));
    nksq_draw_bar(ctx, t, r, item, part != NKSQ_NOTHING);
    if (part == NKSQ_START || part == NKSQ_END)
        nk_fill_rect(canvas, nk_rect(part == NKSQ_START ? nksq_x(t, (float)item->start) :
            nksq_x(t, (float)item->end) - 3, r.y + 2, 3, r.h - 4), 0, ctx->style.text.color);
    nk_push_scissor(canvas, clip);
}

/* The names switch their curves off and on. */
static void
nksq_curves(struct nk_context *ctx, struct nk_sequencer *s, const struct nksq_time *t,
    struct nk_sequence_item *item, float left, struct nksq_wish *wish)
{
    const float line = ctx->style.font->height + 2;
    struct nk_rect r;
    int i;
    nk_layout_space_begin(ctx, NK_STATIC, s->curves_height, item->curve_count + 1);
    for (i = 0; i < item->curve_count; ++i) {
        struct nk_curve *curve = &item->curves[i];
        enum nk_widget_layout_states state;
        nk_bool pressed;
        nk_layout_space_push(ctx, nk_rect(s->row_height * 1.5f, (float)i * line,
            NK_MAX(left - s->row_height * 1.5f, 1), line));
        state = nk_widget(&r, ctx);
        pressed = nk_focus_widget(ctx, curve->name, r, state);
        if (state == NK_WIDGET_INVALID) continue;
        if (pressed || (nksq_usable(ctx, state) &&
            nk_input_is_mouse_pressed(&ctx->input, NK_BUTTON_LEFT))) curve->hidden = !curve->hidden;
        nk_draw_text(nk_window_get_canvas(ctx), r, curve->name, (int)strlen(curve->name),
            ctx->style.font, nk_rgba(0, 0, 0, 0), curve->hidden ? nksq_faint(ctx, 90) :
            curve->color);
    }
    nk_layout_space_push(ctx, nk_rect(left, 0, t->w, s->curves_height));
    item->editor.fixed_x = nk_true;
    item->editor.low.x = t->first;
    item->editor.high.x = t->first + t->w / t->scale;
    item->editor.mark_from = (float)item->start;
    item->editor.mark_to = (float)item->end;
    r = nk_widget_bounds(ctx);
    if (nk_curve_editor_show(ctx, &item->editor, item->curves, item->curve_count))
        wish->changes |= NK_SEQUENCER_ITEMS_CHANGED;
    {
        const struct nk_rect clip = nksq_clip(nk_window_get_canvas(ctx), r);
        nksq_lines(nk_window_get_canvas(ctx), t, r, nksq_faint(ctx, 18));
        nk_push_scissor(nk_window_get_canvas(ctx), clip);
    }
    nk_layout_space_end(ctx);
}

/* "left" is where the time begins, seen from the left side of the rows. */
static void
nksq_row(struct nk_context *ctx, struct nk_sequencer *s, const struct nksq_time *t, int index,
    float left, struct nksq_wish *wish)
{
    struct nk_sequence_item *item = &s->items[index];
    const float h = s->row_height, button = h - 2;
    nk_id_push_int(ctx, index);
    nk_layout_space_begin(ctx, NK_STATIC, h, 4);
    nk_layout_space_push(ctx, nk_rect(0, 0, NK_MAX(left - 2 * h - 4, 1), h));
    nksq_name(ctx, s, index, wish);
    nk_layout_space_push(ctx, nk_rect(left - 2 * h - 2, 1, button, button));
    if (nksq_button(ctx, NK_SYMBOL_PLUS)) wish->copy_of = index;
    nk_layout_space_push(ctx, nk_rect(left - h - 2, 1, button, button));
    if (nksq_button(ctx, NK_SYMBOL_MINUS)) wish->remove = index;
    nk_layout_space_push(ctx, nk_rect(left, 0, t->w, h));
    nksq_bar(ctx, s, t, index, wish);
    nk_layout_space_end(ctx);
    if (item->open && item->curve_count) nksq_curves(ctx, s, t, item, left, wish);
    nk_id_pop(ctx);
}
