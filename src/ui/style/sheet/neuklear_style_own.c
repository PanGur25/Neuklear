#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"
#include "neuklear_sheet.h"

/* ===============================================================
 *
 *                          VALUES OF PROGRAMS
 *
 * What the last sheet has said about them is kept as text, because a module may
 * ask for its values long after that. Every line is "owner.name value", with
 * colors as #rrggbb.
 * ===============================================================*/
NK_INTERN nk_bool
nk_style_is_owner(struct nk_style_word line, struct nk_style_word owner)
{
    if (line.len <= owner.len || line.text[owner.len] != '.') return nk_false;
    line.len = owner.len;
    return nk_sheet_same_word(line, owner);
}
/* Takes the next line of the kept text apart. */
NK_INTERN nk_bool
nk_style_next_own(const struct nk_str *text, int *at, struct nk_style_word *name,
    struct nk_style_word *value)
{
    const char *kept = nk_str_get_const(text);
    const int len = nk_str_len_char(text);
    if (!kept || *at >= len) return nk_false;
    name->text = kept + *at;
    for (name->len = 0; kept[*at] != ' '; ++*at) name->len++;
    value->text = kept + ++*at;
    for (value->len = 0; kept[*at] != '\n'; ++*at) value->len++;
    ++*at;
    return nk_true;
}
/* What was said first counts: the upper layers of a sheet come first. */
NK_LIB void
nk_style_add_own(struct nk_context *ctx, struct nk_style_word owner,
    struct nk_style_word name, struct nk_style_word value)
{
    struct nk_str *text = &ctx->own.text;
    struct nk_style_word old, unused;
    int at = 0, before;
    if (!ctx->own.has_memory) return;
    while (nk_style_next_own(text, &at, &old, &unused)) {
        if (!nk_style_is_owner(old, owner)) continue;
        old.text += owner.len + 1;
        old.len -= owner.len + 1;
        if (nk_sheet_same_word(old, name)) return;
    }
    before = nk_str_len_char(text);
    if (!nk_str_append_text_char(text, owner.text, owner.len) ||
        !nk_str_append_text_char(text, ".", 1) ||
        !nk_str_append_text_char(text, name.text, name.len) ||
        !nk_str_append_text_char(text, " ", 1) ||
        !nk_str_append_text_char(text, value.text, value.len) ||
        !nk_str_append_text_char(text, "\n", 1)) /* no memory: no half lines */
        nk_str_remove_chars(text, nk_str_len_char(text) - before);
}
NK_LIB void
nk_style_forget_own(struct nk_context *ctx)
{
    if (ctx->own.has_memory) nk_str_clear(&ctx->own.text);
}
NK_LIB void
nk_style_free_own(struct nk_context *ctx)
{
    if (ctx->own.has_memory) nk_str_free(&ctx->own.text);
    nk_zero_struct(ctx->own);
}
NK_LIB const struct nk_style_own_value*
nk_style_find_own(const struct nk_context *ctx, struct nk_style_word owner,
    struct nk_style_word name)
{
    const struct nk_style_own_value *value;
    int i;
    if (!ctx) return 0;
    for (i = 0; i < ctx->own.count; ++i) {
        if (!nk_style_word_is(owner, ctx->own.known[i]->name)) continue;
        for (value = ctx->own.known[i]->values; value->name; ++value)
            if (nk_style_word_is(name, value->name)) return value;
    }
    return 0;
}
/* One value as it stands in a sheet; nk_false if it does not fit. */
NK_LIB nk_bool
nk_style_read_own(struct nk_sheet *sheet, struct nk_style *style,
    enum nk_style_value_type type, struct nk_style_word text, void *data)
{
    const char *at = text.text, *end = text.text + text.len;
    struct nk_style_value value;
    struct nk_style_word word;
    struct nk_vec2 pair;
    if (type == NK_STYLE_VALUE_COLOR)
        return nk_sheet_find_color(sheet, style, nk_sheet_next_value(&at, end), 0,
            (struct nk_color*)data);
    if (type == NK_STYLE_VALUE_PAIR) { /* one number stands for both */
        if (!nk_style_read_number(nk_style_next_word(&at, end), &pair.x)) return nk_false;
        pair.y = pair.x;
        word = nk_style_next_word(&at, end);
        if (word.len && !nk_style_read_number(word, &pair.y)) return nk_false;
        *(struct nk_vec2*)data = pair;
        return nk_true;
    }
    value.name[0] = 0;
    value.type = type;
    value.data = data;
    return nk_style_read_value(&value, &at, end);
}
NK_INTERN void
nk_style_know_own(struct nk_context *ctx, const struct nk_style_own *own)
{
    int i;
    for (i = 0; i < ctx->own.count; ++i) if (ctx->own.known[i] == own) return;
    NK_ASSERT(i < NK_STYLE_OWN_MAX);
    if (i < NK_STYLE_OWN_MAX) ctx->own.known[ctx->own.count++] = own;
}
/* The standard value, then what the sheet says. */
NK_INTERN void
nk_style_present_own(struct nk_context *ctx, const struct nk_style_own *own,
    const struct nk_style_own_value *value, void *data)
{
    const struct nk_style_word owner = nk_sheet_text_word(own->name);
    struct nk_style_word name, text;
    int at = 0;
    const nk_bool fits = nk_style_read_own(0, &ctx->style, value->type,
        nk_sheet_text_word(value->standard), data);
    NK_ASSERT(fits); /* the standard value is written wrong */
    NK_UNUSED(fits);
    if (!ctx->own.has_memory) return;
    while (nk_style_next_own(&ctx->own.text, &at, &name, &text)) {
        if (!nk_style_is_owner(name, owner)) continue;
        name.text += owner.len + 1;
        name.len -= owner.len + 1;
        if (!nk_style_word_is(name, value->name)) continue;
        nk_style_read_own(0, &ctx->style, value->type, text, data);
        return;
    }
}
NK_API void
nk_style_own(struct nk_context *ctx, const struct nk_style_own *own, void *values)
{
    const struct nk_style_own_value *value;
    NK_ASSERT(ctx);
    NK_ASSERT(own);
    NK_ASSERT(values);
    if (!ctx || !own || !values) return;
    nk_style_know_own(ctx, own);
    for (value = own->values; value->name; ++value)
        nk_style_present_own(ctx, own, value, (nk_byte*)values + value->offset);
}
NK_API void
nk_style_own_follow(struct nk_context *ctx, const struct nk_style_own *own,
    void *values, void *last)
{
    const struct nk_style_own_value *value;
    NK_ASSERT(ctx);
    NK_ASSERT(own);
    NK_ASSERT(values);
    NK_ASSERT(last);
    if (!ctx || !own || !values || !last) return;
    nk_style_know_own(ctx, own);
    for (value = own->values; value->name; ++value) {
        nk_byte *present = (nk_byte*)values + value->offset;
        nk_byte *before = (nk_byte*)last + value->offset;
        const int size = value->type == NK_STYLE_VALUE_PAIR ? (int)sizeof(struct nk_vec2) :
            value->type == NK_STYLE_VALUE_COLOR ? (int)sizeof(struct nk_color) : (int)sizeof(int);
        int i;
        for (i = 0; i < size && present[i] == before[i]; ++i);
        nk_style_present_own(ctx, own, value, before);
        if (i == size) NK_MEMCPY(present, before, (nk_size)size);
    }
}
NK_API const struct nk_style_own*
nk_style_get_own(const struct nk_context *ctx, int index)
{
    NK_ASSERT(ctx);
    if (!ctx || index < 0 || index >= ctx->own.count) return 0;
    return ctx->own.known[index];
}
/* Everything but the cursors and the font. */
NK_LIB void
nk_style_take_look(struct nk_style *style, const struct nk_style *look)
{
    const struct nk_style before = *style;
    *style = *look;
    style->font = before.font;
    NK_MEMCPY((void*)style->cursors, before.cursors, sizeof(before.cursors));
    style->cursor_active = before.cursor_active;
    style->cursor_last = before.cursor_last;
    style->cursor_visible = before.cursor_visible;
}
NK_API void
nk_style_copy(struct nk_context *to, const struct nk_context *from)
{
    NK_ASSERT(to);
    NK_ASSERT(from);
    if (!to || !from || to == from) return;
    nk_style_take_look(&to->style, &from->style);
    to->style.font = from->style.font;
    nk_style_forget_own(to);
    if (to->own.has_memory && from->own.has_memory && nk_str_len_char(&from->own.text))
        nk_str_append_text_char(&to->own.text, nk_str_get_const(&from->own.text),
            nk_str_len_char(&from->own.text));
}
