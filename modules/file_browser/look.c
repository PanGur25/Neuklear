/* Colors of the file browser and the small parts it is put together from. */
static const struct nk_color
    nkfb_look_window = {48,48,48,255}, nkfb_look_card = {61,61,61,255},
    nkfb_look_inset = {35,35,35,255}, nkfb_look_row = {40,40,40,255},
    nkfb_look_row_odd = {46,46,46,255}, nkfb_look_hover = {255,255,255,18},
    nkfb_look_line = {30,30,30,255}, nkfb_look_field = {29,29,29,255},
    nkfb_look_button = {84,84,84,255}, nkfb_look_button_hover = {101,101,101,255},
    nkfb_look_accent = {71,114,179,255}, nkfb_look_accent_hover = {86,131,200,255},
    nkfb_look_text = {230,230,230,255}, nkfb_look_dim = {160,160,160,255},
    nkfb_look_off = {105,105,105,255}, nkfb_look_error = {240,130,110,255},
    nkfb_look_folder = {204,170,96,255};

#define NKFB_LOOK_ROUND 4.0f

/* Changes the style; nk_file_browser_show() puts the old one back. */
static void
nkfb_look_apply(struct nk_context *ctx)
{
    struct nk_style *s = &ctx->style;
    struct nk_color table[NK_COLOR_COUNT];
    int i;
    for (i = 0; i < NK_COLOR_COUNT; ++i) table[i] = nkfb_look_window;
    table[NK_COLOR_TEXT] = nkfb_look_text;
    table[NK_COLOR_BORDER] = nkfb_look_line;
    table[NK_COLOR_BUTTON] = nkfb_look_button;
    table[NK_COLOR_BUTTON_HOVER] = nkfb_look_button_hover;
    table[NK_COLOR_BUTTON_ACTIVE] = nkfb_look_accent;
    table[NK_COLOR_EDIT] = nkfb_look_field;
    table[NK_COLOR_EDIT_CURSOR] = nkfb_look_text;
    table[NK_COLOR_COMBO] = nkfb_look_button;
    table[NK_COLOR_HEADER] = nkfb_look_card;
    table[NK_COLOR_SCROLLBAR] = nkfb_look_inset;
    table[NK_COLOR_SCROLLBAR_CURSOR] = nkfb_look_button;
    table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nkfb_look_button_hover;
    table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nkfb_look_button_hover;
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
        nk_style_item_color(nkfb_look_field);
    s->edit.selected_normal = s->edit.selected_hover = nkfb_look_accent;
    s->edit.selected_text_normal = s->edit.selected_text_hover = nkfb_look_text;
    s->button.border = s->combo.border = 0;
    s->combo.rounding = NKFB_LOOK_ROUND;
    s->combo.button.normal = s->combo.button.hover = s->combo.button.active =
        nk_style_item_color(nkfb_look_button);
    s->contextual_button.hover = s->contextual_button.active =
        nk_style_item_color(nkfb_look_accent);
    s->contextual_button.text_hover = nkfb_look_text;
    s->contextual_button.rounding = NKFB_LOOK_ROUND;
}

static float
nkfb_look_text_width(const struct nk_user_font *font, const char *text, int len)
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
    float width = nkfb_look_text_width(font, text, len);
    if (r.w <= 0) return;
    if (width > r.w) {
        const float room = r.w - nkfb_look_text_width(font, "...", 3);
        if (len > (int)sizeof(cut) - 4) len = (int)sizeof(cut) - 4;
        while (len > 0 && ((text[len] & 0xC0) == 0x80 ||
            nkfb_look_text_width(font, text, len) > room)) --len;
        memcpy(cut, text, (size_t)len);
        memcpy(cut + len, "...", 4);
        text = cut;
        len += 3;
        width = nkfb_look_text_width(font, text, len);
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
    struct nk_color back = look == NKFB_BUTTON_CHOSEN ? nkfb_look_accent : nkfb_look_button;
    const struct nk_color front = look == NKFB_BUTTON_OFF ? nkfb_look_off : nkfb_look_text;
    struct nk_rect r;
    struct nkfb_touch t;
    nk_layout_space_push(ctx, place);
    t = nkfb_touch_next(ctx, &r, look == NKFB_BUTTON_OFF ? 0 : text ? text : hint);
    if (!t.visible) return 0;
    if (look == NKFB_BUTTON_OFF) back = nkfb_look_card;
    else if (t.held) back = nkfb_look_accent;
    else if (t.hover)
        back = look == NKFB_BUTTON_CHOSEN ? nkfb_look_accent_hover : nkfb_look_button_hover;
    nk_fill_rect(out, r, NKFB_LOOK_ROUND, back);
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
    nk_fill_rect(out, r, NKFB_LOOK_ROUND, nkfb_look_field);
    nk_layout_space_push(ctx, nk_rect(place.x + 4, place.y + 2,
        place.w - side - 2, place.h - 4));
    state = nk_edit_string_zero_terminated(ctx,
        (nk_flags)NK_EDIT_FIELD | NK_EDIT_SIG_ENTER | NK_EDIT_GOTO_END_ON_ACTIVATE,
        text, size, nk_filter_default);
    if (icon >= 0) nkfb_draw_icon(out, (enum nkfb_icon)icon,
        nk_rect(r.x + r.w - 26, r.y + (r.h - 18) / 2, 18, 18), nkfb_look_dim);
    if (!text[0] && !(state & NK_EDIT_ACTIVE)) nkfb_draw_label(ctx,
        nk_rect(r.x + 9, r.y, r.w - side - 9, r.h), empty, NK_TEXT_ALIGN_LEFT,
        nkfb_look_off);
    nk_stroke_rect(out, r, NKFB_LOOK_ROUND, 1,
        state & NK_EDIT_ACTIVE ? nkfb_look_accent : nkfb_look_card);
    return state;
}
