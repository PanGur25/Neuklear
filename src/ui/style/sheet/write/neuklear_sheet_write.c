#include "../../../../neuklear.h"
#include "../../../../neuklear_internal.h"
#include "../neuklear_sheet.h"

/* ===============================================================
 *
 *                          WRITING A STYLE SHEET
 *
 * Makes a short sheet out of a whole style. "now" is the look that the lines
 * written so far give, "wanted" is the one to reach; a line is only written for
 * what still differs.
 * ===============================================================*/
NK_LIB void
nk_sheet_write_head(struct nk_text_writer *out, const char *name, const char *base)
{
    nk_write_text(out, "style \"");
    for (; name && *name; ++name)
        nk_write_char(out, *name == '"' || *name == '\n' ? '\'' : *name);
    nk_write_text(out, "\"\nbase  ");
    nk_write_text(out, base && *base ? base : "classic");
    nk_write_char(out, '\n');
}
/* A color of the base that is taken from an element, as in "button.hover". */
NK_LIB nk_bool
nk_sheet_uses_member(struct nk_sheet *sheet, struct nk_style_word word)
{
    struct nk_style_tint tint;
    struct nk_style_word name;
    struct nk_color color;
    int i, k;
    for (i = 0; i < NK_SHEET_COLORS; ++i) {
        if (!word.len || !nk_style_read_tint(word.text, word.len, &tint)) return nk_false;
        name.text = tint.color;
        name.len = tint.color_len;
        if (nk_style_read_color(name, &color)) return nk_false;
        for (k = 0; k < name.len; ++k) if (name.text[k] == '.') return nk_true;
        for (k = 0; k < sheet->color_count; ++k)
            if (nk_sheet_same_word(sheet->colors[k].name, name)) break;
        if (k == sheet->color_count) return nk_false;
        word = sheet->colors[k].value;
    }
    return nk_false;
}
/* A line can also change a member that was all right before: it is like the other
 * one in the base. Such members get lines of their own; that can move others, so it
 * is repeated until nothing is wrong any more. */
NK_INTERN void
nk_sheet_settle(struct nk_sheet_writer *w)
{
    struct nk_sheet_block top;
    struct nk_sheet_state before;
    struct nk_style_value value, wanted;
    int i, wrong;
    nk_sheet_top(&top);
    for (i = 0; i < NK_SHEET_MEMBERS; ++i) {
        const struct nk_sheet_choice *choice = &w->base.members[i];
        if (choice->rank && choice->like < 0 && nk_style_get_value(&w->now, i, &value) &&
            nk_style_value_color(&value) && nk_sheet_uses_member(&w->base, choice->value))
            w->forced[i] = 1;
    }
    do {
        wrong = 0;
        nk_sheet_begin_try(w, &before);
        nk_sheet_write_parts(w, &top, "", 0);
        for (i = 0; nk_style_get_value(&w->now, i, &value); ++i) {
            nk_style_get_value(w->wanted, i, &wanted);
            if (nk_sheet_is_image(&wanted) || nk_sheet_same_value(w, &value, &wanted) ||
                w->forced[i]) continue;
            w->forced[i] = 1;
            ++wrong;
        }
        nk_sheet_end_try(w, &before);
    } while (wrong);
}
/* Everything but the values of programs. */
NK_INTERN nk_bool
nk_sheet_write_style(struct nk_sheet_writer *w, struct nk_text_writer *out,
    struct nk_style *wanted, const char *name, const char *base,
    const struct nk_style_bases *bases)
{
    struct nk_sheet_block top;
    struct nk_text_writer head;
    struct nk_color color;
    char text[128];
    int i;
    nk_zero(w, sizeof(*w));
    w->out = out;
    w->wanted = wanted;
    nk_write_begin(&head, text, sizeof(text));
    nk_sheet_write_head(&head, "", base);
    nk_write_end(&head);
    if (!text[0] || !nk_sheet_load(&w->base, &w->now, text, head.len, bases, 0)) return nk_false;
    for (i = 0; i < NK_SHEET_MEMBERS; ++i)
        if (w->base.members[i].rank && w->base.members[i].like >= 0)
            w->liked[w->liked_count++] = i;
    if (!w->base.color_count && w->base.layer_count == 1 &&
        (!base || !*base || nk_style_word_is(nk_sheet_text_word(base), "classic"))) nk_sheet_find_common(w);
    while (w->named_count < NK_SHEET_NAMED &&
        nk_sheet_often(w, 0, -1, &color) >= NK_SHEET_OFTEN) nk_sheet_name_color(w, color);
    nk_sheet_settle(w);
    nk_sheet_write_head(out, name, base);
    nk_sheet_write_colors(w);
    nk_sheet_top(&top);
    nk_sheet_write_parts(w, &top, "", 0);
    return nk_true;
}
NK_API nk_size
nk_style_save_sheet(struct nk_context *ctx, const char *name, const char *base,
    const struct nk_style_bases *bases, char *text, nk_size size)
{
    struct nk_sheet_writer w;
    struct nk_text_writer out;
    NK_ASSERT(ctx);
    if (!ctx) return 0;
    nk_write_begin(&out, text, size);
    if (!nk_sheet_write_style(&w, &out, &ctx->style, name, base, bases)) return 0;
    if (ctx->own.has_memory) nk_sheet_write_own_changes(&w, ctx, base, bases);
    return nk_write_end(&out);
}
NK_API nk_size
nk_style_convert(const char *old_text, nk_size len, const char *name, const char *base,
    const struct nk_style_bases *bases, char *text, nk_size size)
{
    struct nk_sheet_writer w;
    struct nk_text_writer out;
    struct nk_style wanted;
    const char *at = old_text, *end = old_text + len, *start;
    int skipped;
    if (!old_text) return 0;
    nk_zero_struct(wanted);
    nk_style_fill(&wanted, 0);
    if (!nk_style_read_old(&wanted, old_text, end, 0)) return 0;
    nk_style_is_old(&at, end, &skipped);
    while (at < end && *at != '\n') ++at;
    if (at < end) ++at;
    nk_write_begin(&out, text, size);
    for (start = at; at < end && *at == '#';) { /* what the file says about itself */
        while (at < end && *at != '\n') ++at;
        if (at < end) ++at;
    }
    nk_sheet_write_comments(&out, start, at, 0);
    if (!nk_sheet_write_style(&w, &out, &wanted, name, base, bases)) return 0;
    nk_sheet_write_own(&w, 0, at, (nk_size)(end - at));
    return nk_write_end(&out);
}
/* What stands at the beginning of the styles that come with the library. */
NK_GLOBAL const char nk_sheet_help[] =
    "// A style has only what differs from its base; all of it is explained in\n"
    "// resource/styles/README.md.\n"
    "//\n"
    "// background, text and selected are for all states at once. A single one is\n"
    "// changed by normal, hover, active or text_normal, text_hover, text_active.\n"
    "// Groups set several parts at once: scrollbars (both of them), buttons (all of\n"
    "// a part), panels (popup, combo, contextual, menu, group and tooltip).\n";

NK_API nk_size
nk_style_classic_sheet(char *text, nk_size size)
{
    struct nk_text_writer out;
    int i;
    nk_write_begin(&out, text, size);
    nk_write_text(&out, "// The look that is built into the library. Everything is painted with these\n"
        "// colors: change one of them, and all of its places follow.\n//\n");
    nk_write_text(&out, nk_sheet_help);
    nk_sheet_write_head(&out, "Classic", 0);
    nk_write_text(&out, "\ncolors {\n");
    for (i = 0; i < NK_COLOR_COUNT; ++i) {
        const enum nk_style_colors color = (enum nk_style_colors)i;
        const char *name = nk_style_color_name(color);
        nk_sheet_write_blanks(&out, 4);
        nk_write_text(&out, name);
        nk_sheet_write_blanks(&out, 24 - nk_strlen(name));
        nk_style_write_color(&out, nk_style_table_color(color));
        nk_write_char(&out, '\n');
    }
    nk_write_text(&out, "}\n");
    return nk_write_end(&out);
}
