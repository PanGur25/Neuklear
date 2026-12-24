#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"

/* ===============================================================
 *
 *                          ONE TEXT FIELD
 *
 * Its input and how it is drawn.
 * ===============================================================*/
NK_LIB void
nk_edit_draw_text(struct nk_command_buffer *out,
    const struct nk_style_edit *style, float pos_x, float pos_y,
    float x_offset, const char *text, int byte_len, float row_height,
    const struct nk_user_font *font, struct nk_color background,
    struct nk_color foreground, nk_bool is_selected)
{
    NK_ASSERT(out);
    NK_ASSERT(font);
    NK_ASSERT(style);
    if (!text || !byte_len || !out || !style) return;

    {int glyph_len = 0;
    nk_rune unicode = 0;
    int text_len = 0;
    float line_width = 0;
    float glyph_width;
    const char *line = text;
    float line_offset = 0;
    int line_count = 0;

    struct nk_text txt;
    txt.padding = nk_vec2(0,0);
    txt.background = background;
    txt.text = foreground;

    foreground = nk_rgb_factor(foreground, style->color_factor);
    background = nk_rgb_factor(background, style->color_factor);

    glyph_len = nk_utf_decode(text+text_len, &unicode, byte_len-text_len);
    if (!glyph_len) return;
    while ((text_len < byte_len) && glyph_len)
    {
        if (unicode == '\n') {
            /* new line separator so draw previous line */
            struct nk_rect label;
            label.y = pos_y + line_offset;
            label.h = row_height;
            label.w = line_width;
            label.x = pos_x;
            if (!line_count)
                label.x += x_offset;

            if (is_selected) /* selection needs to draw different background color */
                nk_fill_rect(out, label, 0, background);
            nk_widget_text(out, label, line, (int)((text + text_len) - line),
                &txt, NK_TEXT_CENTERED, font);

            text_len++;
            line_count++;
            line_width = 0;
            line = text + text_len;
            line_offset += row_height;
            glyph_len = nk_utf_decode(text + text_len, &unicode, (int)(byte_len-text_len));
            continue;
        }
        if (unicode == '\r') {
            text_len++;
            glyph_len = nk_utf_decode(text + text_len, &unicode, byte_len-text_len);
            continue;
        }
        glyph_width = font->width(font->userdata, font->height, text+text_len, glyph_len);
        line_width += (float)glyph_width;
        text_len += glyph_len;
        glyph_len = nk_utf_decode(text + text_len, &unicode, byte_len-text_len);
        continue;
    }
    if (line_width > 0) {
        /* draw last line */
        struct nk_rect label;
        label.y = pos_y + line_offset;
        label.h = row_height;
        label.w = line_width;
        label.x = pos_x;
        if (!line_count)
            label.x += x_offset;

        if (is_selected)
            nk_fill_rect(out, label, 0, background);
        nk_widget_text(out, label, line, (int)((text + text_len) - line),
            &txt, NK_TEXT_LEFT, font);
    }}
}
/* Mouse, keys, typed text and clipboard. Returns whether the field has to scroll to
 * the cursor. */
NK_INTERN nk_bool
nk_edit_input(struct nk_text_edit *edit, struct nk_input *in, struct nk_rect area,
    nk_bool is_hovered, nk_bool select_all, nk_flags flags, nk_plugin_filter filter,
    const struct nk_user_font *font, float row_height, nk_flags *ret)
{
    nk_bool cursor_follow = nk_false;
    int shift_mod = in->keyboard.keys[NK_KEY_SHIFT].down;
    const float mouse_x = (in->mouse.pos.x - area.x) + edit->scrollbar.x;
    const float mouse_y = (in->mouse.pos.y - area.y) + edit->scrollbar.y;

    /* mouse click handler */
    if (select_all) {
        nk_textedit_select_all(edit);
    } else if (is_hovered && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
        nk_textedit_click(edit, mouse_x, mouse_y, font, row_height);
    } else if (is_hovered && in->mouse.buttons[NK_BUTTON_LEFT].down &&
        nk_input_is_mouse_moved(in)) {
        nk_textedit_drag(edit, mouse_x, mouse_y, font, row_height);
        cursor_follow = nk_true;
    } else if (is_hovered && nk_input_is_mouse_pressed(in, NK_BUTTON_RIGHT)) {
        nk_textedit_key(edit, NK_KEY_TEXT_WORD_LEFT, nk_false, font, row_height);
        nk_textedit_key(edit, NK_KEY_TEXT_WORD_RIGHT, nk_true, font, row_height);
        cursor_follow = nk_true;
    }

    {int i; /* keyboard input */
    int old_mode = edit->mode;
    for (i = 0; i < NK_KEY_MAX; ++i) {
        if (i == NK_KEY_ENTER || i == NK_KEY_TAB) continue; /* special case */
        if (nk_input_is_key_pressed(in, (enum nk_keys)i)) {
            nk_textedit_key(edit, (enum nk_keys)i, shift_mod, font, row_height);
            cursor_follow = nk_true;
        }
    }
    if (old_mode != edit->mode) {
        in->keyboard.text_len = 0;
    }}

    /* text input */
    edit->filter = filter;
    if (in->keyboard.text_len) {
        nk_textedit_text(edit, in->keyboard.text, in->keyboard.text_len);
        cursor_follow = nk_true;
        in->keyboard.text_len = 0;
    }

    /* enter key handler */
    if (nk_input_is_key_pressed(in, NK_KEY_ENTER)) {
        cursor_follow = nk_true;
        if (flags & NK_EDIT_CTRL_ENTER_NEWLINE && shift_mod)
            nk_textedit_text(edit, "\n", 1);
        else if (flags & NK_EDIT_SIG_ENTER)
            *ret |= NK_EDIT_COMMITTED;
        else nk_textedit_text(edit, "\n", 1);
    }

    /* cut & copy handler */
    {int copy= nk_input_is_key_pressed(in, NK_KEY_COPY);
    int cut = nk_input_is_key_pressed(in, NK_KEY_CUT);
    if ((copy || cut) && (flags & NK_EDIT_CLIPBOARD))
    {
        int glyph_len;
        nk_rune unicode;
        const char *text, *text_end;
        int b = edit->select_start;
        int e = edit->select_end;

        int begin = NK_MIN(b, e);
        int end = NK_MAX(b, e);
        text = nk_str_at_const(&edit->string, begin, &unicode, &glyph_len);
        text_end = nk_str_at_const(&edit->string, end, &unicode, &glyph_len);
        /* the clipboard counts bytes, a selection counts runes */
        if (edit->clip.copy && text && text_end > text)
            edit->clip.copy(edit->clip.userdata, text, (int)(text_end - text));
        if (cut && !(flags & NK_EDIT_READ_ONLY)){
            nk_textedit_cut(edit);
            cursor_follow = nk_true;
        }
    }}

    /* paste handler */
    {int paste = nk_input_is_key_pressed(in, NK_KEY_PASTE);
    if (paste && (flags & NK_EDIT_CLIPBOARD) && edit->clip.paste) {
        edit->clip.paste(edit->clip.userdata, edit);
        cursor_follow = nk_true;
    }}

    /* tab handler */
    {int tab = nk_input_is_key_pressed(in, NK_KEY_TAB);
    if (tab && (flags & NK_EDIT_ALLOW_TAB)) {
        nk_textedit_text(edit, "    ", 4);
        cursor_follow = nk_true;
    }}
    return cursor_follow;
}
/* Where the cursor and the selection are: in the text and, counted from its left top
 * corner, in pixels. */
struct nk_edit_places {
    struct nk_vec2 text_size;
    const char *cursor;
    const char *select_begin;
    const char *select_end;
    struct nk_vec2 cursor_pos;
    struct nk_vec2 select_begin_pos;
    struct nk_vec2 select_end_pos;
};
NK_INTERN struct nk_vec2
nk_edit_place(const struct nk_user_font *font, const char *row, int len, int line,
    float row_height)
{
    int glyphs;
    const char *remaining;
    struct nk_vec2 offset;
    struct nk_vec2 size = nk_text_calculate_text_bounds(font, row, len, row_height,
        &remaining, &offset, &glyphs, NK_STOP_ON_NEW_LINE);
    return nk_vec2(size.x, (float)line * row_height);
}
NK_INTERN struct nk_edit_places
nk_edit_measure(const struct nk_text_edit *edit, const struct nk_user_font *font,
    float row_height)
{
    struct nk_edit_places at;
    const char *text = nk_str_get_const(&edit->string);
    const int len = nk_str_len_char(&edit->string);
    const nk_bool selected = edit->select_start != edit->select_end;
    const int selection_begin = NK_MIN(edit->select_start, edit->select_end);
    const int selection_end = NK_MAX(edit->select_start, edit->select_end);

    float line_width = 0;
    float glyph_width;
    int glyph_len;
    nk_rune unicode = 0;
    int text_len = 0;
    int glyphs = 0;
    int row_begin = 0;
    int line = 0;

    nk_zero_struct(at);
    if (!text || !len) return at;

    glyph_len = nk_utf_decode(text, &unicode, len);
    glyph_width = font->width(font->userdata, font->height, text, glyph_len);
    while ((text_len < len) && glyph_len)
    {
        const char *row = text + row_begin;
        const int before = text_len - row_begin;
        if (!at.cursor && glyphs == edit->cursor) {
            at.cursor_pos = nk_edit_place(font, row, before, line, row_height);
            at.cursor = text + text_len;
        }
        if (!at.select_begin && selected && glyphs == selection_begin) {
            at.select_begin_pos = nk_edit_place(font, row, before, line, row_height);
            at.select_begin = text + text_len;
        }
        if (!at.select_end && selected && glyphs == selection_end) {
            at.select_end_pos = nk_edit_place(font, row, before, line, row_height);
            at.select_end = text + text_len;
        }
        if (unicode == '\n') {
            at.text_size.x = NK_MAX(at.text_size.x, line_width);
            line++;
            line_width = 0;
            text_len++;
            row_begin = text_len;
        } else {
            text_len += glyph_len;
            line_width += (float)glyph_width;
        }
        glyphs++;
        glyph_len = nk_utf_decode(text + text_len, &unicode, len-text_len);
        glyph_width = font->width(font->userdata, font->height, text+text_len, glyph_len);
    }
    at.text_size.y = (float)(line + 1) * row_height;

    /* handle case when cursor is at end of text buffer */
    if (!at.cursor && edit->cursor == edit->string.len)
        at.cursor_pos = nk_vec2(line_width, at.text_size.y - row_height);
    return at;
}
/* It only scrolls if the cursor leaves the visible area. */
NK_INTERN void
nk_edit_scroll_to(struct nk_text_edit *edit, struct nk_vec2 cursor_pos,
    struct nk_rect area, nk_flags flags, float row_height)
{
    if (!(flags & NK_EDIT_NO_HORIZONTAL_SCROLL)) {
        /* horizontal scroll */
        const float scroll_increment = area.w * 0.25f;
        if (cursor_pos.x < edit->scrollbar.x)
            edit->scrollbar.x = (float)(int)NK_MAX(0.0f, cursor_pos.x - scroll_increment);
        if (cursor_pos.x >= edit->scrollbar.x + area.w)
            edit->scrollbar.x = (float)(int)NK_MAX(0.0f, cursor_pos.x - area.w + scroll_increment);
    } else edit->scrollbar.x = 0;

    if (flags & NK_EDIT_MULTILINE) {
        /* vertical scroll: like horizontal, it only adjusts if the
         * cursor leaves the visible area, and then only just enough
         * to keep it visible */
        if (cursor_pos.y < edit->scrollbar.y)
            edit->scrollbar.y = NK_MAX(0.0f, cursor_pos.y);
        if (cursor_pos.y > edit->scrollbar.y + area.h - row_height)
            edit->scrollbar.y = edit->scrollbar.y + row_height;
    } else edit->scrollbar.y = 0;
}
NK_INTERN void
nk_edit_scrollbar(struct nk_text_edit *edit, struct nk_command_buffer *out,
    struct nk_rect bounds, struct nk_rect area, float text_height, nk_bool is_hovered,
    const struct nk_style_edit *style, struct nk_input *in, const struct nk_user_font *font)
{
    nk_flags ws;
    struct nk_rect scroll;
    float scroll_target;
    float scroll_offset;
    float scroll_step;
    float scroll_inc;

    scroll = area;
    scroll.x = (bounds.x + bounds.w - style->border) - style->scrollbar_size.x;
    scroll.w = style->scrollbar_size.x;

    scroll_offset = edit->scrollbar.y;
    scroll_step = scroll.h * 0.10f;
    scroll_inc = scroll.h * 0.01f;
    scroll_target = text_height;
    edit->scrollbar.y = nk_do_scrollbarv(&ws, out, scroll, is_hovered,
            scroll_offset, scroll_target, scroll_step, scroll_inc,
            &style->scrollbar, in, font);
    /* Eat mouse scroll if we're active */
    if (is_hovered && in->mouse.scroll_delta.y) {
        in->mouse.scroll_delta.y = 0;
    }
}
struct nk_edit_colors {
    struct nk_color background, text;
    struct nk_color select_background, select_text;
    struct nk_color cursor, cursor_text;
};
NK_INTERN struct nk_edit_colors
nk_edit_get_colors(const struct nk_style_edit *style, nk_flags state)
{
    struct nk_edit_colors colors;
    const struct nk_style_item *background;
    if (state & (NK_WIDGET_STATE_ACTIVED|NK_WIDGET_STATE_HOVER)) {
        const nk_bool active = (state & NK_WIDGET_STATE_ACTIVED) != 0;
        background = active ? &style->active : &style->hover;
        colors.text = active ? style->text_active : style->text_hover;
        colors.select_text = style->selected_text_hover;
        colors.select_background = style->selected_hover;
        colors.cursor = style->cursor_hover;
        colors.cursor_text = style->cursor_text_hover;
    } else {
        background = &style->normal;
        colors.text = style->text_normal;
        colors.select_text = style->selected_text_normal;
        colors.select_background = style->selected_normal;
        colors.cursor = style->cursor_normal;
        colors.cursor_text = style->cursor_text_normal;
    }
    if (background->type == NK_STYLE_ITEM_IMAGE)
        colors.background = nk_rgba(0,0,0,0);
    else colors.background = background->data.color;
    return colors;
}
/* The text, what is selected in it, and the cursor. */
NK_INTERN void
nk_edit_draw_active(struct nk_command_buffer *out, const struct nk_style_edit *style,
    struct nk_edit_colors colors, const struct nk_text_edit *edit,
    const struct nk_edit_places *at, struct nk_rect area, float row_height,
    const struct nk_user_font *font)
{
    const char *select_end = at->select_end;
    const int selection_begin = NK_MIN(edit->select_start, edit->select_end);
    const int selection_end = NK_MAX(edit->select_start, edit->select_end);

    colors.cursor = nk_rgb_factor(colors.cursor, style->color_factor);
    colors.cursor_text = nk_rgb_factor(colors.cursor_text, style->color_factor);

    if (edit->select_start == edit->select_end) {
        /* no selection so just draw the complete text */
        const char *begin = nk_str_get_const(&edit->string);
        int l = nk_str_len_char(&edit->string);
        nk_edit_draw_text(out, style, area.x - edit->scrollbar.x,
            area.y - edit->scrollbar.y, 0, begin, l, row_height, font,
            colors.background, colors.text, nk_false);
    } else {
        /* edit has selection so draw 1-3 text chunks */
        if (edit->select_start != edit->select_end && selection_begin > 0){
            /* draw unselected text before selection */
            const char *begin = nk_str_get_const(&edit->string);
            NK_ASSERT(at->select_begin);
            nk_edit_draw_text(out, style, area.x - edit->scrollbar.x,
                area.y - edit->scrollbar.y, 0, begin, (int)(at->select_begin - begin),
                row_height, font, colors.background, colors.text, nk_false);
        }
        if (edit->select_start != edit->select_end) {
            /* draw selected text */
            NK_ASSERT(at->select_begin);
            if (!select_end) {
                const char *begin = nk_str_get_const(&edit->string);
                select_end = begin + nk_str_len_char(&edit->string);
            }
            nk_edit_draw_text(out, style,
                area.x - edit->scrollbar.x,
                area.y + at->select_begin_pos.y - edit->scrollbar.y,
                at->select_begin_pos.x,
                at->select_begin, (int)(select_end - at->select_begin),
                row_height, font, colors.select_background, colors.select_text, nk_true);
        }
        if ((edit->select_start != edit->select_end &&
            selection_end < edit->string.len))
        {
            /* draw unselected text after selected text */
            const char *begin = select_end;
            const char *end = nk_str_get_const(&edit->string) +
                                nk_str_len_char(&edit->string);
            NK_ASSERT(select_end);
            nk_edit_draw_text(out, style,
                area.x - edit->scrollbar.x,
                area.y + at->select_end_pos.y - edit->scrollbar.y,
                at->select_end_pos.x,
                begin, (int)(end - begin), row_height, font,
                colors.background, colors.text, nk_true);
        }
    }

    /* cursor */
    if (edit->select_start == edit->select_end)
    {
        if (edit->cursor >= nk_str_len(&edit->string) ||
            (at->cursor && *at->cursor == '\n')) {
            /* draw cursor at end of line */
            struct nk_rect cursor;
            cursor.w = style->cursor_size;
            cursor.h = font->height;
            cursor.x = area.x + at->cursor_pos.x - edit->scrollbar.x;
            cursor.y = area.y + at->cursor_pos.y + row_height/2.0f - cursor.h/2.0f;
            cursor.y -= edit->scrollbar.y;
            nk_fill_rect(out, cursor, 0, colors.cursor);
        } else {
            /* draw cursor inside text */
            int glyph_len;
            struct nk_rect label;
            struct nk_text txt;

            nk_rune unicode;
            NK_ASSERT(at->cursor);
            glyph_len = nk_utf_decode(at->cursor, &unicode, 4);

            label.x = area.x + at->cursor_pos.x - edit->scrollbar.x;
            label.y = area.y + at->cursor_pos.y - edit->scrollbar.y;
            label.w = font->width(font->userdata, font->height, at->cursor, glyph_len);
            label.h = row_height;

            txt.padding = nk_vec2(0,0);
            txt.background = colors.cursor;
            txt.text = colors.cursor_text;
            nk_fill_rect(out, label, 0, colors.cursor);
            nk_widget_text(out, label, at->cursor, glyph_len, &txt, NK_TEXT_LEFT, font);
        }
    }
}
NK_LIB nk_flags
nk_do_edit(nk_flags *state, struct nk_command_buffer *out,
    struct nk_rect bounds, nk_flags flags, nk_plugin_filter filter,
    struct nk_text_edit *edit, const struct nk_style_edit *style,
    struct nk_input *in, const struct nk_user_font *font)
{
    struct nk_rect area;
    nk_flags ret = 0;
    float row_height;
    char prev_state = 0;
    nk_bool is_hovered = nk_false;
    nk_bool select_all = nk_false;
    nk_bool cursor_follow = nk_false;
    struct nk_rect old_clip;
    struct nk_rect clip;

    NK_ASSERT(state);
    NK_ASSERT(out);
    NK_ASSERT(style);
    if (!state || !out || !style)
        return ret;

    /* visible text area calculation */
    area.x = bounds.x + style->padding.x + style->border;
    area.y = bounds.y + style->padding.y + style->border;
    area.w = bounds.w - (2.0f * style->padding.x + 2 * style->border);
    area.h = bounds.h - (2.0f * style->padding.y + 2 * style->border);
    if (flags & NK_EDIT_MULTILINE)
        area.w = NK_MAX(0, area.w - style->scrollbar_size.x);
    row_height = (flags & NK_EDIT_MULTILINE)? font->height + style->row_padding: area.h;

    /* calculate clipping rectangle */
    old_clip = out->clip;
    nk_unify(&clip, &old_clip, area.x, area.y, area.x + area.w, area.y + area.h);

    /* update edit state */
    prev_state = (char)edit->active;
    if (in && nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
        edit->active = NK_INBOX(in->mouse.pos.x, in->mouse.pos.y,
                                bounds.x, bounds.y, bounds.w, bounds.h);
    }

    /* (de)activate text editor */
    if (!prev_state && edit->active) {
        const enum nk_text_edit_type type = (flags & NK_EDIT_MULTILINE) ?
            NK_TEXT_EDIT_MULTI_LINE: NK_TEXT_EDIT_SINGLE_LINE;
        /* keep scroll position when re-activating edit widget */
        struct nk_vec2 oldscrollbar = edit->scrollbar;
        nk_textedit_clear_state(edit, type, filter);
        edit->scrollbar = oldscrollbar;
        if (flags & NK_EDIT_AUTO_SELECT)
            select_all = nk_true;
        if (flags & NK_EDIT_GOTO_END_ON_ACTIVATE) {
            edit->cursor = edit->string.len;
            in = 0;
        }
    } else if (!edit->active) edit->mode = NK_TEXT_EDIT_MODE_VIEW;
    if (flags & NK_EDIT_READ_ONLY)
        edit->mode = NK_TEXT_EDIT_MODE_VIEW;
    else if (flags & NK_EDIT_ALWAYS_INSERT_MODE)
        edit->mode = NK_TEXT_EDIT_MODE_INSERT;

    ret = (edit->active) ? NK_EDIT_ACTIVE: NK_EDIT_INACTIVE;
    if (prev_state != edit->active)
        ret |= (edit->active) ? NK_EDIT_ACTIVATED: NK_EDIT_DEACTIVATED;

    /* handle user input */
    if (edit->active && in)
    {
        is_hovered = nk_input_is_mouse_hovering_rect(in, area);
        cursor_follow = nk_edit_input(edit, in, area, is_hovered, select_all, flags,
            filter, font, row_height, &ret);
    }

    /* set widget state */
    if (edit->active)
        *state = NK_WIDGET_STATE_ACTIVE;
    else nk_widget_state_reset(state);

    if (is_hovered)
        *state |= NK_WIDGET_STATE_HOVERED;

    /* DRAW EDIT */
    {/* select background colors/images  */
    const struct nk_style_item *background;
    if (*state & NK_WIDGET_STATE_ACTIVED)
        background = &style->active;
    else if (*state & NK_WIDGET_STATE_HOVER)
        background = &style->hover;
    else background = &style->normal;

    /* draw background frame */
    switch(background->type) {
        case NK_STYLE_ITEM_IMAGE:
            nk_draw_image(out, bounds, &background->data.image, nk_rgb_factor(nk_white, style->color_factor));
            break;
        case NK_STYLE_ITEM_NINE_SLICE:
            nk_draw_nine_slice(out, bounds, &background->data.slice, nk_rgb_factor(nk_white, style->color_factor));
            break;
        case NK_STYLE_ITEM_COLOR:
            nk_fill_rect(out, bounds, style->rounding, nk_rgb_factor(background->data.color, style->color_factor));
            nk_stroke_rect(out, bounds, style->rounding, style->border, nk_rgb_factor(style->border_color, style->color_factor));
            break;
    }}


    area.w = NK_MAX(0, area.w - style->cursor_size);
    if (edit->active)
    {
        const struct nk_edit_places at = nk_edit_measure(edit, font, row_height);
        if (cursor_follow)
            nk_edit_scroll_to(edit, at.cursor_pos, area, flags, row_height);
        if (flags & NK_EDIT_MULTILINE)
            nk_edit_scrollbar(edit, out, bounds, area, at.text_size.y, is_hovered,
                style, in, font);
        edit->caret = nk_rect(area.x + at.cursor_pos.x - edit->scrollbar.x,
            area.y + at.cursor_pos.y - edit->scrollbar.y, style->cursor_size, row_height);

        nk_push_scissor(out, clip);
        nk_edit_draw_active(out, style, nk_edit_get_colors(style, *state), edit, &at,
            area, row_height, font);
    } else {
        /* not active so just draw text */
        int l = nk_str_len_char(&edit->string);
        const char *begin = nk_str_get_const(&edit->string);

        struct nk_edit_colors colors = nk_edit_get_colors(style, *state);
        nk_push_scissor(out, clip);
        colors.background = nk_rgb_factor(colors.background, style->color_factor);
        colors.text = nk_rgb_factor(colors.text, style->color_factor);

        nk_edit_draw_text(out, style, area.x - edit->scrollbar.x,
            area.y - edit->scrollbar.y, 0, begin, l, row_height, font,
            colors.background, colors.text, nk_false);
    }
    nk_push_scissor(out, old_clip);
    return ret;
}
