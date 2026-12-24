#include "../../../neuklear.h"
#include "../../../neuklear_internal.h"
#include "neuklear_sheet.h"

/* ===============================================================
 *
 *                          LINES OF A STYLE SHEET
 *
 * ===============================================================*/
NK_LIB struct nk_style_word
nk_sheet_text_word(const char *text)
{
    struct nk_style_word word;
    word.text = text;
    word.len = text ? nk_strlen(text) : 0;
    return word;
}
NK_LIB nk_bool
nk_sheet_same_word(struct nk_style_word a, struct nk_style_word b)
{
    int i;
    if (a.len != b.len) return nk_false;
    for (i = 0; i < a.len; ++i) if (a.text[i] != b.text[i]) return nk_false;
    return nk_true;
}
/* The first thing that is said stays. */
NK_LIB void
nk_sheet_say(struct nk_style_report *report, int line, const char *message,
    const char *word, int len)
{
    struct nk_text_writer out;
    int i;
    if (!report || report->line) return;
    report->line = line;
    nk_write_begin(&out, report->message, sizeof(report->message));
    nk_write_text(&out, message);
    if (word) {
        /* long words are cut off, the message has to fit */
        const int room = (int)sizeof(report->message) - (int)out.len - 8;
        nk_write_text(&out, " \"");
        for (i = 0; i < len && i < room; ++i) nk_write_char(&out, word[i]);
        nk_write_text(&out, i < len ? "...\"" : "\"");
    }
    nk_write_end(&out);
}
NK_LIB void
nk_sheet_read(struct nk_sheet_reader *reader, const char *text, nk_size len)
{
    reader->at = text;
    reader->end = text + len;
    reader->number = 0;
}
/* The blanks at both ends do not count. */
NK_INTERN struct nk_style_word
nk_sheet_trim(const char *at, const char *end)
{
    struct nk_style_word word;
    while (at < end && nk_is_blank(*at)) ++at;
    while (end > at && nk_is_blank(end[-1])) --end;
    word.text = at;
    word.len = (int)(end - at);
    return word;
}
/* A comment begins with two slashes behind a blank, but not between quotes. */
NK_INTERN const char*
nk_sheet_find_comment(const char *at, const char *end)
{
    const char *start = at;
    nk_bool quoted = nk_false;
    for (; at + 1 < end; ++at) {
        if (*at == '"') quoted = !quoted;
        else if (!quoted && at[0] == '/' && at[1] == '/' &&
            (at == start || nk_is_blank(at[-1]))) return at;
    }
    return end;
}
/* "program" and "module" stand in front of a name of their own. */
NK_LIB nk_bool
nk_sheet_is_own(struct nk_style_word word)
{
    return nk_style_word_is(word, "program") || nk_style_word_is(word, "module");
}
NK_LIB nk_bool
nk_sheet_next_line(struct nk_sheet_reader *reader, struct nk_sheet_line *line)
{
    struct nk_style_word all, word;
    const char *at, *end;
    if (reader->at >= reader->end) return nk_false;
    nk_zero_struct(*line);
    line->begin = reader->at;
    while (reader->at < reader->end && *reader->at != '\n') reader->at++;
    end = nk_sheet_find_comment(line->begin, reader->at);
    line->has_comment = end < reader->at;
    if (reader->at < reader->end) reader->at++;
    line->end = reader->at;
    line->number = ++reader->number;

    all = nk_sheet_trim(line->begin, end);
    if (!all.len) return nk_true;
    if (nk_style_word_is(all, "}")) {
        line->type = NK_SHEET_CLOSE;
        return nk_true;
    }
    at = all.text;
    end = at + all.len;
    if (end[-1] == '}') line->wrong = "a } needs a line of its own";
    line->type = NK_SHEET_VALUE;
    if (end[-1] == '{') {
        line->type = NK_SHEET_OPEN;
        all = nk_sheet_trim(at, end - 1);
        end = at + all.len;
    }
    line->name = nk_style_next_word(&at, end);
    line->value = nk_sheet_trim(at, end);
    if (!line->name.len) line->wrong = "a block needs a name";
    if (nk_sheet_is_own(line->name) && line->type == NK_SHEET_OPEN) {
        if (!line->value.len) line->wrong = "whose values are these? The name is missing";
        return nk_true;
    }
    word = nk_style_next_word(&at, end);
    if (nk_style_word_is(word, "like")) {
        line->like = nk_style_next_word(&at, end);
        if (!line->like.len || nk_style_next_word(&at, end).len)
            line->wrong = "one name belongs behind like";
        if (line->type == NK_SHEET_VALUE) line->type = NK_SHEET_LIKE;
    } else if (line->type == NK_SHEET_OPEN) {
        if (word.len) line->wrong = "only like can stand between a name and {";
    } else if (!word.len && !line->wrong) line->wrong = "the value is missing behind";
    return nk_true;
}
/* The next part of a value: a word, or a function with all that is in it. */
NK_LIB struct nk_style_word
nk_sheet_next_value(const char **at, const char *end)
{
    struct nk_style_word word;
    int inside = 0;
    while (*at < end && nk_is_blank(**at)) (*at)++;
    word.text = *at;
    while (*at < end && (inside > 0 || !nk_is_blank(**at))) {
        if (**at == '(') ++inside;
        if (**at == ')') --inside;
        (*at)++;
    }
    word.len = (int)(*at - word.text);
    return word;
}
/* "lighter(panel, 5%)" or just "panel" */
NK_API nk_bool
nk_style_read_tint(const char *text, int len, struct nk_style_tint *tint)
{
    static const char *const names[] = {"", "lighter", "darker", "alpha"};
    struct nk_style_word word, name;
    int open = 0, comma, how;
    word.text = text;
    word.len = len;
    tint->how = NK_STYLE_TINT_NONE;
    tint->percent = 0;
    tint->color = text;
    tint->color_len = len;
    while (open < len && text[open] != '(') ++open;
    if (open == len) return len > 0;
    name = word;
    name.len = open;
    for (how = 1; how < (int)NK_LEN(names); ++how)
        if (nk_style_word_is(name, names[how])) break;
    if (how == (int)NK_LEN(names) || text[len - 1] != ')') return nk_false;
    for (comma = open; comma < len && text[comma] != ','; ) ++comma;
    if (comma == len) return nk_false;
    word = nk_sheet_trim(text + comma + 1, text + len - 1);
    if (word.len < 2 || word.text[word.len - 1] != '%') return nk_false;
    word.len--;
    if (!nk_style_read_number(word, &tint->percent) ||
        tint->percent < 0 || tint->percent > 100) return nk_false;
    word = nk_sheet_trim(text + open + 1, text + comma);
    for (open = 0; open < word.len; ++open) /* one inside of another is too much */
        if (word.text[open] == '(' || nk_is_blank(word.text[open])) return nk_false;
    tint->how = (enum nk_style_tint_type)how;
    tint->color = word.text;
    tint->color_len = word.len;
    return word.len > 0;
}
NK_API struct nk_color
nk_style_tint_color(const struct nk_style_tint *tint, struct nk_color color)
{
    const float share = tint->percent / 100;
    const float to = tint->how == NK_STYLE_TINT_LIGHTER ? 255.0f : 0.0f;
    if (tint->how == NK_STYLE_TINT_NONE) return color;
    if (tint->how == NK_STYLE_TINT_ALPHA) {
        color.a = (nk_byte)(255 * share + 0.5f);
        return color;
    }
    color.r = (nk_byte)(color.r + (to - color.r) * share + 0.5f);
    color.g = (nk_byte)(color.g + (to - color.g) * share + 0.5f);
    color.b = (nk_byte)(color.b + (to - color.b) * share + 0.5f);
    return color;
}
NK_LIB void
nk_sheet_write_word(struct nk_text_writer *out, struct nk_style_word word)
{
    int i;
    for (i = 0; i < word.len; ++i) nk_write_char(out, word.text[i]);
}
