#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"

/* ===============================================================
 *
 *                          READING A STYLE SHEET
 *
 * A sheet and its bases lie on top of each other as layers, the sheet itself is
 * layer 0. The lines only say where a member gets its value from: the first layer
 * that says anything about it wins, and in it the most exact name. The values
 * are worked out afterwards, so the order of lines does not matter and a new
 * "accent" in a sheet also changes what its base has painted with it.
 * ===============================================================*/
#define NK_SHEET_STEPS 64 /* more names behind one another are a ring */

/* ------------------------------------------------------------------ colors */

NK_INTERN struct nk_sheet_color*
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
NK_INTERN nk_bool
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
NK_INTERN nk_bool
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
NK_INTERN int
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

/* ------------------------------------------------------------------ blocks */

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
/* What is read in one run over the text. */
enum nk_sheet_run {NK_SHEET_RUN_COLORS, NK_SHEET_RUN_MEMBERS, NK_SHEET_RUN_OWN};

NK_INTERN nk_bool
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
NK_INTERN nk_bool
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

/* ------------------------------------------------------------------- bases */

NK_LIB nk_bool
nk_sheet_find_base(const char *text, nk_size len, struct nk_sheet_line *line)
{
    struct nk_sheet_reader reader;
    int depth = 0;
    nk_sheet_read(&reader, text, len);
    while (nk_sheet_next_line(&reader, line)) {
        if (line->type == NK_SHEET_OPEN) ++depth;
        else if (line->type == NK_SHEET_CLOSE) --depth;
        else if (!depth && line->type == NK_SHEET_VALUE &&
            nk_style_word_is(line->name, "base")) return nk_true;
    }
    return nk_false;
}
/* Puts the base of the last layer below it. Everything ends at the classic look
 * or at a text of nk_style_save(). */
NK_INTERN nk_bool
nk_sheet_add_bases(struct nk_sheet *sheet, const struct nk_style_bases *bases)
{
    for (;;) {
        struct nk_sheet_layer *layer = &sheet->layers[sheet->layer_count - 1];
        struct nk_sheet_line line;
        const char *at;
        int i, skipped;
        NK_MEMCPY(sheet->report->file, layer->name, sizeof(layer->name));
        if (!nk_sheet_find_base(layer->text, layer->len, &line) ||
            nk_style_word_is(line.value, "classic")) return nk_true;
        if (sheet->layer_count == NK_SHEET_LAYERS)
            return nk_sheet_fail(sheet, line.number, "too many bases, or they go round in a ring:",
                line.value);
        ++layer;
        layer->text = 0;
        layer->len = 0;
        for (i = 0; i < line.value.len && i + 1 < (int)sizeof(layer->name); ++i)
            layer->name[i] = line.value.text[i];
        layer->name[i] = 0;
        if (bases && bases->find)
            layer->text = bases->find(bases->userdata, layer->name, &layer->len);
        if (!layer->text)
            return nk_sheet_fail(sheet, line.number, "there is no style", line.value);
        at = layer->text;
        if (nk_style_is_old(&at, layer->text + layer->len, &skipped)) {
            NK_MEMCPY(sheet->report->file, layer->name, sizeof(layer->name));
            return nk_style_read_old(&sheet->start, layer->text, layer->text + layer->len,
                sheet->report);
        }
        sheet->layer_count++;
    }
}

/* ------------------------------------------------------------------ values */

NK_INTERN nk_bool
nk_sheet_run(struct nk_sheet *sheet, enum nk_sheet_run run, struct nk_context *ctx,
    struct nk_style *style, struct nk_style_report *note)
{
    int i;
    for (i = 0; i < sheet->layer_count; ++i) {
        NK_MEMCPY(sheet->report->file, sheet->layers[i].name, sizeof(sheet->layers[i].name));
        if (!nk_sheet_read_layer(sheet, i, run, ctx, style, note)) return nk_false;
    }
    return nk_true;
}
NK_INTERN nk_bool
nk_sheet_ring(struct nk_sheet *sheet, int layer, int line, struct nk_style_word word)
{
    NK_MEMCPY(sheet->report->file, sheet->layers[layer].name, sizeof(sheet->layers[layer].name));
    return nk_sheet_fail(sheet, line, "this goes round in a ring:", word);
}
/* The table of the classic look, with the colors that the sheet has renewed. */
NK_INTERN nk_bool
nk_sheet_make_start(struct nk_sheet *sheet, nk_bool on_old_text)
{
    struct nk_color table[NK_COLOR_COUNT];
    nk_bool changed = nk_false;
    int i;
    for (i = 0; i < sheet->color_count; ++i) {
        const struct nk_sheet_color *color = &sheet->colors[i];
        if (!nk_sheet_check_color(sheet, color->value, color->line)) {
            NK_MEMCPY(sheet->report->file, sheet->layers[color->layer].name,
                sizeof(sheet->layers[color->layer].name));
            return nk_false;
        }
    }
    NK_MEMCPY(table, sheet->table, sizeof(table));
    for (i = 0; i < NK_COLOR_COUNT; ++i) {
        const struct nk_sheet_color *color = nk_sheet_named_color(sheet,
            nk_sheet_text_word(nk_style_color_name((enum nk_style_colors)i)));
        if (!color) continue;
        changed = nk_true;
        if (!nk_sheet_find_color(sheet, 0, color->value, 0, &table[i]))
            return nk_sheet_ring(sheet, color->layer, color->line, color->name);
    }
    NK_MEMCPY(sheet->table, table, sizeof(table));
    /* a text of nk_style_save() below has colors of its own */
    if (changed && !on_old_text) nk_style_fill(&sheet->start, table);
    sheet->has_start = nk_true;
    return nk_true;
}
NK_INTERN nk_bool
nk_sheet_make_style(struct nk_sheet *sheet, struct nk_style *style)
{
    struct nk_style_value value, from;
    int i;
    for (i = 0; i < sheet->color_count; ++i) {
        struct nk_color color;
        if (!nk_sheet_find_color(sheet, 0, sheet->colors[i].value, 0, &color))
            return nk_sheet_ring(sheet, sheet->colors[i].layer, sheet->colors[i].line,
                sheet->colors[i].name);
    }
    for (i = 0; nk_style_get_value(style, i, &value); ++i) {
        const struct nk_sheet_choice *own = &sheet->members[i], *choice;
        const char *at;
        int depth = 0, member;
        if (!own->rank) continue;
        member = nk_sheet_follow(sheet, i, &depth);
        if (member < 0)
            return nk_sheet_ring(sheet, own->layer, own->line, nk_sheet_text_word("like"));
        choice = &sheet->members[member];
        if (!choice->rank) { /* the way ends below the sheet */
            nk_style_get_value(&sheet->start, member, &from);
            switch (value.type) {
            case NK_STYLE_VALUE_COLOR:
                *(struct nk_color*)value.data = *(struct nk_color*)from.data; break;
            case NK_STYLE_VALUE_ITEM:
                *(struct nk_style_item*)value.data = *(struct nk_style_item*)from.data; break;
            case NK_STYLE_VALUE_NUMBER:
            case NK_STYLE_VALUE_FACTOR:
                *(float*)value.data = *(float*)from.data; break;
            case NK_STYLE_VALUE_PAIR:
                *(struct nk_vec2*)value.data = *(struct nk_vec2*)from.data; break;
            default: nk_style_set_choice(&value, nk_style_get_choice(&from)); break;
            }
            continue;
        }
        if (value.type == NK_STYLE_VALUE_COLOR || value.type == NK_STYLE_VALUE_ITEM) {
            struct nk_color color;
            if (!nk_sheet_find_color(sheet, 0, choice->value, depth, &color))
                return nk_sheet_ring(sheet, choice->layer, choice->line, choice->value);
            if (value.type == NK_STYLE_VALUE_COLOR) *(struct nk_color*)value.data = color;
            else *(struct nk_style_item*)value.data = nk_style_item_color(color);
            continue;
        }
        at = choice->value.text;
        if (value.type == NK_STYLE_VALUE_PAIR) {
            nk_style_read_own(sheet, 0, value.type, choice->value, value.data);
        } else nk_style_read_value(&value, &at, at + choice->value.len);
    }
    return nk_true;
}
/* A text of nk_style_save(): lines that Neuklear does not know are of programs. */
NK_INTERN void
nk_style_load_old_own(struct nk_context *ctx, const char *at, const char *end)
{
    struct nk_style_value value;
    while (at < end) {
        const char *line_end = at;
        struct nk_style_word word, name, rest;
        int i, dot = -1;
        while (line_end < end && *line_end != '\n') ++line_end;
        word = nk_style_next_word(&at, line_end);
        for (i = 0; i < word.len; ++i) if (word.text[i] == '.') dot = i;
        if (dot > 0 && word.text[0] != '#' &&
            nk_style_find_member(0, word.text, word.len, &value) < 0) {
            rest = nk_style_next_word(&at, line_end);
            while (at < line_end) { /* all words up to the last one */
                const struct nk_style_word next = nk_style_next_word(&at, line_end);
                if (next.len) rest.len = (int)(next.text + next.len - rest.text);
            }
            name.text = word.text + dot + 1;
            name.len = word.len - dot - 1;
            word.len = dot;
            if (rest.len && name.len) nk_style_add_own(ctx, word, name, rest);
        }
        at = line_end < end ? line_end + 1 : end;
    }
}
/* Fills the style, which keeps its font and cursors. With a context the values of
 * programs are read as well. */
NK_LIB nk_bool
nk_sheet_load_all(struct nk_sheet *sheet, struct nk_context *ctx, struct nk_style *style,
    const char *text, nk_size len, const struct nk_style_bases *bases,
    struct nk_style_report *report)
{
    struct nk_style_report own, note;
    const struct nk_sheet_layer *old; /* a text of nk_style_save() below all layers */
    int count;
    if (!report) report = &own;
    nk_zero_struct(*report);
    nk_zero_struct(note);
    nk_zero(sheet, sizeof(*sheet));
    sheet->report = report;
    sheet->layers[0].text = text;
    sheet->layers[0].len = len;
    sheet->layer_count = 1;
    for (count = 0; count < NK_COLOR_COUNT; ++count)
        sheet->table[count] = nk_style_table_color((enum nk_style_colors)count);
    nk_style_fill(&sheet->start, 0);
    if (!nk_sheet_add_bases(sheet, bases)) return nk_false;
    old = &sheet->layers[sheet->layer_count];
    if (!nk_sheet_run(sheet, NK_SHEET_RUN_COLORS, 0, 0, 0) ||
        !nk_sheet_make_start(sheet, old->text != 0) ||
        !nk_sheet_run(sheet, NK_SHEET_RUN_MEMBERS, 0, 0, &note)) return nk_false;
    *style = sheet->start;
    if (!nk_sheet_make_style(sheet, style)) return nk_false;
    if (ctx && !nk_sheet_run(sheet, NK_SHEET_RUN_OWN, ctx, style, 0)) return nk_false;
    if (ctx && old->text) nk_style_load_old_own(ctx, old->text, old->text + old->len);
    *report = note;
    return nk_true;
}
NK_LIB nk_bool
nk_sheet_load(struct nk_sheet *sheet, struct nk_style *style, const char *text,
    nk_size len, const struct nk_style_bases *bases, struct nk_style_report *report)
{
    return nk_sheet_load_all(sheet, 0, style, text, len, bases, report);
}
NK_API nk_bool
nk_style_load_sheet(struct nk_context *ctx, const char *text, nk_size len,
    const struct nk_style_bases *bases, struct nk_style_report *report)
{
    struct nk_style style;
    struct nk_str before;
    const char *at = text;
    int skipped;
    nk_bool ok;
    NK_ASSERT(ctx);
    if (report) nk_zero_struct(*report);
    if (!ctx || !text) return nk_false;
    if (len >= 3 && (nk_byte)text[0] == 0xEF && (nk_byte)text[1] == 0xBB &&
        (nk_byte)text[2] == 0xBF) { /* some editors put a mark there */
        text += 3;
        len -= 3;
        at = text;
    }
    before = ctx->own.text; /* comes back when something is wrong */
    if (ctx->own.has_memory) nk_str_init(&ctx->own.text, &before.buffer.pool, NK_STYLE_OWN_MEMORY);
    if (nk_style_is_old(&at, text + len, &skipped)) {
        nk_style_fill(&style, 0);
        ok = nk_style_read_old(&style, text, text + len, report);
        if (ok) nk_style_load_old_own(ctx, at, text + len);
    } else {
        struct nk_sheet sheet;
        ok = nk_sheet_load_all(&sheet, ctx, &style, text, len, bases, report);
    }
    if (ctx->own.has_memory) {
        nk_str_free(ok ? &before : &ctx->own.text);
        if (!ok) ctx->own.text = before;
    }
    if (ok) nk_style_take_look(&ctx->style, &style);
    return ok;
}
NK_API int
nk_style_sheet_colors(const char *text, nk_size len, const struct nk_style_bases *bases,
    struct nk_style_named_color *colors, int max)
{
    struct nk_sheet sheet;
    struct nk_style style;
    int i, k, count = 0;
    if (!text || !nk_sheet_load(&sheet, &style, text, len, bases, 0)) return 0;
    for (i = 0; i < sheet.color_count; ++i) {
        const struct nk_sheet_color *known = &sheet.colors[i];
        if (known->name.len >= NK_STYLE_NAME_SIZE) continue;
        if (count++ >= max) continue;
        for (k = 0; k < known->name.len; ++k) colors[count - 1].name[k] = known->name.text[k];
        colors[count - 1].name[k] = 0;
        colors[count - 1].layer = known->layer;
        nk_sheet_find_color(&sheet, 0, known->name, 0, &colors[count - 1].color);
    }
    for (i = 0; i < NK_COLOR_COUNT; ++i) {
        const char *name = nk_style_color_name((enum nk_style_colors)i);
        if (nk_sheet_named_color(&sheet, nk_sheet_text_word(name))) continue;
        if (count++ >= max) continue;
        for (k = 0; name[k]; ++k) colors[count - 1].name[k] = name[k];
        colors[count - 1].name[k] = 0;
        colors[count - 1].layer = -1;
        colors[count - 1].color = sheet.table[i];
    }
    return count;
}
