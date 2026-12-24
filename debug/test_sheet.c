/*
 * Tests of the style sheets: the ready-made ones look like the texts they come
 * from, errors tell their line and leave the style alone, and changing a line does
 * not touch the others.
 *
 *     cl debug\test_sheet.c
 *     cc debug/test_sheet.c -lm
 *
 * Run it from the root of the project. With the names of an old text and a base it
 * prints that text as a sheet: test_sheet old.txt renaissance
 */
#ifdef _MSC_VER
  #define _CRT_SECURE_NO_WARNINGS
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include "../neuklear.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

#define TEXT_SIZE (64 * 1024)
static struct nk_context ctx, other;
static struct nk_user_font font;
static char text[TEXT_SIZE], again[TEXT_SIZE];
static struct nk_style_report report;

/* ------------------------------------------------------------------ helpers */

static char *read_file(const char *path, nk_size *len)
{
    FILE *file = fopen(path, "rb");
    char *all;
    *len = 0;
    if (!file) return 0;
    all = (char*)malloc(TEXT_SIZE);
    *len = fread(all, 1, TEXT_SIZE - 1, file);
    all[*len] = 0;
    fclose(file);
    return all;
}
/* The bases of the tests; the ready-made style comes from its file. */
static char *renaissance;
static nk_size renaissance_len;
static const char *find_base(nk_handle handle, const char *name, nk_size *len)
{
    static const char *const known[][2] = {
        {"red", "style \"Red\"\ncolors {\n  accent #ff0000\n}\nbutton {\n  hover accent\n"
            "  rounding 9\n}\nprogram tool {\n  frame accent\n  axis #010203\n}\n"},
        {"self", "style \"Self\"\nbase self\n"},
        {"a", "style \"A\"\nbase b\n"},
        {"b", "style \"B\"\nbase a\n"},
        {"bad", "style \"Bad\"\n\nbutton {\n  hover nothing\n}\n"},
        {"old", "neuklear-style 1\nbutton.rounding 7\ntool.axis #040506\n"}
    };
    int i;
    NK_UNUSED(handle);
    if (!strcmp(name, "renaissance")) {
        *len = renaissance_len;
        return renaissance;
    }
    for (i = 0; i < (int)NK_LEN(known); ++i) {
        if (strcmp(name, known[i][0])) continue;
        *len = strlen(known[i][1]);
        return known[i][1];
    }
    return 0;
}
static struct nk_style_bases bases;

static nk_bool load(struct nk_context *c, const char *sheet)
{
    return nk_style_load_sheet(c, sheet, strlen(sheet), &bases, &report);
}
static nk_bool same_value(const struct nk_style_value *a, const struct nk_style_value *b)
{
    const struct nk_color *color = nk_style_value_color(a), *found = nk_style_value_color(b);
    if (color || found) return color && found && !memcmp(color, found, sizeof(*color));
    if (a->type == NK_STYLE_VALUE_PAIR) return !memcmp(a->data, b->data, sizeof(struct nk_vec2));
    if (a->type == NK_STYLE_VALUE_NUMBER || a->type == NK_STYLE_VALUE_FACTOR)
        return *(float*)a->data == *(float*)b->data;
    return nk_style_get_choice(a) == nk_style_get_choice(b);
}
/* The number of members that differ. */
static int differences(struct nk_style *a, struct nk_style *b)
{
    struct nk_style_value x, y;
    int i, count = 0;
    for (i = 0; nk_style_get_value(a, i, &x); ++i) {
        nk_style_get_value(b, i, &y);
        if (same_value(&x, &y)) continue;
        if (++count < 6) printf("  %s differs\n", x.name);
    }
    return count;
}
static nk_bool is_color(struct nk_color color, int r, int g, int b, int a)
{
    return color.r == r && color.g == g && color.b == b && color.a == a;
}
static int lines(const char *s)
{
    int count = 0;
    for (; *s; ++s) count += *s == '\n';
    return count;
}

/* ------------------------------------------------------- the ready-made ones */

static void test_ready_made(void)
{
    static const char *const names[] = {"classic", "renaissance"};
    int i;
    for (i = 0; i < 2; ++i) {
        char path[128];
        nk_size old_len, len, size;
        char *old, *sheet;
        sprintf(path, "debug/data/%s.txt", names[i]);
        old = read_file(path, &old_len);
        sprintf(path, "resource/styles/%s.nks", names[i]);
        sheet = read_file(path, &len);
        CHECK(old && sheet);
        if (!old || !sheet) continue;
        CHECK(nk_style_load(&other, old, old_len));
        CHECK(nk_style_load_sheet(&ctx, sheet, len, 0, &report));
        CHECK(!report.line);
        CHECK(!differences(&ctx.style, &other.style));
        printf("  %s: %d lines, %d bytes; as a sheet %d lines, %d bytes\n", names[i],
            lines(old), (int)old_len, lines(sheet), (int)len);
        CHECK(len * 3 < old_len);

        /* the way of the library to make one */
        size = nk_style_convert(old, old_len, names[i], 0, 0, text, sizeof(text));
        CHECK(size && size < sizeof(text) && size * 3 < old_len);
        nk_style_default(&ctx);
        CHECK(load(&ctx, text) && !report.line);
        CHECK(!differences(&ctx.style, &other.style));
        CHECK(nk_style_convert(old, old_len, names[i], 0, 0, 0, 0) == size);
        if (!i) {
            CHECK(nk_style_classic_sheet(again, sizeof(again)) == len);
            CHECK(!strcmp(again, sheet));
            nk_style_default(&other);
            CHECK(!differences(&ctx.style, &other.style));
        }
        free(old);
        free(sheet);
    }
}

/* ------------------------------------------------------------------ meaning */

static void test_meaning(void)
{
    const struct nk_style *s = &ctx.style;
    CHECK(load(&ctx,
        "// a comment above\nstyle \"Test\"\nbase classic\n"
        "colors {\n  line lighter(panel, 50%) // behind a value\n  panel #204060\n}\n"
        "button {\n  hover #010203\n  background panel\n  border 3 line\n  padding 5\n}\n"
        "menu_button like button {\n  rounding 1\n  padding 2 4\n}\n"
        "scrollbars {\n  handle {\n    background alpha(#ffffff, 50%)\n  }\n}\n"
        "scrollbar_vertical {\n  handle {\n    hover darker(#ffffff, 50%)\n  }\n}\n"
        "window {\n  background button.hover\n  header {\n    align right\n  }\n}\n"));
    CHECK(!report.line);
    /* the order of the lines does not matter, the exact name wins */
    CHECK(is_color(s->button.normal.data.color, 0x20, 0x40, 0x60, 255));
    CHECK(is_color(s->button.active.data.color, 0x20, 0x40, 0x60, 255));
    CHECK(is_color(s->button.hover.data.color, 1, 2, 3, 255));
    CHECK(is_color(s->button.border_color, 0x90, 0xa0, 0xb0, 255));
    CHECK(s->button.border == 3 && s->button.padding.x == 5 && s->button.padding.y == 5);
    CHECK(is_color(s->menu_button.hover.data.color, 1, 2, 3, 255));
    CHECK(s->menu_button.border == 3 && s->menu_button.rounding == 1);
    CHECK(s->menu_button.padding.x == 2 && s->menu_button.padding.y == 4);
    CHECK(is_color(s->scrollh.cursor_hover.data.color, 255, 255, 255, 128));
    CHECK(is_color(s->scrollv.cursor_normal.data.color, 255, 255, 255, 128));
    CHECK(is_color(s->scrollv.cursor_hover.data.color, 128, 128, 128, 255));
    CHECK(is_color(s->window.background, 1, 2, 3, 255));
    CHECK(s->window.header.align == NK_HEADER_RIGHT);

    /* a sheet changes what its base has painted with a color */
    CHECK(load(&ctx, "style \"Blue\"\nbase red\ncolors {\n  accent #0000ff\n}\n"));
    CHECK(is_color(s->button.hover.data.color, 0, 0, 255, 255) && s->button.rounding == 9);
    CHECK(load(&ctx, "style \"On old\"\nbase old\nbutton {\n  border 4\n}\n"));
    CHECK(s->button.rounding == 7 && s->button.border == 4);
    /* a color of the classic look goes to all of its places */
    CHECK(load(&ctx, "style \"Text\"\ncolors {\n  text #123456\n}\n"));
    CHECK(is_color(s->text.color, 0x12, 0x34, 0x56, 255));
    CHECK(is_color(s->button.text_normal, 0x12, 0x34, 0x56, 255));
    CHECK(load(&ctx, "\xEF\xBB\xBFstyle \"Mark\"\r\nbutton {\r\n  rounding 8\r\n}\r\n"));
    CHECK(s->button.rounding == 8);
}

/* The example that people copy from the description. */
static void test_description(void)
{
    static const char *const files[] = {"resource/styles/README.md", "resource/styles/README.uk.md"};
    int i;
    for (i = 0; i < 2; ++i) {
        nk_size len;
        char *all = read_file(files[i], &len), *begin = all ? strstr(all, "```\n//") : 0, *end;
        if (all && !begin) begin = strstr(all, "```\r\n//");
        end = begin ? strstr(begin + 3, "```") : 0;
        CHECK(end != 0);
        if (end) {
            *end = 0;
            CHECK(load(&ctx, begin + 3) && !report.line);
            CHECK(ctx.style.menu_button.border == 0 && ctx.style.button.border == 1);
        }
        free(all);
    }
}
static void test_names(void)
{
    static const char sheet[] = "style \"X\"\nbase red\ncolors {\n  line lighter(accent, 50%)\n"
        "  text #010203\n}\nslider {\n  handle {\n    size 3\n  }\n  spacing 2\n}\n";
    struct nk_style_named_color colors[64];
    char name[NK_STYLE_NAME_SIZE];
    const nk_size len = strlen(sheet);
    CHECK(nk_style_sheet_name(sheet, len, "colors", 1, name) && !strcmp(name, "text"));
    CHECK(!nk_style_sheet_name(sheet, len, "colors", 2, name));
    CHECK(nk_style_sheet_name(sheet, len, "slider", 0, name) && !strcmp(name, "spacing"));
    CHECK(nk_style_sheet_name(sheet, len, "slider.handle", 0, name) && !strcmp(name, "size"));
    CHECK(!nk_style_sheet_name(sheet, len, "button", 0, name));
    CHECK(nk_style_sheet_name(sheet, len, "", 1, name) && !strcmp(name, "slider"));
    CHECK(!nk_style_sheet_name(sheet, len, "", 2, name));
    CHECK(nk_style_sheet_name("program  tool {\n}\n", 18, "", 0, name) &&
        !strcmp(name, "program tool"));
    CHECK(nk_style_sheet_colors(sheet, len, &bases, colors, 64) == NK_COLOR_COUNT + 2);
    CHECK(!strcmp(colors[0].name, "line") && !colors[0].layer && is_color(colors[0].color, 255, 128, 128, 255));
    CHECK(!strcmp(colors[1].name, "text") && is_color(colors[1].color, 1, 2, 3, 255));
    CHECK(!strcmp(colors[2].name, "accent") && colors[2].layer == 1);
    CHECK(!strcmp(colors[3].name, "window") && colors[3].layer == -1);
    CHECK(nk_style_sheet_colors(sheet, len, &bases, colors, 1) == NK_COLOR_COUNT + 2);
    CHECK(!nk_style_sheet_colors(sheet, len, 0, colors, 64)); /* there is no base */
}

/* ------------------------------------------------------------------- errors */

static void test_errors(void)
{
    static const struct {int line; const char *file, *message, *sheet;} wrong[] = {
        {1, "", "begins with", ""},
        {2, "", "begins with", "// only\nbutton {\n}\n"},
        {4, "", "no color", "style \"X\"\n\nbutton {\n  hover pannel\n}\n"},
        {3, "", "#rrggbb", "style \"X\"\nbutton {\n  hover #12345\n}\n"},
        {3, "", "no color", "style \"X\"\nbutton {\n  hover brighter(#ffffff, 5%)\n}\n"},
        {3, "", "no color", "style \"X\"\nbutton {\n  hover lighter(#ffffff)\n}\n"},
        {3, "", "no number", "style \"X\"\nbutton {\n  rounding big\n}\n"},
        {3, "", "only one number", "style \"X\"\nbutton {\n  rounding 1 2\n}\n"},
        {3, "", "too much", "style \"X\"\nbutton {\n  padding 1 2 3\n}\n"},
        {3, "", "does not exist here", "style \"X\"\ncheckbox {\n  symbol moon\n}\n"},
        {3, "", "one width and one color", "style \"X\"\nbutton {\n  border 1 2\n}\n"},
        {4, "", "twice", "style \"X\"\nbutton {\n  hover #ffffff\n  hover #ffffff\n}\n"},
        {4, "", "twice", "style \"X\"\ncolors {\n  a #ffffff\n  a #ffffff\n}\n"},
        {3, "", "cannot have this name", "style \"X\"\ncolors {\n  transparent #ffffff\n}\n"},
        {2, "", "missing", "style \"X\"\nbutton {\n  hover #ffffff\n"},
        {4, "", "closes nothing", "style \"X\"\nbutton {\n}\n}\n"},
        {2, "", "belongs into a block", "style \"X\"\nhover #ffffff\n"},
        {2, "", "no part", "style \"X\"\nbutton like knopf\n"},
        {2, "", "another kind", "style \"X\"\nbutton like slider\n"},
        {3, "", "is a block", "style \"X\"\nslider {\n  handle #ffffff\n}\n"},
        {3, "", "not a block", "style \"X\"\nslider {\n  rounding {\n  }\n}\n"},
        {2, "", "no style", "style \"X\"\nbase nowhere\n"},
        {4, "bad", "no color", "style \"X\"\nbase bad\n"},
        {2, "", "ring", "style \"X\"\nbutton like menu_button\nmenu_button like button\n"},
        {2, "", "ring", "style \"X\"\nbutton like button\n"},
        {3, "", "ring", "style \"X\"\ncolors {\n  a b\n  b darker(a, 5%)\n}\n"},
        {3, "", "ring", "style \"X\"\nbutton {\n  hover button.hover\n}\n"},
        {2, "self", "ring", "style \"X\"\nbase self\n"},
        {2, "", "ring", "style \"X\"\nbase a\n"}
    };
    struct nk_style before;
    int i;
    nk_style_default(&ctx);
    ctx.style.button.rounding = 77;
    before = ctx.style;
    for (i = 0; i < (int)NK_LEN(wrong); ++i) {
        const nk_bool ok = load(&ctx, wrong[i].sheet);
        const nk_bool file = !strcmp(wrong[i].message, "ring") || !strcmp(report.file, wrong[i].file);
        CHECK(!ok);
        CHECK(report.line == wrong[i].line && file && strstr(report.message, wrong[i].message));
        if (ok || report.line != wrong[i].line || !file || !strstr(report.message, wrong[i].message))
            printf("  number %d says %s:%d: %s\n", i, report.file, report.line, report.message);
        CHECK(!memcmp(&before, &ctx.style, sizeof(before)));
        CHECK(!nk_style_load_sheet(&ctx, wrong[i].sheet, strlen(wrong[i].sheet), &bases, 0));
    }
    /* what nobody knows is told, but it is no error */
    CHECK(load(&ctx, "style \"X\"\n\nbutton {\n  shine 5\n  rounding 6\n}\n"
        "lamp {\n  light {\n    a b\n  }\n}\n"));
    CHECK(report.line == 4 && strstr(report.message, "shine"));
    CHECK(ctx.style.button.rounding == 6);
}

/* Cut off or changed at every place: nothing but an answer may happen. */
static void test_damage(void)
{
    static const char letters[] = "{}\n\" #,(%/.x\0";
    nk_size i;
    int k;
    char *copy = (char*)malloc(renaissance_len);
    for (i = 0; i < renaissance_len; i += 7) {
        char *cut = (char*)malloc(i + 1); /* the exact size, for the sanitizer */
        memcpy(cut, renaissance, i);
        nk_style_load_sheet(&ctx, cut, i, &bases, &report);
        nk_style_sheet_get(cut, i, "slider.handle.size", 0, 0);
        free(cut);
    }
    srand(5);
    for (k = 0; k < 1500; ++k) {
        struct nk_str edited;
        int hits = 1 + rand() % 4;
        memcpy(copy, renaissance, renaissance_len);
        while (hits--) copy[(nk_size)rand() % renaissance_len] =
            letters[(nk_size)rand() % (sizeof(letters) - 1)];
        nk_style_load_sheet(&ctx, copy, renaissance_len, &bases, &report);
        if (k % 5) continue;
        nk_str_init_default(&edited);
        nk_str_append_text_char(&edited, copy, (int)renaissance_len);
        nk_style_sheet_set(&edited, "slider.handle.size", "3");
        nk_style_sheet_set(&edited, "combo.button.like", "button");
        nk_style_sheet_set(&edited, "button.hover", 0);
        nk_str_free(&edited);
    }
    free(copy);
    CHECK(1);
}

/* -------------------------------------------------------- changing the text */

static struct nk_str edited;
static void edit_text(const char *s)
{
    nk_str_clear(&edited);
    nk_str_append_text_char(&edited, s, (int)strlen(s));
}
static nk_bool is_edited(const char *s)
{
    const int len = nk_str_len_char(&edited);
    const nk_bool same = len == (int)strlen(s) && (!len || !memcmp(nk_str_get_const(&edited), s, (size_t)len));
    if (!same) printf("--- is\n%.*s--- not\n%s---\n", len, len ? nk_str_get_const(&edited) : "", s);
    return same;
}
static void test_editing(void)
{
    static const char sheet[] =
        "// top\nstyle \"X\"\n\n"
        "colors {\n    accent  #112233   // mine\n}\n\n"
        "// odd  spacing\nbutton{\n  hover   accent\n    unknown  thing\n\n  padding 1  2 // both\n}\n"
        "scrollbar_horizontal like scrollbar_vertical\n";
    struct nk_style_entry entry;
    const char *value;
    int len, i;
    nk_str_init_default(&edited);
    CHECK(nk_style_sheet_get(sheet, strlen(sheet), "colors.accent", &value, &len) &&
        len == 7 && !strncmp(value, "#112233", 7));
    CHECK(nk_style_sheet_get(sheet, strlen(sheet), "button.padding", &value, &len) &&
        len == 4 && !strncmp(value, "1  2", 4));
    CHECK(nk_style_sheet_get(sheet, strlen(sheet), "scrollbar_horizontal.like", &value, &len) &&
        len == 18);
    CHECK(!nk_style_sheet_get(sheet, strlen(sheet), "button.normal", 0, 0));
    CHECK(!nk_style_sheet_get(sheet, strlen(sheet), "button.like", 0, 0));

    /* one value changes, everything else keeps its place */
    edit_text(sheet);
    CHECK(nk_style_sheet_set(&edited, "colors.accent", "#445566ff"));
    CHECK(nk_style_sheet_set(&edited, "button.padding", "3"));
    CHECK(is_edited("// top\nstyle \"X\"\n\n"
        "colors {\n    accent  #445566ff   // mine\n}\n\n"
        "// odd  spacing\nbutton{\n  hover   accent\n    unknown  thing\n\n  padding 3 // both\n}\n"
        "scrollbar_horizontal like scrollbar_vertical\n"));
    /* new lines, blocks and "like" */
    edit_text("style \"X\"\n\nbutton {\n    hover     #ffffff\n}\n");
    CHECK(nk_style_sheet_set(&edited, "button.border", "1"));
    CHECK(nk_style_sheet_set(&edited, "button.like", "menu_button"));
    CHECK(nk_style_sheet_set(&edited, "slider.handle.size", "16"));
    CHECK(nk_style_sheet_set(&edited, "base", "red"));
    CHECK(nk_style_sheet_set(&edited, "colors.line", "#010101"));
    CHECK(nk_style_sheet_set(&edited, "option.like", "checkbox"));
    CHECK(nk_style_sheet_set(&edited, "program tool.axis", "line"));
    CHECK(is_edited("style \"X\"\nbase  red\n\ncolors {\n    line  #010101\n}\n\n"
        "button like menu_button {\n    hover     #ffffff\n    border    1\n}\n\n"
        "slider {\n    handle {\n        size  16\n    }\n}\n\noption like checkbox\n\n"
        "program tool {\n    axis  line\n}\n"));
    CHECK(nk_style_sheet_set(&edited, "option.border", "2"));
    CHECK(nk_style_sheet_get(nk_str_get_const(&edited), (nk_size)nk_str_len_char(&edited),
        "option.border", &value, &len) && len == 1 && *value == '2');
    CHECK(load(&ctx, "style \"X\"\n"));
    CHECK(nk_style_load_sheet(&ctx, nk_str_get_const(&edited), (nk_size)nk_str_len_char(&edited),
        &bases, &report));
    CHECK(ctx.style.option.border == 2 && ctx.style.slider.cursor_size.x == 16);
    /* and back again: empty blocks do not stay */
    CHECK(nk_style_sheet_set(&edited, "option.border", 0));
    CHECK(nk_style_sheet_set(&edited, "option.like", 0));
    CHECK(nk_style_sheet_set(&edited, "program tool.axis", 0));
    CHECK(nk_style_sheet_set(&edited, "slider.handle.size", 0));
    CHECK(nk_style_sheet_set(&edited, "colors.line", 0));
    CHECK(nk_style_sheet_set(&edited, "button.like", 0));
    CHECK(nk_style_sheet_set(&edited, "button.nothing", 0));
    CHECK(is_edited("style \"X\"\nbase  red\n\nbutton {\n    hover     #ffffff\n    border    1\n}\n"));
    /* what would break the text is refused */
    CHECK(!nk_style_sheet_set(&edited, "button.hover", "a\nb"));
    CHECK(!nk_style_sheet_set(&edited, "button.hover", "}"));
    CHECK(!nk_style_sheet_set(&edited, "button.hover", ""));
    CHECK(!nk_style_sheet_set(&edited, "button..hover", "a"));

    /* every name of the language can be written, read and taken away */
    for (i = 0; nk_style_get_entry(i, &entry); ++i) {
        struct nk_style_value first, now;
        const char *written = "#0a0b0c";
        CHECK(i < 2000);
        edit_text("style \"X\"\n");
        if (entry.is_part) continue;
        CHECK(entry.count > 0);
        CHECK(nk_style_entry_value(&ctx.style, entry.name, 0, &first));
        if (entry.type == NK_STYLE_VALUE_NUMBER || entry.type == NK_STYLE_VALUE_FACTOR ||
            entry.type == NK_STYLE_VALUE_PAIR) written = "7";
        else if (entry.type != NK_STYLE_VALUE_COLOR && entry.type != NK_STYLE_VALUE_ITEM &&
            entry.type != NK_STYLE_VALUE_NONE) written = nk_style_choice_name(entry.type, 1);
        CHECK(nk_style_sheet_set(&edited, entry.name, written));
        CHECK(nk_style_sheet_get(nk_str_get_const(&edited), (nk_size)nk_str_len_char(&edited),
            entry.name, &value, &len) && !strncmp(value, written, strlen(written)));
        CHECK(nk_style_load_sheet(&ctx, nk_str_get_const(&edited),
            (nk_size)nk_str_len_char(&edited), 0, &report));
        if (report.line) printf("  %s: %s\n", entry.name, report.message);
        CHECK(!report.line);
        CHECK(nk_style_entry_value(&ctx.style, entry.name, entry.count - 1, &now));
        CHECK(nk_style_sheet_set(&edited, entry.name, 0));
        CHECK(is_edited("style \"X\"\n"));
    }
    CHECK(i > 300);
    nk_str_free(&edited);
}

/* ------------------------------------------------------------------ writing */

/* Any style can be written on any base and comes back the same. */
static void test_writing(void)
{
    static const char *const names[] = {0, "classic", "renaissance", "red", "old"};
    struct nk_style wanted;
    struct nk_style_value value;
    int run, i, k, count;
    srand(11);
    for (count = 0; nk_style_get_value(&ctx.style, count, &value);) ++count;
    for (run = 0; run < 40; ++run) {
        const char *base = names[run % (int)NK_LEN(names)];
        const int changes = run < 10 ? 0 : 1 + rand() % (run < 25 ? 6 : 300);
        nk_size size;
        if (run % 3 == 1) nk_style_load_sheet(&ctx, renaissance, renaissance_len, 0, 0);
        else if (run % 3 == 2) nk_style_set_theme(&ctx, NK_THEME_BLUE);
        else nk_style_default(&ctx);
        for (i = 0; i < changes; ++i) {
            nk_style_get_value(&ctx.style, rand() % count, &value);
            if (value.type == NK_STYLE_VALUE_COLOR || value.type == NK_STYLE_VALUE_ITEM) {
                const struct nk_color color = nk_rgba(rand() % 4 * 60, 90, 10, rand() % 5 ? 255 : 100);
                if (value.type == NK_STYLE_VALUE_COLOR) *(struct nk_color*)value.data = color;
                else *(struct nk_style_item*)value.data = nk_style_item_color(color);
            } else if (value.type == NK_STYLE_VALUE_NUMBER || value.type == NK_STYLE_VALUE_FACTOR)
                *(float*)value.data = (float)(rand() % 40) / 4;
            else if (value.type == NK_STYLE_VALUE_PAIR)
                *(struct nk_vec2*)value.data = nk_vec2((float)(rand() % 9), (float)(rand() % 3));
            else {
                for (k = 0; nk_style_choice_name(value.type, k);) ++k;
                nk_style_set_choice(&value, rand() % k);
            }
        }
        wanted = ctx.style;
        size = nk_style_save_sheet(&ctx, "Any \"name\"", base, &bases, text, sizeof(text));
        CHECK(size && size < sizeof(text) && strlen(text) == size);
        nk_style_default(&ctx);
        CHECK(load(&ctx, text) && !report.line);
        if (report.line) printf("  run %d: %d: %s\n", run, report.line, report.message);
        k = differences(&ctx.style, &wanted);
        if (k) printf("  run %d on %s\n", run, base ? base : "nothing");
        CHECK(!k);
        CHECK(nk_style_save_sheet(&ctx, "Any \"name\"", base, &bases, again, sizeof(again)) == size);
        CHECK(!strcmp(text, again));
    }
    /* nothing differs from the base: nothing is written */
    nk_style_load_sheet(&ctx, renaissance, renaissance_len, 0, 0);
    nk_style_save_sheet(&ctx, "Same", "renaissance", &bases, text, sizeof(text));
    CHECK(!strcmp(text, "style \"Same\"\nbase  renaissance\n"));
    CHECK(!nk_style_save_sheet(&ctx, "None", "nowhere", &bases, text, sizeof(text)));
    /* too little room is told like in nk_style_save() */
    CHECK(nk_style_save_sheet(&ctx, "Same", 0, &bases, text, 20) > 20 && strlen(text) < 20);
}

/* ------------------------------------------------------- values of a program */

struct look {struct nk_color frame, axis; float line; struct nk_vec2 gap; nk_bool grid;};
static const struct nk_style_own_value look_values[] = {
    {"frame", NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct look, frame), "button.active"},
    {"axis", NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct look, axis), "lighter(#000000, 100%)"},
    {"line", NK_STYLE_VALUE_NUMBER, NK_OFFSETOF(struct look, line), "2"},
    {"gap", NK_STYLE_VALUE_PAIR, NK_OFFSETOF(struct look, gap), "3 4"},
    {"grid", NK_STYLE_VALUE_BOOL, NK_OFFSETOF(struct look, grid), "on"},
    {0, NK_STYLE_VALUE_NONE, 0, 0}
};
static const struct nk_style_own tool = {"tool", nk_false, look_values};

static void test_own_values(void)
{
    static char memory[256 * 1024];
    static const char old[] = "neuklear-style 1\n# About the file\n\nbutton.rounding 3\n"
        "\n# The frame\ntool.frame #0a0b0c\ntool.line 5\nelse.what is this\n";
    struct nk_context fixed;
    struct look look;
    CHECK(nk_style_choice_name(NK_STYLE_VALUE_BOOL, 1) != 0);
    nk_style_default(&ctx);
    nk_style_own(&ctx, &tool, &look);
    CHECK(!memcmp(&look.frame, &ctx.style.button.active.data.color, 4));
    CHECK(is_color(look.axis, 255, 255, 255, 255) && look.line == 2 && look.gap.y == 4 && look.grid);
    CHECK(nk_style_get_own(&ctx, 0) == &tool && !nk_style_get_own(&ctx, 1));
    /* it follows the theme */
    nk_style_set_theme(&ctx, NK_THEME_RED);
    nk_style_own(&ctx, &tool, &look);
    CHECK(!memcmp(&look.frame, &ctx.style.button.active.data.color, 4));

    CHECK(load(&ctx, "style \"X\"\nbase red\nprogram tool {\n  line 9\n  frame darker(accent, 50%)\n}\n"));
    nk_style_own(&ctx, &tool, &look);
    CHECK(is_color(look.frame, 128, 0, 0, 255) && is_color(look.axis, 1, 2, 3, 255) && look.line == 9);
    /* they are saved and come back */
    CHECK(nk_style_save_sheet(&ctx, "Y", "red", &bases, text, sizeof(text)));
    nk_style_default(&ctx);
    nk_style_own(&ctx, &tool, &look);
    CHECK(look.line == 2);
    CHECK(load(&ctx, text));
    nk_style_own(&ctx, &tool, &look);
    CHECK(is_color(look.frame, 128, 0, 0, 255) && is_color(look.axis, 1, 2, 3, 255) && look.line == 9);
    /* a damaged sheet does not take them away */
    CHECK(!load(&ctx, "style \"X\"\nprogram tool {\n  line wide\n}\n"));
    CHECK(report.line == 3);
    nk_style_own(&ctx, &tool, &look);
    CHECK(look.line == 9);
    /* another context gets them too */
    nk_style_copy(&other, &ctx);
    nk_style_own(&other, &tool, &look);
    CHECK(look.line == 9 && !differences(&ctx.style, &other.style));
    /* lines of an old text */
    CHECK(nk_style_load(&ctx, old, strlen(old)));
    nk_style_own(&ctx, &tool, &look);
    CHECK(is_color(look.frame, 10, 11, 12, 255) && look.line == 5);
    CHECK(load(&ctx, "style \"X\"\nbase old\n"));
    nk_style_own(&ctx, &tool, &look);
    CHECK(is_color(look.axis, 4, 5, 6, 255));
    CHECK(nk_style_convert(old, strlen(old), "New", 0, 0, text, sizeof(text)));
    CHECK(strstr(text, "// About the file\nstyle \"New\"\n") == text);
    CHECK(strstr(text, "program tool {\n    // The frame\n    frame  #0a0b0c\n    line   5\n}\n") != 0);
    CHECK(strstr(text, "program else {\n    what  is this\n}\n") != 0);
    /* what the program has set itself stays, the rest follows */
    {struct look mine, last;
    nk_style_default(&ctx);
    memset(&mine, 0, sizeof(mine));
    mine.line = 1;
    last = mine;
    nk_style_own_follow(&ctx, &tool, &mine, &last);
    CHECK(mine.line == 2 && mine.gap.x == 3 && mine.grid);
    mine.line = 30;
    CHECK(load(&ctx, "style \"X\"\nprogram tool {\n  line 9\n  gap 1\n}\n"));
    nk_style_own_follow(&ctx, &tool, &mine, &last);
    CHECK(mine.line == 30 && mine.gap.x == 1 && mine.gap.y == 1);}
    /* without memory of its own there are the standard values */
    CHECK(nk_init_fixed(&fixed, memory, sizeof(memory), &font));
    CHECK(load(&fixed, "style \"X\"\nbutton {\n  rounding 2\n}\nprogram tool {\n  line 9\n}\n"));
    nk_style_own(&fixed, &tool, &look);
    CHECK(look.line == 2 && fixed.style.button.rounding == 2);
    nk_free(&fixed);
}

static int print_sheet(const char *path, const char *base)
{
    nk_size len;
    char *old = read_file(path, &len);
    if (!old || !nk_style_convert(old, len, "Converted", base, &bases, text, sizeof(text))) {
        printf("%s cannot be read\n", path);
        return 1;
    }
    printf("%s", text);
    free(old);
    return 0;
}
int main(int argc, char **argv)
{
    int result = 0;
    font.height = 13;
    bases.find = find_base;
    renaissance = read_file("resource/styles/renaissance.nks", &renaissance_len);
    if (!renaissance || !nk_init_default(&ctx, &font) || !nk_init_default(&other, &font)) return 1;
    if (argc > 1) result = print_sheet(argv[1], argc > 2 ? argv[2] : 0);
    else {
        test_ready_made();
        test_meaning();
        test_names();
        test_description();
        test_errors();
        test_damage();
        test_editing();
        test_writing();
        test_own_values();
        printf("%d checks, %d failed\n", checks, failures);
        result = failures != 0;
    }
    nk_free(&ctx);
    nk_free(&other);
    free(renaissance);
    return result;
}
