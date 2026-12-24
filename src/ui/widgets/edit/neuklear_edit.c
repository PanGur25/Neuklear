#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"

/* ===============================================================
 *
 *                          TEXT FIELDS
 *
 * ===============================================================*/
NK_API void
nk_edit_focus(struct nk_context *ctx, nk_flags flags)
{
    struct nk_window *win;

    NK_ASSERT(ctx);
    NK_ASSERT(ctx->current);
    if (!ctx || !ctx->current) return;

    win = ctx->current;
    win->edit.focus_next = nk_true;
    if (flags & NK_EDIT_ALWAYS_INSERT_MODE)
        win->edit.mode = NK_TEXT_EDIT_MODE_INSERT;
}
NK_API void
nk_edit_unfocus(struct nk_context *ctx)
{
    struct nk_window *win;
    NK_ASSERT(ctx);
    NK_ASSERT(ctx->current);
    if (!ctx || !ctx->current) return;

    win = ctx->current;
    win->edit.active = nk_false;
    win->edit.focus_next = nk_false;
    win->edit.item.id = 0;
}
/* A field before anything is done with it. */
struct nk_edit_place {
    struct nk_rect bounds;
    enum nk_widget_layout_states state;
    nk_hash id;
    unsigned int index;
    nk_bool active, begins, leaves;
};
NK_INTERN struct nk_edit_place
nk_edit_begin(struct nk_context *ctx, nk_flags flags, const void *address)
{
    struct nk_window *win = ctx->current;
    struct nk_edit_state *s = &win->edit;
    struct nk_edit_place p;
    nk_bool usable, pressed = nk_false;

    p.state = nk_widget(&p.bounds, ctx);
    p.id = nk_item_address(ctx, address);
    p.index = s->item.count;
    p.active = nk_item_find(&s->item, p.id) && s->active;
    p.begins = p.leaves = nk_false;
    usable = !(flags & NK_EDIT_READ_ONLY) && p.state != NK_WIDGET_DISABLED;
    if (usable) pressed = nk_focus_item(ctx, p.id, p.bounds, p.state);
    if (usable && p.active) p.leaves = nk_focus_leaves(ctx);
    if (usable && p.state && !p.active)
        p.begins = nk_focus_begins(ctx) || pressed;
    if (s->focus_next || p.begins) {
        s->focus_next = nk_false;
        if (!p.active) nk_item_pick(&s->item, p.id, p.index, ctx->item_named);
        s->active = p.active = nk_true;
        if (p.begins) s->mode = NK_TEXT_EDIT_MODE_VIEW;
    }
    return p;
}
NK_INTERN nk_flags nk_edit_run(struct nk_context *ctx, nk_flags flags,
    struct nk_text_edit *edit, nk_plugin_filter filter, const struct nk_edit_place *p);

NK_API nk_flags
nk_edit_string(struct nk_context *ctx, nk_flags flags,
    char *memory, int *len, int max, nk_plugin_filter filter)
{
    nk_flags state;
    struct nk_edit_place place;
    struct nk_text_edit *edit;
    struct nk_window *win;

    NK_ASSERT(ctx);
    NK_ASSERT(memory);
    NK_ASSERT(len);
    if (!ctx || !memory || !len)
        return 0;

    filter = (!filter) ? nk_filter_default: filter;
    win = ctx->current;
    edit = &ctx->text_edit;
    place = nk_edit_begin(ctx, flags, memory);
    nk_textedit_clear_state(&ctx->text_edit, (flags & NK_EDIT_MULTILINE)?
        NK_TEXT_EDIT_MULTI_LINE: NK_TEXT_EDIT_SINGLE_LINE, filter);

    if (place.begins) {
        /* all of it is selected, like in other programs */
        win->edit.cursor = win->edit.sel_end = nk_utf_len(memory, *len);
        win->edit.sel_start = 0;
        win->edit.scrollbar.x = win->edit.scrollbar.y = 0;
    }
    if (place.active) {
        if (flags & NK_EDIT_NO_CURSOR)
            edit->cursor = nk_utf_len(memory, *len);
        else edit->cursor = win->edit.cursor;
        if (!(flags & NK_EDIT_SELECTABLE)) {
            edit->select_start = win->edit.cursor;
            edit->select_end = win->edit.cursor;
        } else {
            edit->select_start = win->edit.sel_start;
            edit->select_end = win->edit.sel_end;
        }
        edit->mode = win->edit.mode;
        edit->scrollbar.x = (float)win->edit.scrollbar.x;
        edit->scrollbar.y = (float)win->edit.scrollbar.y;
        edit->active = nk_true;
    } else edit->active = nk_false;

    max = NK_MAX(1, max);
    *len = NK_MIN(*len, max-1);
    nk_str_init_fixed(&edit->string, memory, (nk_size)max);
    edit->string.buffer.allocated = (nk_size)*len;
    edit->string.len = nk_utf_len(memory, *len);
    state = nk_edit_run(ctx, flags, edit, filter, &place);
    *len = (int)edit->string.buffer.allocated;

    if (edit->active) {
        win->edit.cursor = edit->cursor;
        win->edit.sel_start = edit->select_start;
        win->edit.sel_end = edit->select_end;
        win->edit.mode = edit->mode;
        win->edit.scrollbar.x = (nk_uint)edit->scrollbar.x;
        win->edit.scrollbar.y = (nk_uint)edit->scrollbar.y;
    } return state;
}
/* Remembers where text is typed and draws there what an input method is still
 * working on. */
NK_INTERN void
nk_edit_compose(struct nk_context *ctx, const struct nk_text_edit *edit,
    struct nk_rect bounds)
{
    const struct nk_style_edit *style = &ctx->style.edit;
    const struct nk_user_font *font = ctx->style.font;
    struct nk_command_buffer *out = &ctx->current->buffer;
    const struct nk_rect old_clip = out->clip;
    struct nk_rect clip, area = edit->caret;
    struct nk_text text;

    ctx->caret = edit->caret;
    ctx->caret_found = nk_true;
    if (!ctx->composing_len) return;
    area.w = font->width(font->userdata, font->height, ctx->composing, ctx->composing_len);
    area.x = NK_MAX(bounds.x, NK_MIN(area.x, bounds.x + bounds.w - area.w));
    text.padding = nk_vec2(0,0);
    text.background = nk_rgb_factor(style->cursor_text_normal, style->color_factor);
    text.text = nk_rgb_factor(style->cursor_normal, style->color_factor);

    nk_unify(&clip, &old_clip, bounds.x, bounds.y, bounds.x + bounds.w, bounds.y + bounds.h);
    nk_push_scissor(out, clip);
    nk_fill_rect(out, area, 0, text.background);
    nk_widget_text(out, area, ctx->composing, ctx->composing_len, &text, NK_TEXT_LEFT, font);
    nk_stroke_line(out, area.x, area.y + area.h - 1, area.x + area.w,
        area.y + area.h - 1, 1, text.text);
    nk_push_scissor(out, old_clip);
}
NK_API nk_flags
nk_edit_buffer(struct nk_context *ctx, nk_flags flags,
    struct nk_text_edit *edit, nk_plugin_filter filter)
{
    struct nk_edit_place place;
    NK_ASSERT(ctx);
    NK_ASSERT(edit);
    NK_ASSERT(ctx->current);
    NK_ASSERT(ctx->current->layout);
    if (!ctx || !ctx->current || !ctx->current->layout)
        return 0;
    place = nk_edit_begin(ctx, flags, edit);
    if (place.begins) nk_textedit_select_all(edit);
    return nk_edit_run(ctx, flags, edit, filter, &place);
}
/* To see whether the text has changed. */
NK_INTERN nk_hash
nk_edit_hash(const struct nk_text_edit *edit)
{
    const int len = nk_str_len_char(&edit->string);
    return len ? nk_murmur_hash(nk_str_get_const(&edit->string), len, 1) : 0;
}
NK_INTERN nk_flags
nk_edit_run(struct nk_context *ctx, nk_flags flags,
    struct nk_text_edit *edit, nk_plugin_filter filter, const struct nk_edit_place *p)
{
    const nk_flags keeps_enter = NK_EDIT_MULTILINE | NK_EDIT_SIG_ENTER;
    struct nk_window *win = ctx->current;
    struct nk_style *style = &ctx->style;
    struct nk_input *in;
    nk_flags ret_flags = 0;
    unsigned char prev_state;
    const nk_bool here = nk_focus_root(win) == ctx->active;
    nk_bool changes, confirmed;
    nk_hash old;

    if (p->active && !p->leaves) {
        /* also while it is scrolled away: the letters are not for others */
        ctx->typing_found = nk_true;
        if (flags & NK_EDIT_ALLOW_TAB) ctx->keeps_tab_found = nk_true;
        if (flags & keeps_enter) ctx->keeps_enter_found = nk_true;
    }
    if (p->leaves) win->edit.active = nk_false;
    if (!p->state) {
        nk_edit_watch(ctx, nk_false, here && p->active && !p->leaves);
        return 0;
    }
    if (p->state == NK_WIDGET_DISABLED)
        flags |= NK_EDIT_READ_ONLY;
    in = (win->layout->flags & NK_WINDOW_ROM) ? 0 : &ctx->input;

    /* check if edit is currently hot item */
    if (p->active && !p->leaves) {
        if (flags & NK_EDIT_NO_CURSOR)
            edit->cursor = edit->string.len;
        if (!(flags & NK_EDIT_SELECTABLE)) {
            edit->select_start = edit->cursor;
            edit->select_end = edit->cursor;
        }
        if (flags & NK_EDIT_CLIPBOARD)
            edit->clip = ctx->clip;
        edit->active = (unsigned char)win->edit.active;
    } else edit->active = nk_false;
    edit->mode = win->edit.mode;

    filter = (!filter) ? nk_filter_default: filter;
    prev_state = (unsigned char)edit->active;
    in = (flags & NK_EDIT_READ_ONLY) ? 0: in;
    if (p->begins || p->leaves) in = 0; /* that key was not for the text */
    /* a long text is not looked through while nobody can change it */
    changes = in && (edit->active || nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT));
    old = changes ? nk_edit_hash(edit) : 0;
    ret_flags = nk_do_edit(&ctx->last_widget_state, &win->buffer, p->bounds, flags,
                    filter, edit, &style->edit, in, style->font);

    confirmed = (ret_flags & NK_EDIT_COMMITTED) ||
        (in && !(flags & NK_EDIT_MULTILINE) && nk_input_is_key_pressed(in, NK_KEY_ENTER));
    nk_edit_watch(ctx, changes && old != nk_edit_hash(edit),
        here && edit->active && !confirmed);

    if (edit->active && in) {
        ctx->typing_found = nk_true;
        if (flags & keeps_enter) ctx->keeps_enter_found = nk_true;
    }
    if (edit->active && prev_state && in) nk_edit_compose(ctx, edit, p->bounds);
    if (p->begins) ret_flags |= NK_EDIT_ACTIVATED;
    if (p->leaves) ret_flags |= NK_EDIT_DEACTIVATED;
    if (ctx->last_widget_state & NK_WIDGET_STATE_HOVER)
        ctx->style.cursor_active = ctx->style.cursors[NK_CURSOR_TEXT];
    if (edit->active && prev_state != edit->active) {
        /* current edit is now hot */
        win->edit.active = nk_true;
        nk_item_pick(&win->edit.item, p->id, p->index, ctx->item_named);
    } else if (prev_state && !edit->active) {
        /* current edit is now cold */
        win->edit.active = nk_false;
    } return ret_flags;
}
NK_API nk_flags
nk_edit_string_zero_terminated(struct nk_context *ctx, nk_flags flags,
    char *buffer, int max, nk_plugin_filter filter)
{
    nk_flags result;
    int len = nk_strlen(buffer);
    result = nk_edit_string(ctx, flags, buffer, &len, max, filter);
    buffer[NK_MIN(NK_MAX(max-1,0), len)] = '\0';
    return result;
}
