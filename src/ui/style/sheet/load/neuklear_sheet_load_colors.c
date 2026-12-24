#include "../../../../neuklear.h"
#include "../../../../neuklear_internal.h"
#include "../neuklear_sheet.h"

/* ===============================================================
 *
 *                          COLORS OF A SHEET
 *
 * Finds a color by its name, also through other names and shades.
 * ===============================================================*/
NK_LIB struct nk_sheet_color*
nk_sheet_named_color(struct nk_sheet *sheet, struct nk_style_word name)
{
    int i;
    for (i = 0; i < sheet->color_count; ++i)
        if (nk_sheet_same_word(sheet->colors[i].name, name)) return &sheet->colors[i];
    return 0;
}
NK_INTERN int
nk_sheet_common_color(struct nk_style_word name)
{
    int i;
    for (i = 0; i < NK_COLOR_COUNT; ++i)
        if (nk_style_word_is(name, nk_style_color_name((enum nk_style_colors)i))) return i;
    return -1;
}
NK_LIB nk_bool
nk_sheet_is_path(struct nk_style_word word)
{
    int i;
    for (i = 0; i < word.len; ++i) if (word.text[i] == '.') return nk_true;
    return nk_false;
}
/* The color "button.hover" stands for: the first member of the name with one. */
NK_INTERN int
nk_sheet_color_member(struct nk_style_word path, struct nk_style *style,
    struct nk_style_value *value)
{
    struct nk_sheet_block block;
    const struct nk_style_name *name;
    int i, member;
    if (!nk_sheet_find_path(path, &block, &name)) return -1;
    for (i = 0; (member = nk_sheet_member(&block, name, i, style, value)) >= 0; ++i)
        if (value->type == NK_STYLE_VALUE_COLOR || value->type == NK_STYLE_VALUE_ITEM)
            return member;
    return -1;
}
/* Whether a color can be meant. Says what is wrong if not. */
NK_LIB nk_bool
nk_sheet_check_color(struct nk_sheet *sheet, struct nk_style_word word, int line)
{
    struct nk_style_tint tint;
    struct nk_style_value value;
    struct nk_color color;
    struct nk_style_word name;
    if (!word.len || !nk_style_read_tint(word.text, word.len, &tint)) {
        nk_sheet_say(sheet->report, line, "this is no color:", word.text, word.len);
        return nk_false;
    }
    name.text = tint.color;
    name.len = tint.color_len;
    if (name.text[0] == '#') {
        if (nk_style_read_color(name, &color)) return nk_true;
        nk_sheet_say(sheet->report, line, "a color is #rrggbb or #rrggbbaa, not",
            name.text, name.len);
        return nk_false;
    }
    if (nk_style_word_is(name, "transparent") || nk_sheet_named_color(sheet, name) ||
        nk_sheet_common_color(name) >= 0) return nk_true;
    if (nk_sheet_is_path(name) && nk_sheet_color_member(name, 0, &value) >= 0) return nk_true;
    nk_sheet_say(sheet->report, line, "there is no color", name.text, name.len);
    return nk_false;
}
/* Follows "like" to the line that has the value. Returns the member where the way
 * ends, -1 in a ring. */
NK_LIB int
nk_sheet_follow(const struct nk_sheet *sheet, int member, int *depth)
{
    while (sheet->members[member].rank && sheet->members[member].like >= 0) {
        if (++*depth > NK_SHEET_STEPS) return -1;
        member = sheet->members[member].like;
    }
    return member;
}
/* Works out a color. Without a sheet only elements of the style are known. */
NK_LIB nk_bool
nk_sheet_find_color(struct nk_sheet *sheet, struct nk_style *style,
    struct nk_style_word word, int depth, struct nk_color *color)
{
    struct nk_style_tint tint;
    struct nk_style_word name;
    const struct nk_sheet_color *named;
    if (++depth > NK_SHEET_STEPS || !word.len ||
        !nk_style_read_tint(word.text, word.len, &tint)) return nk_false;
    name.text = tint.color;
    name.len = tint.color_len;
    if (name.text[0] == '#') {
        if (!nk_style_read_color(name, color)) return nk_false;
    } else if (nk_style_word_is(name, "transparent")) {
        *color = nk_rgba(0, 0, 0, 0);
    } else if (nk_sheet_is_path(name)) {
        struct nk_style_value value;
        const struct nk_color *found;
        int member;
        if (sheet && !sheet->has_start) return nk_false; /* it is being made */
        member = nk_sheet_color_member(name, sheet ? &sheet->start : style, &value);
        if (member < 0) return nk_false;
        if (sheet) {
            member = nk_sheet_follow(sheet, member, &depth);
            if (member < 0) return nk_false;
            if (sheet->members[member].rank) {
                if (!nk_sheet_find_color(sheet, style, sheet->members[member].value,
                    depth, color)) return nk_false;
                *color = nk_style_tint_color(&tint, *color);
                return nk_true;
            }
            nk_style_get_value(&sheet->start, member, &value);
        }
        found = nk_style_value_color(&value);
        *color = found ? *found : nk_rgba(0, 0, 0, 0); /* an image */
    } else if (!sheet) {
        return nk_false;
    } else if ((named = nk_sheet_named_color(sheet, name)) != 0) {
        if (!nk_sheet_find_color(sheet, style, named->value, depth, color)) return nk_false;
    } else {
        const int common = nk_sheet_common_color(name);
        if (common < 0) return nk_false;
        *color = sheet->table[common];
    }
    *color = nk_style_tint_color(&tint, *color);
    return nk_true;
}
