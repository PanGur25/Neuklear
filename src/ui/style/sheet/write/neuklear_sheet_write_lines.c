#include "../../../../neuklear.h"
#include "../../../../neuklear_internal.h"
#include "../neuklear_sheet.h"

/* ===============================================================
 *
 *                          VALUES AND LINES
 *
 * A value as text, and one line of a sheet.
 * ===============================================================*/
/* ------------------------------------------------------------------ values */

NK_LIB nk_bool
nk_sheet_same_color(struct nk_color a, struct nk_color b)
{
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}
/* The name of a color, or #rrggbb. */
NK_LIB void
nk_sheet_color_text(struct nk_sheet_writer *w, struct nk_color color,
    struct nk_sheet_text *text)
{
    struct nk_text_writer out;
    struct nk_color other;
    int i, k;
    nk_write_begin(&out, text->text, sizeof(text->text));
    if (!color.r && !color.g && !color.b && !color.a) {
        nk_write_text(&out, "transparent");
        nk_write_end(&out);
        return;
    }
    for (i = 0; i < w->named_count; ++i) {
        if (!nk_sheet_same_color(w->named[i].color, color)) continue;
        nk_write_text(&out, w->named[i].name);
        nk_write_end(&out);
        return;
    }
    for (i = 0; i < w->base.color_count; ++i) {
        const struct nk_sheet_color *known = &w->base.colors[i];
        for (k = 0; k < w->named_count; ++k)
            if (nk_style_word_is(known->name, w->named[k].name)) break;
        if (k < w->named_count || known->name.len >= NK_SHEET_TEXT) continue;
        if (!nk_sheet_find_color(&w->base, 0, known->name, 0, &other) ||
            !nk_sheet_same_color(other, color)) continue;
        for (k = 0; k < known->name.len; ++k) nk_write_char(&out, known->name.text[k]);
        nk_write_end(&out);
        return;
    }
    nk_style_write_color(&out, color);
    nk_write_end(&out);
    for (i = 0; text->text[i]; ++i) text->text[i] = text->text[i + 1]; /* the blank */
}
/* What stands behind the name of a member, "" for an image. */
NK_INTERN void
nk_sheet_value_text(struct nk_sheet_writer *w, const struct nk_style_value *value,
    struct nk_sheet_text *text)
{
    const struct nk_color *color = nk_style_value_color(value);
    const char *choice = nk_style_choice_name(value->type, nk_style_get_choice(value));
    struct nk_text_writer out;
    int i;
    text->text[0] = 0;
    if (color) {
        nk_sheet_color_text(w, *color, text);
        return;
    }
    nk_write_begin(&out, text->text, sizeof(text->text));
    if (choice) {
        nk_write_text(&out, choice);
        nk_write_end(&out);
        return;
    }
    if (value->type == NK_STYLE_VALUE_NUMBER || value->type == NK_STYLE_VALUE_FACTOR)
        nk_style_write_number(&out, *(const float*)value->data);
    else if (value->type == NK_STYLE_VALUE_PAIR) {
        const struct nk_vec2 *pair = (const struct nk_vec2*)value->data;
        nk_style_write_number(&out, pair->x);
        if (pair->x != pair->y) nk_style_write_number(&out, pair->y);
    }
    nk_write_end(&out);
    for (i = 0; text->text[i]; ++i) text->text[i] = text->text[i + 1];
}
/* An image cannot be stored. */
NK_LIB nk_bool
nk_sheet_is_image(const struct nk_style_value *value)
{
    return value->type == NK_STYLE_VALUE_ITEM && !nk_style_value_color(value);
}
/* Whether both would be written the same: numbers are rounded there. */
NK_LIB nk_bool
nk_sheet_same_value(struct nk_sheet_writer *w, const struct nk_style_value *a,
    const struct nk_style_value *b)
{
    const struct nk_color *color = nk_style_value_color(a), *other = nk_style_value_color(b);
    struct nk_sheet_text text, other_text;
    if (color && other) return nk_sheet_same_color(*color, *other);
    if (color || other || a->type != b->type) return nk_false;
    if (a->type == NK_STYLE_VALUE_NUMBER || a->type == NK_STYLE_VALUE_FACTOR) {
        if (*(const float*)a->data == *(const float*)b->data) return nk_true;
    } else if (a->type == NK_STYLE_VALUE_PAIR) {
        const struct nk_vec2 *x = (const struct nk_vec2*)a->data, *y = (const struct nk_vec2*)b->data;
        if (x->x == y->x && x->y == y->y) return nk_true;
    } else return nk_style_get_choice(a) == nk_style_get_choice(b);
    nk_sheet_value_text(w, a, &text);
    nk_sheet_value_text(w, b, &other_text);
    return nk_style_word_is(nk_sheet_text_word(text.text), other_text.text);
}
NK_INTERN void
nk_sheet_copy_value(const struct nk_style_value *to, const struct nk_style_value *from)
{
    const struct nk_color *color = nk_style_value_color(from);
    if (color) {
        if (to->type == NK_STYLE_VALUE_COLOR) *(struct nk_color*)to->data = *color;
        else if (to->type == NK_STYLE_VALUE_ITEM)
            *(struct nk_style_item*)to->data = nk_style_item_color(*color);
    } else if (from->type == NK_STYLE_VALUE_NUMBER || from->type == NK_STYLE_VALUE_FACTOR)
        *(float*)to->data = *(const float*)from->data;
    else if (from->type == NK_STYLE_VALUE_PAIR)
        *(struct nk_vec2*)to->data = *(const struct nk_vec2*)from->data;
    else nk_style_set_choice(to, nk_style_get_choice(from));
}

/* A line changes a member, and with it all that is like it in the base. */
NK_LIB void
nk_sheet_change(struct nk_sheet_writer *w, int member, const struct nk_style_value *to,
    const struct nk_style_value *from)
{
    int i;
    w->written[member] = 1;
    nk_sheet_copy_value(to, from);
    for (i = 0; i < w->liked_count; ++i) {
        const int first = w->liked[i];
        struct nk_style_value value;
        int at = first, depth = 0;
        /* the way through the base stops at a member with a line of its own */
        while (at != member && !w->written[at] && w->base.members[at].rank &&
            w->base.members[at].like >= 0 && depth++ < NK_SHEET_DEPTH)
            at = w->base.members[at].like;
        if (at != member || first == member) continue;
        nk_style_get_value(&w->now, first, &value);
        nk_sheet_copy_value(&value, from);
    }
}
/* Whether a member still needs a line. */
NK_INTERN nk_bool
nk_sheet_is_missing(struct nk_sheet_writer *w, int member, const struct nk_style_value *now,
    const struct nk_style_value *wanted)
{
    if (w->forced[member] && !w->written[member]) return nk_true;
    return !nk_sheet_same_value(w, now, wanted);
}

/* ------------------------------------------------------------------- lines */

NK_LIB void
nk_sheet_write_blanks(struct nk_text_writer *out, int count)
{
    while (count-- > 0) nk_write_char(out, ' ');
}
/* "column" is where the value begins, seen from the name. */
NK_INTERN void
nk_sheet_write_line(struct nk_sheet_writer *w, int depth, const char *name, int column,
    const char *value, const char *more)
{
    if (!w->out) return;
    nk_sheet_write_blanks(w->out, depth * 4);
    nk_write_text(w->out, name);
    nk_sheet_write_blanks(w->out, NK_MAX(column - nk_strlen(name), 2));
    nk_write_text(w->out, value);
    if (value[0] && more[0]) nk_write_char(w->out, ' ');
    nk_write_text(w->out, more);
    nk_write_char(w->out, '\n');
}
/* A group of parts is only written where all of them want the same. */
NK_INTERN nk_bool
nk_sheet_parts_agree(struct nk_sheet_writer *w, const struct nk_sheet_block *block,
    const struct nk_style_name *name)
{
    const int words = nk_sheet_count_members(block, name) / block->count;
    struct nk_style_value first, value;
    int i;
    for (i = words; i < words * block->count; ++i) {
        nk_sheet_member(block, name, i % words, w->wanted, &first);
        nk_sheet_member(block, name, i, w->wanted, &value);
        if (!nk_sheet_same_value(w, &first, &value)) return nk_false;
    }
    return nk_true;
}
/* The width and the color, whichever is still missing. */
NK_INTERN int
nk_sheet_write_border(struct nk_sheet_writer *w, const struct nk_sheet_block *block,
    const struct nk_style_name *name, int depth, int column)
{
    struct nk_sheet_text parts[2];
    nk_bool missing[2];
    struct nk_style_value value, current;
    int i, is_color, member;
    parts[0].text[0] = parts[1].text[0] = 0;
    missing[0] = missing[1] = nk_false;
    for (i = 0; nk_sheet_member(block, name, i, w->wanted, &value) >= 0; ++i) {
        is_color = value.type != NK_STYLE_VALUE_NUMBER;
        member = nk_sheet_member(block, name, i, &w->now, &current);
        if (!nk_sheet_is_missing(w, member, &current, &value)) continue;
        if (w->out) nk_sheet_value_text(w, &value, &parts[is_color]);
        missing[is_color] = nk_true;
        nk_sheet_change(w, member, &current, &value);
    }
    if (!missing[0] && !missing[1]) return 0;
    nk_sheet_write_line(w, depth, name->name, column, missing[0] ? parts[0].text : "",
        missing[1] ? parts[1].text : "");
    return 1;
}
/* A name for several members is worth it if it saves lines of its own. */
NK_LIB int
nk_sheet_write_value(struct nk_sheet_writer *w, const struct nk_sheet_block *block,
    const struct nk_style_name *name, int depth, int column)
{
    enum {MOST = 8};
    struct nk_style_value wanted[MOST], current;
    struct nk_sheet_text text;
    const int words = nk_sheet_count_members(block, name) / block->count;
    int i, k, member, best = 0, best_count = 0, missing = 0;
    nk_bool differs = nk_false;
    NK_ASSERT(words <= MOST);
    if (!nk_sheet_parts_agree(w, block, name)) return 0;
    if (nk_style_word_is(nk_sheet_text_word(name->name), "border"))
        return nk_sheet_write_border(w, block, name, depth, column);
    for (i = 0; i < words; ++i) {
        nk_sheet_member(block, name, i, w->wanted, &wanted[i]);
        if (nk_sheet_is_image(&wanted[i])) return 0;
        differs = nk_false;
        for (k = i; k < words * block->count; k += words) {
            member = nk_sheet_member(block, name, k, &w->now, &current);
            if (nk_sheet_is_missing(w, member, &current, &wanted[i])) differs = nk_true;
        }
        missing += differs;
    }
    if (!missing) return 0;
    for (i = 0; i < words; ++i) {
        int count = 0;
        for (k = 0; k < words; ++k) count += nk_sheet_same_value(w, &wanted[i], &wanted[k]);
        if (count > best_count) {
            best = i;
            best_count = count;
        }
    }
    if (words > 1 && 1 + words - best_count >= missing) return 0;
    for (i = 0; (member = nk_sheet_member(block, name, i, &w->now, &current)) >= 0; ++i)
        nk_sheet_change(w, member, &current, &wanted[best]);
    if (w->out) nk_sheet_value_text(w, &wanted[best], &text);
    nk_sheet_write_line(w, depth, name->name, column, w->out ? text.text : "", "");
    return 1;
}
