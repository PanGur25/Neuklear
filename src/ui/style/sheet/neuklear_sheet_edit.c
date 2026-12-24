#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"
#include "neuklear_sheet.h"

/* ===============================================================
 *
 *                          CHANGING A STYLE SHEET
 *
 * The text itself is changed, one line at a time: comments, the order and lines
 * that nobody knows stay as they are.
 * ===============================================================*/
#define NK_SHEET_INDENT 4

/* Where the line of a name is, or where it has to go. */
struct nk_sheet_place {
    struct nk_style_word parts[NK_SHEET_DEPTH]; /* "slider", "handle", "size" */
    int count;
    nk_bool found;
    struct nk_sheet_line line;      /* of the name itself */
    int inside;                     /* so many parts have a block already */
    int block, block_end;           /* the lines of the last one, from ... to */
    int end;                        /* its } */
    int column;                     /* where its values stand, 0: nowhere yet */
    nk_bool is_short;               /* a block without {}: scrollbar like other */
    struct nk_sheet_line open;      /* the line of the last block */
};

/* "program space.axis_x" has the parts "program space" and "axis_x". */
NK_INTERN nk_bool
nk_sheet_split(const char *name, struct nk_sheet_place *place)
{
    const char *at = name;
    place->count = 0;
    for (;;) {
        struct nk_style_word *part;
        if (place->count == NK_SHEET_DEPTH) return nk_false;
        part = &place->parts[place->count++];
        part->text = at;
        while (*at && *at != '.') ++at;
        part->len = (int)(at - part->text);
        if (!part->len) return nk_false;
        if (!*at++) return nk_true;
    }
}
NK_INTERN nk_bool
nk_sheet_opens(const struct nk_sheet_line *line, struct nk_style_word part)
{
    const char *at = part.text, *end = at + part.len;
    struct nk_style_word word = nk_style_next_word(&at, end), rest;
    if (!nk_sheet_same_word(line->name, word)) return nk_false;
    rest = nk_style_next_word(&at, end);
    return nk_sheet_is_own(word) ? nk_sheet_same_word(line->value, rest) : !rest.len;
}
NK_INTERN nk_bool
nk_sheet_is_like(struct nk_style_word part)
{
    return nk_style_word_is(part, "like");
}
/* Goes through the text. A block that is there twice counts as one. */
NK_INTERN void
nk_sheet_search(const char *text, nk_size len, struct nk_sheet_place *place)
{
    struct nk_sheet_reader reader;
    struct nk_sheet_line line, opened[NK_SHEET_DEPTH];
    int columns[NK_SHEET_DEPTH];
    int depth = 0, inside = 0;
    const int blocks = place->count - 1;
    place->found = place->is_short = nk_false;
    place->inside = place->block = place->block_end = place->column = 0;
    place->end = (int)len;
    nk_sheet_read(&reader, text, len);
    while (nk_sheet_next_line(&reader, &line)) {
        if (line.type == NK_SHEET_CLOSE) {
            if (depth && inside == depth && inside >= place->inside && !place->found) {
                place->inside = inside;
                place->open = opened[inside];
                place->block = (int)(opened[inside].begin - text);
                place->block_end = (int)(line.end - text);
                place->end = (int)(line.begin - text);
                place->column = columns[inside];
                place->is_short = nk_false;
            }
            if (inside == depth && inside) --inside;
            if (depth) --depth;
        } else if (line.type == NK_SHEET_OPEN || line.type == NK_SHEET_LIKE) {
            const nk_bool mine = inside == depth && inside < blocks &&
                nk_sheet_opens(&line, place->parts[inside]);
            if (mine && inside + 1 == blocks && line.like.len &&
                nk_sheet_is_like(place->parts[blocks])) {
                place->found = nk_true;
                place->line = line;
            }
            if (line.type == NK_SHEET_LIKE) {
                if (!mine || place->inside > inside) continue;
                place->inside = inside + 1;
                place->is_short = nk_true;
                place->open = line;
                place->block = (int)(line.begin - text);
                place->end = place->block_end = (int)(line.end - text);
                continue;
            }
            ++depth;
            if (mine && depth < NK_SHEET_DEPTH) {
                opened[++inside] = line;
                columns[inside] = 0;
            }
        } else if (line.type == NK_SHEET_VALUE && inside == depth) {
            if (inside && line.value.len) columns[inside] = (int)(line.value.text - line.begin);
            if (inside != blocks || place->found ||
                !nk_sheet_same_word(line.name, place->parts[blocks])) continue;
            place->found = nk_true;
            place->line = line;
            place->inside = inside;
            if (!inside) continue;
            place->open = opened[inside];
        }
    }
}
NK_API nk_bool
nk_style_sheet_get(const char *text, nk_size len, const char *name,
    const char **value, int *value_len)
{
    struct nk_sheet_place place;
    struct nk_style_word word;
    if (!text || !name || !nk_sheet_split(name, &place)) return nk_false;
    nk_sheet_search(text, len, &place);
    if (!place.found) return nk_false;
    word = nk_sheet_is_like(place.parts[place.count - 1]) ? place.line.like : place.line.value;
    if (value) *value = word.text;
    if (value_len) *value_len = word.len;
    return nk_true;
}

NK_API nk_bool
nk_style_sheet_name(const char *text, nk_size len, const char *block, int index,
    char name[NK_STYLE_NAME_SIZE])
{
    struct nk_sheet_place place;
    struct nk_sheet_reader reader;
    struct nk_sheet_line line;
    int depth = 0;
    if (!text || !block || !name) return nk_false;
    if (*block) {
        if (!nk_sheet_split(block, &place) || place.count == NK_SHEET_DEPTH) return nk_false;
        place.parts[place.count++] = nk_sheet_text_word("");
        nk_sheet_search(text, len, &place);
        if (place.inside + 1 != place.count || place.is_short) return nk_false;
        nk_sheet_read(&reader, place.open.end, (nk_size)(text + place.end - place.open.end));
    } else nk_sheet_read(&reader, text, len);
    while (nk_sheet_next_line(&reader, &line)) {
        const nk_bool opens = line.type == NK_SHEET_OPEN || line.type == NK_SHEET_LIKE;
        struct nk_text_writer out;
        if (!depth && (*block ? line.type == NK_SHEET_VALUE : opens) && !index--) {
            nk_write_begin(&out, name, NK_STYLE_NAME_SIZE);
            nk_sheet_write_word(&out, line.name);
            if (opens && nk_sheet_is_own(line.name)) {
                nk_write_char(&out, ' ');
                nk_sheet_write_word(&out, line.value);
            }
            return nk_write_end(&out) < NK_STYLE_NAME_SIZE;
        }
        if (line.type == NK_SHEET_OPEN) ++depth;
        else if (line.type == NK_SHEET_CLOSE) --depth;
    }
    return nk_false;
}

/* ---------------------------------------------------------------- writing */

/* Puts "new_text" in the place of "len" characters. */
NK_INTERN nk_bool
nk_sheet_replace(struct nk_str *text, int pos, int len, const char *new_text)
{
    const int more = nk_strlen(new_text);
    if (more && !nk_str_insert_at_char(text, pos, new_text, more)) return nk_false;
    nk_str_delete_chars(text, pos + more, len);
    return nk_true;
}
/* A text of any length that grows at one place of the sheet. */
struct nk_sheet_insert {struct nk_str *text; int pos; nk_bool failed;};

NK_INTERN void
nk_sheet_put(struct nk_sheet_insert *out, const char *text, int len)
{
    if (out->failed || !len) return;
    if (nk_str_insert_at_char(out->text, out->pos, text, len)) out->pos += len;
    else out->failed = nk_true;
}
NK_INTERN void
nk_sheet_put_blanks(struct nk_sheet_insert *out, int count)
{
    while (count-- > 0) nk_sheet_put(out, " ", 1);
}
/* The line, with blocks around it that are not there yet. */
NK_INTERN void
nk_sheet_put_line(struct nk_sheet_insert *out, const struct nk_sheet_place *place,
    const char *value)
{
    const int blocks = place->count - 1;
    const struct nk_style_word name = place->parts[blocks];
    const nk_bool like = nk_sheet_is_like(name);
    int i, column;
    for (i = place->inside; i < blocks; ++i) {
        nk_sheet_put_blanks(out, i * NK_SHEET_INDENT);
        nk_sheet_put(out, place->parts[i].text, place->parts[i].len);
        if (like && i + 1 == blocks) {
            nk_sheet_put(out, " like ", 6);
            nk_sheet_put(out, value, nk_strlen(value));
            nk_sheet_put(out, "\n", 1);
        } else nk_sheet_put(out, " {\n", 3);
    }
    if (!like) {
        nk_sheet_put_blanks(out, blocks * NK_SHEET_INDENT);
        nk_sheet_put(out, name.text, name.len);
        column = blocks * NK_SHEET_INDENT + name.len;
        nk_sheet_put_blanks(out, place->inside == blocks && place->column > column ?
            place->column - column : 2);
        nk_sheet_put(out, value, nk_strlen(value));
        nk_sheet_put(out, "\n", 1);
    }
    for (i = blocks - (like ? 2 : 1); i >= place->inside; --i) {
        nk_sheet_put_blanks(out, i * NK_SHEET_INDENT);
        nk_sheet_put(out, "}\n", 2);
    }
}
/* "base" stands behind "style", and the colors behind both. */
NK_INTERN int
nk_sheet_find_top(const char *text, nk_size len)
{
    struct nk_sheet_reader reader;
    struct nk_sheet_line line;
    int depth = 0, end = 0;
    nk_sheet_read(&reader, text, len);
    while (nk_sheet_next_line(&reader, &line)) {
        if (line.type == NK_SHEET_OPEN) ++depth;
        else if (line.type == NK_SHEET_CLOSE) --depth;
        else if (!depth && line.type == NK_SHEET_VALUE) end = (int)(line.end - text);
    }
    return end;
}
NK_INTERN nk_bool
nk_sheet_add_line(struct nk_str *text, struct nk_sheet_place *place, const char *value)
{
    struct nk_sheet_insert out;
    const char *sheet = nk_str_get_const(text);
    const int len = nk_str_len_char(text);
    const int blocks = place->count - 1;
    const nk_bool like = nk_sheet_is_like(place->parts[blocks]);
    out.text = text;
    out.failed = nk_false;
    out.pos = place->end;
    if (like && blocks && place->inside == blocks) {
        /* the block is there, its first line gets longer */
        const struct nk_style_word word = place->open.name;
        out.pos = (int)(word.text + word.len - sheet);
        nk_sheet_put(&out, " like ", 6);
        nk_sheet_put(&out, value, nk_strlen(value));
        return !out.failed;
    }
    if (place->inside && place->is_short) { /* a block without {} gets them */
        const struct nk_style_word word = place->open.like;
        const int indent = (place->inside - 1) * NK_SHEET_INDENT;
        const int name_end = (int)(word.text + word.len - sheet);
        const nk_bool cut_off = sheet[place->end - 1] != '\n';
        out.pos = name_end; /* the text may move with the first letter */
        nk_sheet_put(&out, " {", 2);
        out.pos += place->end - name_end;
        if (cut_off) nk_sheet_put(&out, "\n", 1);
        nk_sheet_put_line(&out, place, value);
        nk_sheet_put_blanks(&out, indent);
        nk_sheet_put(&out, "}\n", 2);
        return !out.failed;
    }
    if (!place->inside) {
        const nk_bool early = !blocks || nk_style_word_is(place->parts[0], "colors");
        out.pos = early && sheet ? nk_sheet_find_top(sheet, (nk_size)len) : len;
        if (out.pos) {
            const nk_bool cut_off = sheet[out.pos - 1] != '\n';
            if (cut_off) nk_sheet_put(&out, "\n", 1);
            if (blocks) nk_sheet_put(&out, "\n", 1);
        }
    }
    nk_sheet_put_line(&out, place, value);
    return !out.failed;
}
/* Whether nothing but blanks is left between the lines of a block. */
NK_INTERN nk_bool
nk_sheet_is_bare(const char *text, const struct nk_sheet_place *place)
{
    const char *at = place->open.end;
    if (place->open.has_comment || place->open.like.len) return nk_false;
    for (; at < text + place->end; ++at) if (!nk_is_blank(*at)) return nk_false;
    return nk_true;
}
NK_INTERN void
nk_sheet_remove_line(struct nk_str *text, struct nk_sheet_place *place)
{
    const char *sheet = nk_str_get_const(text);
    const int begin = (int)(place->line.begin - sheet);
    int blocks;
    if (nk_sheet_is_like(place->parts[place->count - 1])) {
        const char *from = place->line.name.text + place->line.name.len;
        const char *to = place->line.like.text + place->line.like.len;
        if (place->line.type == NK_SHEET_OPEN)
            nk_str_delete_chars(text, (int)(from - sheet), (int)(to - from));
        else nk_str_delete_chars(text, begin, (int)(place->line.end - place->line.begin));
    } else nk_str_delete_chars(text, begin, (int)(place->line.end - place->line.begin));

    for (blocks = place->count - 1; blocks > 0; --blocks) { /* empty ones go as well */
        int from;
        place->parts[blocks] = nk_sheet_text_word(""); /* finds the block alone */
        place->count = blocks + 1;
        sheet = nk_str_get_const(text);
        if (!sheet) return;
        nk_sheet_search(sheet, (nk_size)nk_str_len_char(text), place);
        if (place->inside != blocks || place->is_short || !nk_sheet_is_bare(sheet, place))
            return;
        from = place->block;
        if (from > 1 && sheet[from - 1] == '\n' && sheet[from - 2] == '\n') --from;
        nk_str_delete_chars(text, from, place->block_end - from);
    }
}
NK_API nk_bool
nk_style_sheet_set(struct nk_str *text, const char *name, const char *value)
{
    struct nk_sheet_place place;
    const char *sheet;
    struct nk_style_word old;
    NK_ASSERT(text);
    if (!text || !name || !nk_sheet_split(name, &place)) return nk_false;
    if (value) { /* a second line would become a statement of its own */
        const char *at;
        for (at = value; *at; ++at) if (*at == '\n' || *at == '{' || *at == '}') return nk_false;
        if (!*value) return nk_false;
    }
    sheet = nk_str_get_const(text);
    nk_sheet_search(sheet ? sheet : "", (nk_size)nk_str_len_char(text), &place);
    if (!place.found) return !value || nk_sheet_add_line(text, &place, value);
    if (!value) {
        nk_sheet_remove_line(text, &place);
        return nk_true;
    }
    old = nk_sheet_is_like(place.parts[place.count - 1]) ? place.line.like : place.line.value;
    return nk_sheet_replace(text, (int)(old.text - sheet), old.len, value);
}
