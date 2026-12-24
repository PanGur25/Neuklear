#include "../../../../neuklear.h"
#include "../../../../neuklear_internal.h"
#include "../neuklear_sheet.h"

/* ===============================================================
 *
 *                          LINES INTO MEMBERS
 *
 * Reads one layer: which line gives which member its value.
 * ===============================================================*/
enum nk_sheet_level_type {
    NK_SHEET_LEVEL_TOP, NK_SHEET_LEVEL_PART, NK_SHEET_LEVEL_COLORS,
    NK_SHEET_LEVEL_OWN, NK_SHEET_LEVEL_UNKNOWN
};
struct nk_sheet_level {
    enum nk_sheet_level_type type;
    struct nk_sheet_block block;    /* of a part */
    struct nk_style_word owner;     /* of the values of a program */
    int line;
};

NK_LIB nk_bool
nk_sheet_fail(struct nk_sheet *sheet, int line, const char *message,
    struct nk_style_word word)
{
    nk_sheet_say(sheet->report, line, message, word.text, word.len);
    return nk_false;
}
/* An unknown name is no error: the sheet may be made for a newer version. */
NK_INTERN void
nk_sheet_note(struct nk_sheet *sheet, struct nk_style_report *note, int layer, int line,
    const char *message, struct nk_style_word word)
{
    if (!note || note->line) return;
    nk_sheet_say(note, line, message, word.text, word.len);
    NK_MEMCPY(note->file, sheet->layers[layer].name, sizeof(note->file));
}
/* The smaller the stronger: "scrollbar_vertical" with all that is in it before
 * "scrollbars", a part inside of a part before the outer one, a single part before
 * a group, a value before "like", one member before several. */
NK_INTERN int
nk_sheet_rank(const struct nk_sheet_block *block, nk_bool like, int size)
{
    return block->tops << 24 | (NK_STYLE_NAME_SIZE - nk_strlen(block->at[0])) << 13 | block->count << 8 |
        (like ? 128 : 0) | (size + 1);
}
NK_INTERN nk_bool
nk_sheet_choose(struct nk_sheet *sheet, int member, const struct nk_sheet_choice *choice)
{
    struct nk_sheet_choice *old = &sheet->members[member];
    if (old->rank && (old->layer < choice->layer || old->rank < choice->rank)) return nk_true;
    if (old->rank == choice->rank && old->layer == choice->layer && old->line != choice->line)
        return nk_false;
    *old = *choice;
    return nk_true;
}
/* Whether the value can be one of this type. Colors are checked by name. */
NK_INTERN nk_bool
nk_sheet_check_value(struct nk_sheet *sheet, enum nk_style_value_type type,
    struct nk_style_word text, int line)
{
    const char *at = text.text, *end = text.text + text.len;
    struct nk_style_word word = nk_sheet_next_value(&at, end);
    const char *name;
    float number;
    int i;
    switch (type) {
    case NK_STYLE_VALUE_COLOR:
    case NK_STYLE_VALUE_ITEM:
        if (!nk_sheet_check_color(sheet, word, line)) return nk_false;
        break;
    case NK_STYLE_VALUE_NUMBER:
    case NK_STYLE_VALUE_FACTOR:
    case NK_STYLE_VALUE_PAIR:
        if (!nk_style_read_number(word, &number))
            return nk_sheet_fail(sheet, line, "this is no number:", word);
        word = nk_sheet_next_value(&at, end);
        if (!word.len) return nk_true;
        if (type != NK_STYLE_VALUE_PAIR)
            return nk_sheet_fail(sheet, line, "only one number belongs here, not", text);
        if (!nk_style_read_number(word, &number))
            return nk_sheet_fail(sheet, line, "this is no number:", word);
        break;
    default:
        for (i = 0; (name = nk_style_choice_name(type, i)) != 0; ++i)
            if (nk_style_word_is(word, name)) break;
        if (!name) return nk_sheet_fail(sheet, line, "this value does not exist here:", word);
        break;
    }
    word = nk_sheet_next_value(&at, end);
    return !word.len || nk_sheet_fail(sheet, line, "this is too much:", word);
}
/* "border 1 line": the number is for the widths, the color for the colors. */
NK_INTERN nk_bool
nk_sheet_read_border(struct nk_sheet *sheet, const struct nk_sheet_block *block,
    const struct nk_style_name *name, const struct nk_sheet_line *line,
    struct nk_sheet_choice *choice)
{
    const char *at = line->value.text, *end = at + line->value.len;
    struct nk_style_value value;
    int part, member, i;
    int had[2];
    had[0] = had[1] = 0;
    for (part = 0; part < 3; ++part) {
        float number;
        int is_color, fits = 0;
        choice->value = nk_sheet_next_value(&at, end);
        if (!choice->value.len) return nk_true;
        is_color = !nk_style_read_number(choice->value, &number);
        if (had[is_color]++)
            return nk_sheet_fail(sheet, line->number, "a border has one width and one color, not",
                line->value);
        if (is_color && !nk_sheet_check_color(sheet, choice->value, line->number))
            return nk_false;
        for (i = 0; (member = nk_sheet_member(block, name, i, 0, &value)) >= 0; ++i) {
            if ((value.type == NK_STYLE_VALUE_NUMBER) == is_color) continue;
            fits = 1;
            if (!nk_sheet_choose(sheet, member, choice))
                return nk_sheet_fail(sheet, line->number, "this is written twice:", line->name);
        }
        if (!fits) return nk_sheet_fail(sheet, line->number,
            "this border has only a color, not a width:", choice->value);
    }
    return nk_true;
}
NK_INTERN nk_bool
nk_sheet_read_value(struct nk_sheet *sheet, const struct nk_sheet_block *block,
    const struct nk_style_name *name, const struct nk_sheet_line *line, int layer)
{
    struct nk_sheet_choice choice;
    struct nk_style_value value;
    int i, member;
    choice.value = line->value;
    choice.like = -1;
    choice.line = line->number;
    choice.layer = layer;
    choice.rank = nk_sheet_rank(block, nk_false,
        nk_sheet_count_members(block, name) / block->count);
    if (nk_style_word_is(line->name, "border"))
        return nk_sheet_read_border(sheet, block, name, line, &choice);
    for (i = 0; (member = nk_sheet_member(block, name, i, 0, &value)) >= 0; ++i) {
        if (!i && !nk_sheet_check_value(sheet, value.type, line->value, line->number))
            return nk_false;
        if (!nk_sheet_choose(sheet, member, &choice))
            return nk_sheet_fail(sheet, line->number, "this is written twice:", line->name);
    }
    return nk_true;
}
/* All members of the block come from the first part of the other one. */
NK_INTERN nk_bool
nk_sheet_read_like(struct nk_sheet *sheet, const struct nk_sheet_block *block,
    const struct nk_sheet_block *other, const struct nk_sheet_choice *like)
{
    const struct nk_style_name *name;
    struct nk_style_value value;
    int i, member;
    for (name = block->names; name->name; ++name) {
        const int size = nk_sheet_count_members(other, name) / other->count;
        if (name->part) {
            struct nk_sheet_block inside, other_inside;
            nk_sheet_enter(block, name, &inside);
            nk_sheet_enter(other, name, &other_inside);
            if (inside.count > block->count) continue; /* each part comes on its own */
            if (!nk_sheet_read_like(sheet, &inside, &other_inside, like)) return nk_false;
            continue;
        }
        for (i = 0; (member = nk_sheet_member(block, name, i, 0, &value)) >= 0; ++i) {
            struct nk_sheet_choice choice = *like;
            choice.like = nk_sheet_member(other, name, i % size, 0, &value);
            if (!nk_sheet_choose(sheet, member, &choice)) return nk_false;
        }
    }
    return nk_true;
}
NK_INTERN nk_bool
nk_sheet_read_part(struct nk_sheet *sheet, const struct nk_sheet_block *block,
    const struct nk_sheet_line *line, int layer)
{
    struct nk_sheet_block other;
    struct nk_sheet_choice choice;
    if (!line->like.len) return nk_true;
    if (!nk_sheet_find_path(line->like, &other, 0))
        return nk_sheet_fail(sheet, line->number, "there is no part", line->like);
    if (other.names != block->names)
        return nk_sheet_fail(sheet, line->number, "this is of another kind than its block:",
            line->like);
    nk_zero_struct(choice);
    choice.line = line->number;
    choice.layer = layer;
    choice.rank = nk_sheet_rank(block, nk_true, 0);
    return nk_sheet_read_like(sheet, block, &other, &choice) ||
        nk_sheet_fail(sheet, line->number, "this is written twice:", line->name);
}
NK_INTERN nk_bool
nk_sheet_add_color(struct nk_sheet *sheet, const struct nk_sheet_line *line, int layer)
{
    struct nk_sheet_color *old = nk_sheet_named_color(sheet, line->name), *color;
    if (nk_style_word_is(line->name, "transparent") || nk_sheet_is_path(line->name) ||
        line->name.text[0] == '#')
        return nk_sheet_fail(sheet, line->number, "a color cannot have this name:", line->name);
    if (old && old->layer == layer)
        return nk_sheet_fail(sheet, line->number, "this is written twice:", line->name);
    if (old) return nk_true; /* the upper layer has its own */
    if (sheet->color_count == NK_SHEET_COLORS)
        return nk_sheet_fail(sheet, line->number, "there are too many colors with", line->name);
    color = &sheet->colors[sheet->color_count++];
    color->name = line->name;
    color->value = line->value;
    color->line = line->number;
    color->layer = layer;
    return nk_true;
}
/* A value of a program is stored ready for use: names of colors are lost later. */
NK_INTERN nk_bool
nk_sheet_read_own_line(struct nk_sheet *sheet, struct nk_context *ctx,
    struct nk_style *style, struct nk_style_word owner, const struct nk_sheet_line *line)
{
    const struct nk_style_own_value *own = nk_style_find_own(ctx, owner, line->name);
    struct nk_style_word value = line->value;
    struct nk_text_writer out;
    struct nk_color color;
    char ready[16];
    if (own && !nk_sheet_check_value(sheet, own->type, value, line->number)) return nk_false;
    if ((!own || own->type == NK_STYLE_VALUE_COLOR) &&
        nk_sheet_find_color(sheet, style, value, 0, &color)) {
        nk_write_begin(&out, ready, sizeof(ready));
        nk_style_write_color(&out, color);
        nk_write_end(&out);
        value = nk_sheet_text_word(ready + 1); /* without the blank */
    } else if (own && own->type == NK_STYLE_VALUE_COLOR)
        return nk_sheet_fail(sheet, line->number, "this color goes round in a ring:", value);
    nk_style_add_own(ctx, owner, line->name, value);
    return nk_true;
}
/* "style" and "base" stand outside of all blocks, everything else in one. */
NK_INTERN nk_bool
nk_sheet_read_top(struct nk_sheet *sheet, const struct nk_sheet_line *line,
    int *statements)
{
    const int first = !*statements;
    ++*statements;
    if (nk_style_word_is(line->name, "style")) return nk_true;
    if (first) return nk_sheet_fail(sheet, line->number,
        "a sheet begins with: style \"Name\", not with", line->name);
    if (nk_style_word_is(line->name, "base")) return nk_true;
    return nk_sheet_fail(sheet, line->number, "this belongs into a block:", line->name);
}
NK_INTERN nk_bool
nk_sheet_open(struct nk_sheet *sheet, const struct nk_sheet_level *owner,
    const struct nk_sheet_line *line, int layer, enum nk_sheet_run run,
    struct nk_style_report *note, struct nk_sheet_level *level)
{
    const struct nk_style_name *name;
    level->line = line->number;
    level->type = NK_SHEET_LEVEL_UNKNOWN;
    if (owner->type == NK_SHEET_LEVEL_UNKNOWN) return nk_true;
    if (owner->type == NK_SHEET_LEVEL_TOP && nk_sheet_is_own(line->name)) {
        level->type = NK_SHEET_LEVEL_OWN;
        level->owner = line->value;
        return nk_true;
    }
    if (owner->type == NK_SHEET_LEVEL_TOP && nk_style_word_is(line->name, "colors")) {
        level->type = NK_SHEET_LEVEL_COLORS;
        return nk_true;
    }
    if (owner->type == NK_SHEET_LEVEL_TOP || owner->type == NK_SHEET_LEVEL_PART) {
        struct nk_sheet_block top;
        const struct nk_sheet_block *block = &owner->block;
        if (owner->type == NK_SHEET_LEVEL_TOP) {
            nk_sheet_top(&top);
            block = &top;
        }
        name = nk_sheet_find(block, line->name);
        if (name && name->part) {
            level->type = NK_SHEET_LEVEL_PART;
            nk_sheet_enter(block, name, &level->block);
            return run != NK_SHEET_RUN_MEMBERS ||
                nk_sheet_read_part(sheet, &level->block, line, layer);
        }
        if (name) return nk_sheet_fail(sheet, line->number, "this is a value, not a block:",
            line->name);
    }
    nk_sheet_note(sheet, note, layer, line->number, "nobody knows the part", line->name);
    return nk_true;
}
NK_LIB nk_bool
nk_sheet_read_layer(struct nk_sheet *sheet, int layer, enum nk_sheet_run run,
    struct nk_context *ctx, struct nk_style *style, struct nk_style_report *note)
{
    struct nk_sheet_level levels[NK_SHEET_DEPTH];
    struct nk_sheet_reader reader;
    struct nk_sheet_line line;
    int depth = 0, statements = 0;
    levels[0].type = NK_SHEET_LEVEL_TOP;
    nk_sheet_read(&reader, sheet->layers[layer].text, sheet->layers[layer].len);
    while (nk_sheet_next_line(&reader, &line)) {
        struct nk_sheet_level *level = &levels[depth];
        const struct nk_style_name *name;
        if (line.wrong) return nk_sheet_fail(sheet, line.number, line.wrong, line.name);
        if (line.type == NK_SHEET_EMPTY) continue;
        if (line.type == NK_SHEET_CLOSE) {
            if (!depth--) {
                nk_sheet_say(sheet->report, line.number, "this } closes nothing", 0, 0);
                return nk_false;
            }
            continue;
        }
        if (!depth && !statements && !nk_sheet_read_top(sheet, &line, &statements))
            return nk_false;
        if (line.type != NK_SHEET_VALUE) {
            if (depth + 1 == NK_SHEET_DEPTH)
                return nk_sheet_fail(sheet, line.number, "too many blocks inside of each other:",
                    line.name);
            if (!nk_sheet_open(sheet, level, &line, layer, run, note, &levels[depth + 1]))
                return nk_false;
            if (line.type == NK_SHEET_OPEN) ++depth;
            continue;
        }
        switch (level->type) {
        case NK_SHEET_LEVEL_TOP:
            if (!nk_sheet_read_top(sheet, &line, &statements)) return nk_false;
            break;
        case NK_SHEET_LEVEL_COLORS:
            if (run == NK_SHEET_RUN_COLORS && !nk_sheet_add_color(sheet, &line, layer))
                return nk_false;
            break;
        case NK_SHEET_LEVEL_OWN:
            if (run == NK_SHEET_RUN_OWN &&
                !nk_sheet_read_own_line(sheet, ctx, style, level->owner, &line)) return nk_false;
            break;
        case NK_SHEET_LEVEL_PART:
            if (run != NK_SHEET_RUN_MEMBERS) break;
            name = nk_sheet_find(&level->block, line.name);
            if (name && name->part)
                return nk_sheet_fail(sheet, line.number, "this is a block and needs a {:", line.name);
            if (!name) nk_sheet_note(sheet, note, layer, line.number, "nobody knows the name",
                line.name);
            else if (!nk_sheet_read_value(sheet, &level->block, name, &line, layer))
                return nk_false;
            break;
        case NK_SHEET_LEVEL_UNKNOWN:
        default: break;
        }
    }
    if (depth) {
        nk_sheet_say(sheet->report, levels[depth].line, "the } of this block is missing", 0, 0);
        return nk_false;
    }
    if (statements) return nk_true;
    nk_sheet_say(sheet->report, 1, "a sheet begins with: style \"Name\"", 0, 0);
    return nk_false;
}
