#include "../../neuklear.h"
#include "../../neuklear_internal.h"
#include "sheet/neuklear_sheet.h"

/* ===============================================================
 *
 *                          STYLE AS TEXT
 *
 * ===============================================================*/
/* Numbers have up to four digits behind the point. They are written and read
 * here, not by the C library: that one uses a comma in some languages. */
#define NK_STYLE_NUMBER_SCALE 10000
#define NK_STYLE_MAX_NUMBER 100000

/* ----------------------------------------------------------------- writing */

NK_LIB void
nk_style_write_number(struct nk_text_writer *out, float value)
{
    char digits[NK_MAX_NUMBER_BUFFER];
    const float limit = (float)NK_STYLE_MAX_NUMBER;
    long whole, part, step;
    double size;
    if (!(value > -limit)) value = -limit; /* also catches NaN */
    if (value > limit) value = limit;
    size = value < 0 ? -(double)value : (double)value;
    whole = (long)size;
    part = (long)((size - (double)whole) * NK_STYLE_NUMBER_SCALE + 0.5);
    if (part >= NK_STYLE_NUMBER_SCALE) {
        part -= NK_STYLE_NUMBER_SCALE;
        whole++;
    }
    nk_write_char(out, ' ');
    if (value < 0 && (whole || part)) nk_write_char(out, '-');
    if (whole) nk_write_text(out, nk_itoa(digits, whole));
    else nk_write_char(out, '0');
    if (!part) return;
    nk_write_char(out, '.');
    for (step = NK_STYLE_NUMBER_SCALE / 10; part; step /= 10) {
        nk_write_char(out, (char)('0' + part / step));
        part %= step;
    }
}
NK_LIB void
nk_style_write_color(struct nk_text_writer *out, struct nk_color color)
{
    NK_STORAGE const char digits[] = "0123456789abcdef";
    nk_byte parts[4];
    int i;
    parts[0] = color.r; parts[1] = color.g; parts[2] = color.b; parts[3] = color.a;
    nk_write_text(out, " #");
    for (i = 0; i < (color.a == 255 ? 3 : 4); ++i) {
        nk_write_char(out, digits[parts[i] >> 4]);
        nk_write_char(out, digits[parts[i] & 15]);
    }
}
/* The part of a name in front of the last point. */
NK_INTERN int
nk_style_owner_length(const char *name)
{
    int i, len = 0;
    for (i = 0; name[i]; ++i) if (name[i] == '.') len = i;
    return len;
}
NK_INTERN nk_bool
nk_style_same_start(const char *a, const char *b, int len)
{
    int i;
    for (i = 0; i < len; ++i) if (a[i] != b[i]) return nk_false;
    return nk_true;
}
NK_API nk_size
nk_style_save(const struct nk_style *style, char *text, nk_size size)
{
    /* the members are only read, but nk_style_value can also change them */
    struct nk_style *members = (struct nk_style*)style;
    struct nk_text_writer out;
    struct nk_style_value value;
    char before[NK_STYLE_NAME_SIZE];
    int i, before_len = -1;
    NK_ASSERT(style);
    if (!style) return 0;
    before[0] = 0;

    nk_write_begin(&out, text, size);
    nk_write_text(&out, "neuklear-style 1\n");
    for (i = 0; nk_style_get_value(members, i, &value); ++i) {
        const struct nk_color *color = nk_style_value_color(&value);
        const char *choice = nk_style_choice_name(value.type, nk_style_get_choice(&value));
        const int len = nk_style_owner_length(value.name);
        if (!color && !choice && value.type != NK_STYLE_VALUE_NUMBER &&
            value.type != NK_STYLE_VALUE_FACTOR && value.type != NK_STYLE_VALUE_PAIR) continue; /* such as an image */
        if (len != before_len || !nk_style_same_start(before, value.name, len)) {
            nk_write_char(&out, '\n');
            NK_MEMCPY(before, value.name, (nk_size)len);
            before_len = len;
        }
        nk_write_text(&out, value.name);
        if (color) nk_style_write_color(&out, *color);
        else if (choice) {
            nk_write_char(&out, ' ');
            nk_write_text(&out, choice);
        } else if (value.type != NK_STYLE_VALUE_PAIR)
            nk_style_write_number(&out, *(const float*)value.data);
        else {
            const struct nk_vec2 *pair = (const struct nk_vec2*)value.data;
            nk_style_write_number(&out, pair->x);
            nk_style_write_number(&out, pair->y);
        }
        nk_write_char(&out, '\n');
    }
    return nk_write_end(&out);
}

/* ----------------------------------------------------------------- reading */

/* Takes the next word out of a line, an empty one at its end. */
NK_LIB struct nk_style_word
nk_style_next_word(const char **at, const char *end)
{
    struct nk_style_word word;
    while (*at < end && nk_is_blank(**at)) (*at)++;
    word.text = *at;
    while (*at < end && !nk_is_blank(**at)) (*at)++;
    word.len = (int)(*at - word.text);
    return word;
}
NK_LIB nk_bool
nk_style_word_is(struct nk_style_word word, const char *text)
{
    int i;
    for (i = 0; i < word.len; ++i) if (!text[i] || text[i] != word.text[i]) return nk_false;
    return !text[i];
}
NK_LIB nk_bool
nk_style_read_number(struct nk_style_word word, float *value)
{
    double number = 0, unit = 1;
    int i = word.len && word.text[0] == '-', digits = 0;
    const nk_bool minus = i != 0;
    nk_bool behind_point = nk_false;
    for (; i < word.len; ++i) {
        const char c = word.text[i];
        if (c == '.' && !behind_point) {
            behind_point = nk_true;
            continue;
        }
        if (c < '0' || c > '9') return nk_false;
        digits++;
        if (behind_point) {
            unit /= 10;
            number += (c - '0') * unit;
        } else number = number * 10 + (c - '0');
        if (number > NK_STYLE_MAX_NUMBER) return nk_false;
    }
    *value = (float)(minus ? -number : number);
    return digits > 0;
}
NK_LIB nk_bool
nk_style_read_color(struct nk_style_word word, struct nk_color *color)
{
    nk_byte parts[4];
    int i;
    if ((word.len != 7 && word.len != 9) || word.text[0] != '#') return nk_false;
    parts[3] = 255;
    for (i = 1; i < word.len; ++i) {
        const char c = word.text[i];
        nk_byte *part = &parts[(i - 1) / 2];
        int digit;
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
        else return nk_false;
        *part = (nk_byte)((i & 1) ? digit * 16 : *part + digit);
    }
    *color = nk_rgba(parts[0], parts[1], parts[2], parts[3]);
    return nk_true;
}
NK_LIB nk_bool
nk_style_read_value(const struct nk_style_value *value, const char **at, const char *end)
{
    const struct nk_style_word word = nk_style_next_word(at, end);
    const char *name;
    int i;
    switch (value->type) {
    case NK_STYLE_VALUE_COLOR:
        return nk_style_read_color(word, (struct nk_color*)value->data);
    case NK_STYLE_VALUE_ITEM: {
        struct nk_color color;
        if (!nk_style_read_color(word, &color)) return nk_false;
        *(struct nk_style_item*)value->data = nk_style_item_color(color);
        return nk_true;}
    case NK_STYLE_VALUE_NUMBER:
    case NK_STYLE_VALUE_FACTOR:
        return nk_style_read_number(word, (float*)value->data);
    case NK_STYLE_VALUE_PAIR: {
        struct nk_vec2 *pair = (struct nk_vec2*)value->data;
        return nk_style_read_number(word, &pair->x) &&
            nk_style_read_number(nk_style_next_word(at, end), &pair->y);}
    case NK_STYLE_VALUE_NONE:
        return nk_false;
    case NK_STYLE_VALUE_INT:
    case NK_STYLE_VALUE_BOOL:
    case NK_STYLE_VALUE_SYMBOL:
    case NK_STYLE_VALUE_TEXT_ALIGN:
    case NK_STYLE_VALUE_UNDERLINE:
    case NK_STYLE_VALUE_HEADER_ALIGN:
    case NK_STYLE_VALUE_TOOLTIP_POS:
    default: break;
    }
    for (i = 0; (name = nk_style_choice_name(value->type, i)) != 0; ++i) {
        if (!nk_style_word_is(word, name)) continue;
        nk_style_set_choice(value, i);
        return nk_true;
    }
    return nk_false;
}
/* Every line behind the first one. Returns the number of the damaged one, 0 if
 * there is none. */
NK_INTERN int
nk_style_read_members(struct nk_style *style, const char *at, const char *end)
{
    int line = 0;
    while (at < end) {
        const char *line_end = at;
        struct nk_style_word word;
        struct nk_style_value value;
        ++line;
        while (line_end < end && *line_end != '\n') ++line_end;
        word = nk_style_next_word(&at, line_end);
        if (word.len && word.text[0] != '#' &&
            nk_style_find_value(style, word.text, word.len, &value) &&
            (!nk_style_read_value(&value, &at, line_end) ||
            nk_style_next_word(&at, line_end).len)) return line;
        at = line_end < end ? line_end + 1 : end;
    }
    return 0;
}
/* Moves behind the first line of a text of nk_style_save(). */
NK_LIB nk_bool
nk_style_is_old(const char **at, const char *end, int *line)
{
    const char *start = *at;
    *line = 0;
    if (!nk_style_word_is(nk_style_next_word(at, end), "neuklear-style") ||
        !nk_style_word_is(nk_style_next_word(at, end), "1")) {
        *at = start;
        return nk_false;
    }
    for (; start < *at; ++start) *line += *start == '\n';
    return nk_true;
}
/* Fills the style, which should have the default look before. */
NK_LIB nk_bool
nk_style_read_old(struct nk_style *style, const char *at, const char *end,
    struct nk_style_report *report)
{
    int skipped, damaged;
    if (!nk_style_is_old(&at, end, &skipped)) return nk_false;
    damaged = nk_style_read_members(style, at, end);
    if (!damaged) return nk_true;
    nk_sheet_say(report, damaged + skipped, "the value does not fit", 0, 0);
    return nk_false;
}
NK_API nk_bool
nk_style_load(struct nk_context *ctx, const char *text, nk_size len)
{
    return nk_style_load_sheet(ctx, text, len, 0, 0);
}
