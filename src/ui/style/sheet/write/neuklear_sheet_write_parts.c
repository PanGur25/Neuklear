#include "../../../../neuklear.h"
#include "../../../../neuklear_internal.h"
#include "../neuklear_sheet.h"

/* ===============================================================
 *
 *                          PARTS OF THE STYLE
 *
 * Writes a part as a block, or says which other part it is "like".
 * ===============================================================*/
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
NK_LIB void
nk_sheet_begin_try(struct nk_sheet_writer *w, struct nk_sheet_state *before)
{
    before->now = w->now;
    NK_MEMCPY(before->written, w->written, sizeof(w->written));
    before->out = w->out;
    before->seen_count = w->seen_count;
    w->out = 0;
}
NK_LIB void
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
NK_LIB int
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
