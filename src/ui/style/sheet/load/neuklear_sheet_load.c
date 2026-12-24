#include "../../../../neuklear.h"
#include "../../../../neuklear_internal.h"
#include "../neuklear_sheet.h"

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
