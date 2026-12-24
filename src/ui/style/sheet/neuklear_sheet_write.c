#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"

/* ===============================================================
 *
 *                          WRITING A STYLE SHEET
 *
 * Makes a short sheet out of a whole style. "now" is the look that the lines
 * written so far give, "wanted" is the one to reach; a line is only written for
 * what still differs.
 * ===============================================================*/
#define NK_SHEET_NAMED 64       /* new names of colors */
#define NK_SHEET_OFTEN 4        /* a color in so many places gets a name */
#define NK_SHEET_SEEN 64        /* parts that others can be like */
#define NK_SHEET_TEXT 64
#define NK_SHEET_LIKE_GAIN 3    /* lines that "like" has to save */

struct nk_sheet_named {char name[NK_STYLE_NAME_SIZE]; struct nk_color color;};
struct nk_sheet_seen {const struct nk_style_name *names; char at[NK_STYLE_NAME_SIZE], path[NK_STYLE_NAME_SIZE];};
struct nk_sheet_writer {
    struct nk_text_writer *out;     /* 0: only count the lines */
    struct nk_style *wanted;
    struct nk_style now;
    struct nk_sheet base;
    struct nk_style base_style;
    struct nk_sheet_named named[NK_SHEET_NAMED];
    int named_count;
    struct nk_sheet_seen seen[NK_SHEET_SEEN];
    int seen_count;
    int liked[NK_SHEET_MEMBERS];        /* members that are like others in the base */
    int liked_count;
    nk_byte written[NK_SHEET_MEMBERS];  /* has a line in this sheet */
    nk_byte forced[NK_SHEET_MEMBERS];   /* needs one, see nk_sheet_settle() */
};
struct nk_sheet_text {char text[NK_SHEET_TEXT];};

/* ------------------------------------------------------------------ values */

NK_INTERN nk_bool
nk_sheet_same_color(struct nk_color a, struct nk_color b)
{
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}
/* The name of a color, or #rrggbb. */
NK_INTERN void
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
NK_INTERN nk_bool
nk_sheet_is_image(const struct nk_style_value *value)
{
    return value->type == NK_STYLE_VALUE_ITEM && !nk_style_value_color(value);
}
/* Whether both would be written the same: numbers are rounded there. */
NK_INTERN nk_bool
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
NK_INTERN void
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

NK_INTERN void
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
NK_INTERN int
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

/* ------------------------------------------------------------------- parts */

NK_INTERN int nk_sheet_write_parts(struct nk_sheet_writer *w, const struct nk_sheet_block *block, const char *path, int depth);

/* What "like" would do. */
NK_INTERN void
nk_sheet_become_like(struct nk_sheet_writer *w, const struct nk_sheet_block *block,
    const struct nk_sheet_block *other)
{
    const struct nk_style_name *name;
    struct nk_style_value to, from;
    int i, member;
    for (name = block->names; name->name; ++name) {
        const int words = nk_sheet_count_members(other, name) / other->count;
        if (name->part) {
            struct nk_sheet_block inside, other_inside;
            nk_sheet_enter(block, name, &inside);
            nk_sheet_enter(other, name, &other_inside);
            if (inside.count == block->count)
                nk_sheet_become_like(w, &inside, &other_inside);
            continue;
        }
        for (i = 0; (member = nk_sheet_member(block, name, i, &w->now, &to)) >= 0; ++i) {
            nk_sheet_member(other, name, i % words, w->wanted, &from);
            nk_sheet_change(w, member, &to, &from);
        }
    }
}
/* How many members of the block are other than those of the part it could be like. */
NK_INTERN int
nk_sheet_count_unlike(struct nk_sheet_writer *w, const struct nk_sheet_block *block,
    const struct nk_sheet_block *other)
{
    const struct nk_style_name *name;
    struct nk_style_value value, from;
    int i, count = 0;
    for (name = block->names; name->name; ++name) {
        if (name->part) {
            struct nk_sheet_block inside, other_inside;
            nk_sheet_enter(block, name, &inside);
            nk_sheet_enter(other, name, &other_inside);
            if (inside.count == block->count)
                count += nk_sheet_count_unlike(w, &inside, &other_inside);
            continue;
        }
        if (nk_sheet_count_members(other, name) != 1) continue; /* a group */
        nk_sheet_member(other, name, 0, w->wanted, &from);
        for (i = 0; nk_sheet_member(block, name, i, w->wanted, &value) >= 0; ++i)
            count += !nk_sheet_same_value(w, &from, &value);
    }
    return count;
}
/* The base may have a part that is like the one written now: the other way round
 * they would go in a ring. */
NK_INTERN nk_bool
nk_sheet_is_free(struct nk_sheet_writer *w, const struct nk_sheet_block *block)
{
    const struct nk_style_name *name;
    struct nk_style_value value;
    int i, member;
    for (name = block->names; name->name; ++name) {
        if (name->part) {
            struct nk_sheet_block inside;
            nk_sheet_enter(block, name, &inside);
            if (!nk_sheet_is_free(w, &inside)) return nk_false;
            continue;
        }
        for (i = 0; (member = nk_sheet_member(block, name, i, 0, &value)) >= 0; ++i)
            if (w->base.members[member].rank && w->base.members[member].like >= 0)
                return nk_false;
    }
    return nk_true;
}
NK_INTERN void
nk_sheet_make_block(const struct nk_sheet_seen *seen, struct nk_sheet_block *block)
{
    block->names = seen->names;
    block->count = block->tops = 1;
    NK_MEMCPY(block->at[0], seen->at, sizeof(seen->at));
}
/* To try something out and take it back. */
struct nk_sheet_state {
    struct nk_style now;
    nk_byte written[NK_SHEET_MEMBERS];
    struct nk_text_writer *out;
    int seen_count;
};
NK_INTERN void
nk_sheet_begin_try(struct nk_sheet_writer *w, struct nk_sheet_state *before)
{
    before->now = w->now;
    NK_MEMCPY(before->written, w->written, sizeof(w->written));
    before->out = w->out;
    before->seen_count = w->seen_count;
    w->out = 0;
}
NK_INTERN void
nk_sheet_end_try(struct nk_sheet_writer *w, const struct nk_sheet_state *before)
{
    w->now = before->now;
    NK_MEMCPY(w->written, before->written, sizeof(w->written));
    w->out = before->out;
    w->seen_count = before->seen_count;
}
/* Counts the lines without writing or changing anything. */
NK_INTERN int
nk_sheet_count_lines(struct nk_sheet_writer *w, const struct nk_sheet_block *block,
    const struct nk_sheet_block *like, const char *path)
{
    struct nk_sheet_state before;
    int count;
    nk_sheet_begin_try(w, &before);
    if (like) nk_sheet_become_like(w, block, like);
    count = nk_sheet_write_parts(w, block, path, 0);
    nk_sheet_end_try(w, &before);
    return count;
}
NK_INTERN int
nk_sheet_write_part(struct nk_sheet_writer *w, const struct nk_sheet_block *owner,
    const struct nk_style_name *part, const char *owner_path, int depth)
{
    struct nk_sheet_block block, other;
    char path[NK_STYLE_NAME_SIZE];
    int i, n = 0, like = -1, count, direct, fewest = 0;
    nk_sheet_enter(owner, part, &block);
    for (i = 0; owner_path[i]; ++i) path[n++] = owner_path[i];
    if (n) path[n++] = '.';
    for (i = 0; part->name[i]; ++i) path[n++] = part->name[i];
    path[n] = 0;

    count = direct = nk_sheet_count_lines(w, &block, 0, path);
    for (i = 0; i < w->seen_count && direct > NK_SHEET_LIKE_GAIN; ++i) {
        int unlike;
        if (w->seen[i].names != block.names) continue;
        nk_sheet_make_block(&w->seen[i], &other);
        unlike = nk_sheet_count_unlike(w, &block, &other);
        if (like >= 0 && unlike >= fewest) continue;
        fewest = unlike;
        like = i;
    }
    if (like >= 0) {
        nk_sheet_make_block(&w->seen[like], &other);
        count = nk_sheet_count_lines(w, &block, &other, path);
        if (count + NK_SHEET_LIKE_GAIN > direct) {
            count = direct;
            like = -1;
        }
    }
    if (direct) {
        if (w->out) {
            if (!depth) nk_write_char(w->out, '\n');
            nk_sheet_write_blanks(w->out, depth * 4);
            nk_write_text(w->out, part->name);
            if (like >= 0) {
                nk_write_text(w->out, " like ");
                nk_write_text(w->out, w->seen[like].path);
            }
            nk_write_text(w->out, count ? " {\n" : "\n");
        }
        if (like >= 0) {
            nk_sheet_make_block(&w->seen[like], &other);
            nk_sheet_become_like(w, &block, &other);
        }
        nk_sheet_write_parts(w, &block, path, depth + 1);
        if (w->out && count) {
            nk_sheet_write_blanks(w->out, depth * 4);
            nk_write_text(w->out, "}\n");
        }
        count += count ? 2 : 1;
    }
    if (block.count == 1 && w->seen_count < NK_SHEET_SEEN && nk_sheet_is_free(w, &block)) {
        struct nk_sheet_seen *seen = &w->seen[w->seen_count++];
        seen->names = block.names;
        NK_MEMCPY(seen->at, block.at[0], sizeof(seen->at));
        NK_MEMCPY(seen->path, path, sizeof(path));
    }
    return count;
}
/* Everything in a block. Returns the number of lines. */
NK_INTERN int
nk_sheet_write_parts(struct nk_sheet_writer *w, const struct nk_sheet_block *block,
    const char *path, int depth)
{
    const struct nk_style_name *name;
    int count = 0, column = 0;
    if (w->out && depth) { /* the values stand below each other */
        struct nk_sheet_state before;
        nk_sheet_begin_try(w, &before);
        for (name = block->names; name->name; ++name)
            if (!name->part && nk_sheet_write_value(w, block, name, 0, 0))
                column = NK_MAX(column, nk_strlen(name->name) + 2);
        nk_sheet_end_try(w, &before);
    }
    for (name = block->names; name->name; ++name)
        if (!name->part) count += nk_sheet_write_value(w, block, name, depth, column);
    for (name = block->names; name->name; ++name)
        if (name->part) count += nk_sheet_write_part(w, block, name, path, depth);
    return count;
}

/* ------------------------------------------------------------------ colors */

/* Counts how often the members ask for a color and returns the most frequent one.
 * "common" is one of the classic colors, or -1 for all that still differs and has
 * no name. */
NK_INTERN int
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
NK_INTERN void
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
NK_INTERN void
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
NK_INTERN void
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

/* ------------------------------------------------------------ whole sheets */

NK_INTERN void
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
NK_INTERN nk_bool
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
NK_INTERN void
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
NK_INTERN void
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
NK_INTERN void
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
