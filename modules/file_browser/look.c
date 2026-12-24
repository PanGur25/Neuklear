/* The look of the file browser and the small parts it is put together from.
 * A style changes it in a block "module file_browser"; what it leaves out follows
 * the colors of the interface. */
static struct nkfb_look {
    struct nk_color window, card, inset, row, row_odd, hover, line, field, button,
        button_hover, accent, accent_hover, text, dim, off, error, folder;
    struct nk_color file, text_file, sound, picture, movie, font, archive, program;
    float rounding, gap, bar_height, row_height;
    struct nk_vec2 tile_size;
} nkfb_look; /* filled in whenever a browser is shown */

#define NKFB_COLOR(name, standard) \
    {#name, NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct nkfb_look, name), standard}
#define NKFB_NUMBER(name, standard) \
    {#name, NK_STYLE_VALUE_NUMBER, NK_OFFSETOF(struct nkfb_look, name), standard}
static const struct nk_style_own_value nkfb_look_values[] = {
    NKFB_COLOR(window, "window.background"),
    NKFB_COLOR(card, "window.header.normal"),
    NKFB_COLOR(inset, "scrollbars.normal"),
    NKFB_COLOR(row, "edit.normal"),
    NKFB_COLOR(row_odd, "alpha(text.color, 3%)"),
    NKFB_COLOR(hover, "alpha(text.color, 7%)"),
    NKFB_COLOR(line, "window.border"),
    NKFB_COLOR(field, "edit.normal"),
    NKFB_COLOR(button, "button.normal"),
    NKFB_COLOR(button_hover, "button.hover"),
    NKFB_COLOR(accent, "slider.handle.normal"),
    NKFB_COLOR(accent_hover, "lighter(slider.handle.normal, 12%)"),
    NKFB_COLOR(text, "text.color"),
    NKFB_COLOR(dim, "alpha(text.color, 68%)"),
    NKFB_COLOR(off, "alpha(text.color, 42%)"),
    NKFB_COLOR(error, "#f0826e"),
    NKFB_COLOR(folder, "#ccaa60"),
    NKFB_COLOR(file, "alpha(text.color, 85%)"),
    NKFB_COLOR(text_file, "text.color"),
    NKFB_COLOR(sound, "#5cc4f4"),
    NKFB_COLOR(picture, "#8ccd82"),
    NKFB_COLOR(movie, "#c896e6"),
    NKFB_COLOR(font, "#f0be78"),
    NKFB_COLOR(archive, "#ecc860"),
    NKFB_COLOR(program, "#96afd7"),
    NKFB_NUMBER(rounding, "4"),
    NKFB_NUMBER(gap, "8"),
    NKFB_NUMBER(bar_height, "28"),
    NKFB_NUMBER(row_height, "24"),
    {"tile_size", NK_STYLE_VALUE_PAIR, NK_OFFSETOF(struct nkfb_look, tile_size), "116 104"},
    {0, NK_STYLE_VALUE_NONE, 0, 0}
};
static const struct nk_style_own nkfb_look_own = {"file_browser", nk_true, nkfb_look_values};

/* A style may say anything, but the parts have to stay usable. */
static void
nkfb_read_look(struct nk_context *ctx)
{
    struct nkfb_look *look = &nkfb_look;
    nk_style_own(ctx, &nkfb_look_own, look);
    look->rounding = NK_CLAMP(0, look->rounding, 14);
    look->gap = NK_CLAMP(0, look->gap, 40);
    look->bar_height = NK_CLAMP(20, look->bar_height, 80);
    look->row_height = (float)(int)NK_CLAMP(20, look->row_height, 80);
    look->tile_size.x = NK_CLAMP(60, look->tile_size.x, 400);
    look->tile_size.y = (float)(int)NK_CLAMP(70, look->tile_size.y, 400);
}

/* Changes the style; nk_file_browser_show() puts the old one back. */
static void
nkfb_apply_look(struct nk_context *ctx)
{
    struct nk_style *s = &ctx->style;
    struct nk_color table[NK_COLOR_COUNT];
    int i;
    for (i = 0; i < NK_COLOR_COUNT; ++i) table[i] = nkfb_look.window;
    table[NK_COLOR_TEXT] = nkfb_look.text;
    table[NK_COLOR_BORDER] = nkfb_look.line;
    table[NK_COLOR_BUTTON] = nkfb_look.button;
    table[NK_COLOR_BUTTON_HOVER] = nkfb_look.button_hover;
    table[NK_COLOR_BUTTON_ACTIVE] = nkfb_look.accent;
    table[NK_COLOR_EDIT] = nkfb_look.field;
    table[NK_COLOR_EDIT_CURSOR] = nkfb_look.text;
    table[NK_COLOR_COMBO] = nkfb_look.button;
    table[NK_COLOR_HEADER] = nkfb_look.card;
    table[NK_COLOR_SCROLLBAR] = nkfb_look.inset;
    table[NK_COLOR_SCROLLBAR_CURSOR] = nkfb_look.button;
    table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nkfb_look.button_hover;
    table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nkfb_look.button_hover;
    nk_style_from_table(ctx, table);

    /* everything is placed to the pixel, so nothing is added in between */
    s->window.spacing = s->window.padding = nk_vec2(0, 0);
    s->window.group_padding = nk_vec2(0, 0);
    s->window.border = s->window.group_border = 0;
    s->window.popup_padding = nk_vec2(12, 10);
    s->window.combo_padding = nk_vec2(4, 4);
    s->window.scrollbar_size = nk_vec2(10, 0);
    s->window.min_row_height_padding = 4;
    s->scrollv.rounding = s->scrollv.rounding_cursor = 5;
    s->edit.border = 0;
    s->edit.normal = s->edit.hover = s->edit.active =
        nk_style_item_color(nkfb_look.field);
    s->edit.selected_normal = s->edit.selected_hover = nkfb_look.accent;
    s->edit.selected_text_normal = s->edit.selected_text_hover = nkfb_look.text;
    s->button.border = s->combo.border = 0;
    s->combo.rounding = nkfb_look.rounding;
    s->combo.button.normal = s->combo.button.hover = s->combo.button.active =
        nk_style_item_color(nkfb_look.button);
    s->contextual_button.hover = s->contextual_button.active =
        nk_style_item_color(nkfb_look.accent);
    s->contextual_button.text_hover = nkfb_look.text;
    s->contextual_button.rounding = nkfb_look.rounding;
}

/* The style has a color for each standard kind, the program one for its own. */
static void
nkfb_draw_kind(struct nk_command_buffer *out, const struct nk_file_kind *kind,
    struct nk_rect place)
{
    const struct nk_color *const colors[] = {&nkfb_look.file, &nkfb_look.text_file,
        &nkfb_look.sound, &nkfb_look.picture, &nkfb_look.movie, &nkfb_look.font,
        &nkfb_look.archive, &nkfb_look.program};
    struct nk_file_kind shown;
    int i;
    if (!kind) {
        nkfb_draw_icon(out, NKFB_ICON_FOLDER, place, nkfb_look.folder);
        return;
    }
    shown = *kind;
    for (i = 0; i < (int)NK_LEN(colors); ++i)
        if (kind == nk_file_kind_standard(i)) shown.color = *colors[i];
    nk_file_kind_draw(out, &shown, place, nkfb_look.text_file);
}

static float
nkfb_text_width(const struct nk_user_font *font, const char *text, int len)
{
    return font->width(font->userdata, font->height, text, len);
}

/* One line of text in the middle of the height; what is too long ends with
 * dots. */
static void
nkfb_draw_label(struct nk_context *ctx, struct nk_rect r, const char *text,
    nk_flags align, struct nk_color color)
{
    const struct nk_user_font *font = ctx->style.font;
    char cut[512];
    int len = (int)strlen(text);
    float width = nkfb_text_width(font, text, len);
    if (r.w <= 0) return;
    if (width > r.w) {
        const float room = r.w - nkfb_text_width(font, "...", 3);
        if (len > (int)sizeof(cut) - 4) len = (int)sizeof(cut) - 4;
        while (len > 0 && ((text[len] & 0xC0) == 0x80 ||
            nkfb_text_width(font, text, len) > room)) --len;
        memcpy(cut, text, (size_t)len);
        memcpy(cut + len, "...", 4);
        text = cut;
        len += 3;
        width = nkfb_text_width(font, text, len);
    }
    if (align & NK_TEXT_ALIGN_RIGHT) r.x += r.w - width;
    else if (align & NK_TEXT_ALIGN_CENTERED) r.x += (r.w - width) / 2;
    r.x = (float)(int)r.x;
    r.y = (float)(int)(r.y + (r.h - font->height) / 2);
    r.w = width + 1;
    r.h = font->height;
    nk_draw_text(nk_window_get_canvas(ctx), r, text, len, font,
        nk_rgba(0,0,0,0), color);
}

/* What the mouse does with a part. */
struct nkfb_touch {
    int visible, usable, hover, held; /* not usable: a popup lies above */
    int pressed, twice; /* at the moment of the press */
    int clicked; /* pressed and released on it, or chosen with a key */
    int focused, entered; /* has the frame, was pressed with a key */
};

static struct nkfb_touch
nkfb_touch_rect(struct nk_context *ctx, struct nk_rect r)
{
    const struct nk_input *in = &ctx->input;
    struct nkfb_touch t;
    memset(&t, 0, sizeof(t));
    t.visible = t.usable = 1;
    t.hover = nk_input_is_mouse_hovering_rect(in, r);
    t.held = t.hover &&
        nk_input_has_mouse_click_down_in_rect(in, NK_BUTTON_LEFT, r, nk_true);
    t.pressed = t.hover && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT);
    t.twice = t.hover && nk_input_is_mouse_pressed(in, NK_BUTTON_DOUBLE);
    t.clicked = nk_input_is_mouse_click_in_rect(in, NK_BUTTON_LEFT, r);
    return t;
}

/* Takes the next place of the layout. With a name it can be used without a mouse. */
static struct nkfb_touch
nkfb_touch_next(struct nk_context *ctx, struct nk_rect *r, const char *name)
{
    struct nkfb_touch t;
    const enum nk_widget_layout_states state = nk_widget(r, ctx);
    const int entered = name && nk_focus_widget(ctx, name, *r, state);
    memset(&t, 0, sizeof(t));
    if (state == NK_WIDGET_VALID) t = nkfb_touch_rect(ctx, *r);
    t.visible = state != NK_WIDGET_INVALID;
    t.focused = name && nk_focus_is_shown(ctx) && nk_widget_has_focus(ctx);
    t.entered = entered;
    t.clicked |= entered;
    return t;
}

enum nkfb_button_look { NKFB_BUTTON_PLAIN, NKFB_BUTTON_CHOSEN, NKFB_BUTTON_OFF };

/* A button with an icon, a text or both. Returns whether it was clicked. */
static int
nkfb_draw_button(struct nk_context *ctx, struct nk_rect place, int icon,
    const char *text, enum nkfb_button_look look, const char *hint)
{
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    struct nk_color back = look == NKFB_BUTTON_CHOSEN ? nkfb_look.accent : nkfb_look.button;
    const struct nk_color front = look == NKFB_BUTTON_OFF ? nkfb_look.off : nkfb_look.text;
    struct nk_rect r;
    struct nkfb_touch t;
    nk_layout_space_push(ctx, place);
    t = nkfb_touch_next(ctx, &r, look == NKFB_BUTTON_OFF ? 0 : text ? text : hint);
    if (!t.visible) return 0;
    if (look == NKFB_BUTTON_OFF) back = nkfb_look.card;
    else if (t.held) back = nkfb_look.accent;
    else if (t.hover)
        back = look == NKFB_BUTTON_CHOSEN ? nkfb_look.accent_hover : nkfb_look.button_hover;
    nk_fill_rect(out, r, nkfb_look.rounding, back);
    if (icon >= 0) nkfb_draw_icon(out, (enum nkfb_icon)icon, nk_rect(
        text ? r.x + 8 : r.x + (r.w - 18) / 2, r.y + (r.h - 18) / 2, 18, 18),
        front);
    if (text) nkfb_draw_label(ctx, r, text, NK_TEXT_ALIGN_CENTERED, front);
    if (hint && t.hover && !t.held) nk_tooltip(ctx, hint);
    return look != NKFB_BUTTON_OFF && t.clicked;
}

/* A field for one line of text, with an icon or -1. Returns what
 * nk_edit_string() does. */
static nk_flags
nkfb_draw_field(struct nk_context *ctx, struct nk_rect place, char *text, int size,
    int icon, const char *empty)
{
    struct nk_command_buffer *out = nk_window_get_canvas(ctx);
    const struct nk_rect r = nk_layout_space_rect_to_screen(ctx, place);
    const float side = icon >= 0 ? 30.0f : 6.0f;
    nk_flags state;
    nk_fill_rect(out, r, nkfb_look.rounding, nkfb_look.field);
    nk_layout_space_push(ctx, nk_rect(place.x + 4, place.y + 2,
        place.w - side - 2, place.h - 4));
    state = nk_edit_string_zero_terminated(ctx,
        (nk_flags)NK_EDIT_FIELD | NK_EDIT_SIG_ENTER | NK_EDIT_GOTO_END_ON_ACTIVATE,
        text, size, nk_filter_default);
    if (icon >= 0) nkfb_draw_icon(out, (enum nkfb_icon)icon,
        nk_rect(r.x + r.w - 26, r.y + (r.h - 18) / 2, 18, 18), nkfb_look.dim);
    if (!text[0] && !(state & NK_EDIT_ACTIVE)) nkfb_draw_label(ctx,
        nk_rect(r.x + 9, r.y, r.w - side - 9, r.h), empty, NK_TEXT_ALIGN_LEFT,
        nkfb_look.off);
    nk_stroke_rect(out, r, nkfb_look.rounding, 1,
        state & NK_EDIT_ACTIVE ? nkfb_look.accent : nkfb_look.card);
    return state;
}
