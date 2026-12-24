#include "../../../../neuklear.h"
#include "../../../../neuklear_internal.h"
#include "../neuklear_sheet.h"

/* ===============================================================
 *
 *                          NAMES FOR COLORS
 *
 * A color that is needed in many places gets a name.
 * ===============================================================*/
/* Counts how often the members ask for a color and returns the most frequent one.
 * "common" is one of the classic colors, or -1 for all that still differs and has
 * no name. */
NK_LIB int
nk_sheet_often(struct nk_sheet_writer *w, struct nk_style *marks, int common,
    struct nk_color *color)
{
    enum {DIFFERENT = 128};
    struct nk_color found[DIFFERENT];
    int counts[DIFFERENT];
    struct nk_style_value value, other;
    int i, k, count = 0, best = -1;
    for (i = 0; nk_style_get_value(w->wanted, i, &value); ++i) {
        const struct nk_color *wanted = nk_style_value_color(&value), *mark;
        if (!wanted || !wanted->a) continue;
        nk_style_get_value(common < 0 ? &w->now : marks, i, &other);
        mark = nk_style_value_color(&other);
        if (!mark) continue;
        if (common < 0) {
            struct nk_sheet_text text;
            if (nk_sheet_same_color(*mark, *wanted)) continue;
            nk_sheet_color_text(w, *wanted, &text);
            if (text.text[0] != '#') continue;
        } else if (mark->r != common + 1 || mark->g != 171 || mark->a != 255) continue;
        for (k = 0; k < count; ++k) if (nk_sheet_same_color(found[k], *wanted)) break;
        if (k == count) {
            if (count == DIFFERENT) continue;
            found[count] = *wanted;
            counts[count++] = 0;
        }
        counts[k]++;
        if (best < 0 || counts[k] > counts[best]) best = k;
    }
    if (best < 0) return 0;
    *color = found[best];
    return counts[best];
}
/* A sheet on the classic look changes the colors that it is made of. */
NK_LIB void
nk_sheet_find_common(struct nk_sheet_writer *w)
{
    struct nk_color table[NK_COLOR_COUNT];
    struct nk_style marks;
    int i;
    nk_zero_struct(marks);
    for (i = 0; i < NK_COLOR_COUNT; ++i) table[i] = nk_rgba(i + 1, 171, 205, 255);
    nk_style_fill(&marks, table);
    for (i = 0; i < NK_COLOR_COUNT; ++i) {
        const enum nk_style_colors color = (enum nk_style_colors)i;
        const char *name = nk_style_color_name(color);
        struct nk_sheet_named *named = &w->named[w->named_count];
        int k = 0;
        table[i] = nk_style_table_color(color);
        if (!nk_sheet_often(w, &marks, i, &named->color) ||
            nk_sheet_same_color(named->color, table[i])) continue;
        table[i] = named->color;
        do named->name[k] = name[k]; while (name[k++]);
        w->named_count++;
    }
    nk_style_fill(&w->now, table);
}
/* The first place of a color gives it a name: "slider.handle.hover" becomes
 * "handle_hover". */
NK_LIB void
nk_sheet_name_color(struct nk_sheet_writer *w, struct nk_color color)
{
    struct nk_sheet_named *named = &w->named[w->named_count];
    struct nk_style_entry entry;
    struct nk_style_value value;
    int i, k, len = 0, number = 1;
    nk_bool found = nk_false;
    for (i = 0; !found && nk_style_get_entry(i, &entry); ++i) {
        const struct nk_color *other;
        if (entry.is_part) continue;
        for (k = 0; !found && nk_style_entry_value(w->wanted, entry.name, k, &value); ++k) {
            other = nk_style_value_color(&value);
            found = other && nk_sheet_same_color(*other, color);
        }
    }
    for (i = nk_strlen(entry.name), k = 0; i && k < 2; --i) k += entry.name[i - 1] == '.';
    if (k == 2) ++i;
    for (; entry.name[i] && len < NK_STYLE_NAME_SIZE - 5; ++i)
        named->name[len++] = entry.name[i] == '.' ? '_' : entry.name[i];
    named->name[len] = 0;
    for (;;) {
        const struct nk_style_word name = nk_sheet_text_word(named->name);
        nk_bool taken = nk_style_word_is(name, "transparent");
        for (k = 0; k < w->named_count; ++k)
            if (nk_style_word_is(name, w->named[k].name)) taken = nk_true;
        for (k = 0; k < w->base.color_count; ++k)
            if (nk_sheet_same_word(name, w->base.colors[k].name)) taken = nk_true;
        for (k = 0; k < NK_COLOR_COUNT; ++k)
            if (nk_style_word_is(name, nk_style_color_name((enum nk_style_colors)k)))
                taken = nk_true;
        if (!taken) break;
        named->name[len] = '_';
        nk_itoa(named->name + len + 1, ++number);
    }
    named->color = color;
    w->named_count++;
}
NK_LIB void
nk_sheet_write_colors(struct nk_sheet_writer *w)
{
    struct nk_text_writer *out = w->out;
    int i, column = 0;
    if (!w->named_count) return;
    for (i = 0; i < w->named_count; ++i)
        column = NK_MAX(column, nk_strlen(w->named[i].name) + 2);
    nk_write_text(out, "\ncolors {\n");
    for (i = 0; i < w->named_count; ++i) {
        nk_sheet_write_blanks(out, 4);
        nk_write_text(out, w->named[i].name);
        nk_sheet_write_blanks(out, column - 1 - nk_strlen(w->named[i].name));
        nk_style_write_color(out, w->named[i].color);
        nk_write_char(out, '\n');
    }
    nk_write_text(out, "}\n");
}
