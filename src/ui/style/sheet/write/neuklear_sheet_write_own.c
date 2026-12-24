#include "../../../../neuklear.h"
#include "../../../../neuklear_internal.h"
#include "../neuklear_sheet.h"

/* ===============================================================
 *
 *                          VALUES OF PROGRAMS
 *
 * Writes the blocks of programs and modules with their comments.
 * ===============================================================*/
/* One value of a program, with the name of its color if it has one. */
NK_INTERN void
nk_sheet_write_own_value(struct nk_sheet_writer *w, struct nk_style_word name,
    struct nk_style_word value, int column)
{
    struct nk_color color;
    struct nk_sheet_text text;
    nk_sheet_write_blanks(w->out, 4);
    nk_sheet_write_word(w->out, name);
    nk_sheet_write_blanks(w->out, column - name.len);
    if (nk_style_read_color(value, &color)) {
        nk_sheet_color_text(w, color, &text);
        nk_write_text(w->out, text.text);
    } else nk_sheet_write_word(w->out, value);
    nk_write_char(w->out, '\n');
}
NK_INTERN void
nk_sheet_open_own(struct nk_text_writer *out, struct nk_style_word owner, nk_bool is_module)
{
    nk_write_text(out, is_module ? "\nmodule " : "\nprogram ");
    nk_sheet_write_word(out, owner);
    nk_write_text(out, " {\n");
}
/* "space.axis_x" is the owner "space" and the name "axis_x". */
NK_INTERN nk_bool
nk_sheet_split_own(struct nk_style_word word, struct nk_style_word *owner,
    struct nk_style_word *name)
{
    int i, dot = -1;
    for (i = 0; i < word.len; ++i) if (word.text[i] == '.') dot = i;
    if (dot <= 0 || dot + 1 == word.len) return nk_false;
    owner->text = word.text;
    owner->len = dot;
    name->text = word.text + dot + 1;
    name->len = word.len - dot - 1;
    return nk_true;
}

/* A text of lines "owner.name value" between others: an old style, or what the
 * context remembers. Known members are not among them. */
struct nk_sheet_own_line {
    const char *begin, *comments;   /* the ones above it, or its own begin */
    struct nk_style_word owner, name, value;
};
NK_INTERN nk_bool
nk_sheet_next_own(const char **at, const char *end, struct nk_sheet_own_line *line)
{
    const char *comments = 0;
    while (*at < end) {
        struct nk_style_value value;
        struct nk_style_word word;
        const char *begin = *at, *from, *line_end = *at;
        while (line_end < end && *line_end != '\n') ++line_end;
        from = begin;
        word = nk_style_next_word(&from, line_end);
        *at = line_end < end ? line_end + 1 : end;
        if (!word.len) {
            comments = 0; /* those above belong to something else */
            continue;
        }
        if (word.text[0] == '#') {
            if (!comments) comments = begin;
            continue;
        }
        if (nk_sheet_split_own(word, &line->owner, &line->name) &&
            nk_style_find_member(0, word.text, word.len, &value) < 0) {
            line->begin = begin;
            line->comments = comments ? comments : begin;
            while (from < line_end && nk_is_blank(*from)) ++from;
            while (line_end > from && nk_is_blank(line_end[-1])) --line_end;
            line->value.text = from;
            line->value.len = (int)(line_end - from);
            if (line->value.len) return nk_true;
        }
        comments = 0;
    }
    return nk_false;
}
NK_LIB void
nk_sheet_write_comments(struct nk_text_writer *out, const char *at, const char *end, int indent)
{
    while (at < end) {
        while (at < end && nk_is_blank(*at)) ++at;
        while (at < end && *at == '#') ++at;
        if (at == end) return;
        nk_sheet_write_blanks(out, indent);
        nk_write_text(out, "//");
        while (at < end && *at != '\n') {
            if (*at != '\r') nk_write_char(out, *at);
            ++at;
        }
        nk_write_char(out, '\n');
    }
}
NK_LIB void
nk_sheet_write_own(struct nk_sheet_writer *w, const struct nk_context *ctx,
    const char *text, nk_size len)
{
    const char *at = text, *end = text + len;
    struct nk_sheet_own_line first, line;
    while (nk_sheet_next_own(&at, end, &first)) {
        const char *before = text, *all = text;
        const struct nk_style_own *own;
        nk_bool is_module = nk_false, had = nk_false;
        int column = 0, i;
        while (nk_sheet_next_own(&before, end, &line) && line.begin < first.begin)
            if (nk_sheet_same_word(line.owner, first.owner)) had = nk_true;
        if (had) continue; /* its block is written already */
        for (i = 0; ctx && (own = nk_style_get_own(ctx, i)) != 0; ++i)
            if (nk_style_word_is(first.owner, own->name)) is_module = own->is_module;
        while (nk_sheet_next_own(&all, end, &line))
            if (nk_sheet_same_word(line.owner, first.owner))
                column = NK_MAX(column, line.name.len + 2);
        nk_sheet_open_own(w->out, first.owner, is_module);
        all = text;
        while (nk_sheet_next_own(&all, end, &line)) {
            if (!nk_sheet_same_word(line.owner, first.owner)) continue;
            if (line.comments < line.begin) {
                if (line.begin != first.begin) nk_write_char(w->out, '\n');
                nk_sheet_write_comments(w->out, line.comments, line.begin, 4);
            }
            nk_sheet_write_own_value(w, line.name, line.value, column);
        }
        nk_write_text(w->out, "}\n");
    }
}
/* What is said about a program in the base, as it stands there. */
NK_INTERN nk_bool
nk_sheet_base_own(const struct nk_sheet *base, const struct nk_sheet_own_line *line,
    struct nk_style_word *value)
{
    static const char *const blocks[] = {"program ", "module "};
    char name[2 * NK_STYLE_NAME_SIZE];
    struct nk_text_writer out;
    int i, k;
    for (i = 0; i < base->layer_count; ++i) for (k = 0; k < 2; ++k) {
        nk_write_begin(&out, name, sizeof(name));
        nk_write_text(&out, blocks[k]);
        nk_sheet_write_word(&out, line->owner);
        nk_write_char(&out, '.');
        nk_sheet_write_word(&out, line->name);
        if (nk_write_end(&out) < sizeof(name) && nk_style_sheet_get(base->layers[i].text,
            base->layers[i].len, name, &value->text, &value->len)) return nk_true;
    }
    return nk_false;
}
NK_INTERN nk_bool
nk_sheet_find_own(const char *text, nk_size len, const struct nk_sheet_own_line *wanted,
    struct nk_sheet_own_line *line)
{
    const char *at = text;
    while (nk_sheet_next_own(&at, text + len, line))
        if (nk_sheet_same_word(line->owner, wanted->owner) &&
            nk_sheet_same_word(line->name, wanted->name)) return nk_true;
    return nk_false;
}
NK_INTERN void
nk_sheet_add_own(struct nk_context *ctx, const struct nk_sheet_own_line *line)
{
    nk_style_add_own(ctx, line->owner, line->name, line->value);
}
/* The values of programs that the base does not give already. What the base has and
 * the present style has not gets its standard value. */
NK_LIB void
nk_sheet_write_own_changes(struct nk_sheet_writer *w, struct nk_context *ctx,
    const char *base, const struct nk_style_bases *bases)
{
    const struct nk_str now = ctx->own.text;
    struct nk_str below;
    struct nk_sheet_own_line line, other;
    struct nk_text_writer out;
    struct nk_style unused;
    const char *all = nk_str_get_const(&now), *at, *known;
    const nk_size len = (nk_size)nk_str_len_char(&now);
    nk_size known_len;
    char head[128];

    /* the context keeps one text at a time: first that of the base ... */
    nk_str_init(&ctx->own.text, &now.buffer.pool, NK_STYLE_OWN_MEMORY);
    nk_write_begin(&out, head, sizeof(head));
    nk_sheet_write_head(&out, "", base);
    nk_write_end(&out);
    nk_sheet_load_all(&w->base, ctx, &unused, head, out.len, bases, 0);
    below = ctx->own.text;
    known = nk_str_get_const(&below);
    known_len = (nk_size)nk_str_len_char(&below);

    /* ... then the lines to write */
    nk_str_init(&ctx->own.text, &now.buffer.pool, NK_STYLE_OWN_MEMORY);
    for (at = all; all && nk_sheet_next_own(&at, all + len, &line);) {
        struct nk_style_word value;
        if (known && nk_sheet_find_own(known, known_len, &line, &other) &&
            nk_sheet_same_word(line.value, other.value) &&
            !(nk_sheet_base_own(&w->base, &line, &value) &&
                nk_sheet_uses_member(&w->base, value))) continue;
        nk_sheet_add_own(ctx, &line);
    }
    for (at = known; known && nk_sheet_next_own(&at, known + known_len, &line);) {
        const struct nk_style_own_value *own = nk_style_find_own(ctx, line.owner, line.name);
        if (!own || (all && nk_sheet_find_own(all, len, &line, &other))) continue;
        line.value = nk_sheet_text_word(own->standard);
        nk_sheet_add_own(ctx, &line);
    }
    all = nk_str_get_const(&ctx->own.text);
    if (all) nk_sheet_write_own(w, ctx, all, (nk_size)nk_str_len_char(&ctx->own.text));
    nk_str_free(&ctx->own.text);
    nk_str_free(&below);
    ctx->own.text = now;
}
