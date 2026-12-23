/*
 * Tests of the style as text: nothing is lost on the way, damaged texts are
 * refused, and the files in resource/styles are complete.
 *
 *     cl debug\test_style.c
 *     cc debug/test_style.c -lm
 *
 * Run it from the root of the project or give the folder with the styles.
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

static struct nk_context ctx;
static struct nk_user_font font;
static char text[64 * 1024], again[64 * 1024];

static float width(nk_handle handle, float height, const char *s, int len)
{
    NK_UNUSED(handle); NK_UNUSED(height); NK_UNUSED(s);
    return (float)len * 7;
}
static nk_bool load(const char *s)
{
    return nk_style_load(&ctx, s, strlen(s));
}
static nk_bool same_as_text(void)
{
    nk_style_save(&ctx.style, again, sizeof(again));
    return !strcmp(text, again);
}

static void test_members(void)
{
    struct nk_style_value value, found;
    int i, k;
    char names[1024][NK_STYLE_NAME_SIZE];
    for (i = 0; nk_style_get_value(&ctx.style, i, &value) && i < 1024; ++i) {
        CHECK((char*)value.data >= (char*)&ctx.style &&
            (char*)value.data < (char*)(&ctx.style + 1));
        CHECK(nk_style_find_value(&ctx.style, value.name, (int)strlen(value.name), &found));
        CHECK(found.data == value.data && found.type == value.type);
        CHECK(!strcmp(found.name, value.name));
        strcpy(names[i], value.name);
        for (k = 0; k < i; ++k) if (!strcmp(names[k], names[i])) break;
        CHECK(k == i);
    }
    CHECK(i > 500 && i < 1024);
    CHECK(!nk_style_get_value(&ctx.style, -1, &value));
    CHECK(!nk_style_find_value(&ctx.style, "button", 6, &value));
    CHECK(!nk_style_find_value(&ctx.style, "button.", 7, &value));
    CHECK(!nk_style_find_value(&ctx.style, "button.pad", 10, &value));
    CHECK(!nk_style_find_value(&ctx.style, "button.padding.x", 16, &value));
    CHECK(!nk_style_find_value(&ctx.style, "", 0, &value));
    CHECK(nk_style_find_value(&ctx.style, "window.header.align", 19, &value));
    CHECK(value.data == &ctx.style.window.header.align);
}

/* Every member gets a value of its own and has to come back. */
static void test_round_trip(void)
{
    struct nk_style before;
    struct nk_style_value value;
    nk_size size;
    int i, choice;
    for (i = 0; nk_style_get_value(&ctx.style, i, &value); ++i) {
        struct nk_color *color = nk_style_value_color(&value);
        if (color) *color = nk_rgba(i & 255, i >> 8, 255 - (i & 255), i % 3 ? i & 255 : 255);
        else if (value.type == NK_STYLE_VALUE_NUMBER || value.type == NK_STYLE_VALUE_FACTOR)
            *(float*)value.data = (float)(i - 200) / 16;
        else if (value.type == NK_STYLE_VALUE_PAIR)
            *(struct nk_vec2*)value.data = nk_vec2((float)i / 8, (float)-i);
        else {
            for (choice = 0; nk_style_choice_name(value.type, choice);) ++choice;
            CHECK(choice > 1);
            choice = i % choice;
            nk_style_set_choice(&value, choice);
            CHECK(nk_style_get_choice(&value) == choice);
        }
    }
    before = ctx.style;
    size = nk_style_save(&ctx.style, 0, 0);
    CHECK(size > 1000 && size < sizeof(text));
    memset(text, 'x', sizeof(text));
    CHECK(nk_style_save(&ctx.style, text, size + 1) == size);
    CHECK(strlen(text) == size && text[size + 1] == 'x');
    CHECK(nk_style_save(&ctx.style, again, size) == size && !again[0]);
    nk_style_default(&ctx);
    CHECK(!same_as_text());
    CHECK(load(text));
    CHECK(same_as_text());
    for (i = 0; nk_style_get_value(&ctx.style, i, &value); ++i) {
        const char *old = (char*)&before + ((char*)value.data - (char*)&ctx.style);
        if (nk_style_value_color(&value)) continue; /* the text has compared them */
        if (value.type == NK_STYLE_VALUE_NUMBER || value.type == NK_STYLE_VALUE_FACTOR)
            CHECK(*(float*)value.data == *(float*)old);
        else if (value.type == NK_STYLE_VALUE_PAIR)
            CHECK(!memcmp(value.data, old, sizeof(struct nk_vec2)));
    }
    CHECK(ctx.style.font == &font);
}

static void test_reading(void)
{
    static const char *damaged[] = {
        "", "neuklear", "neuklear-style", "neuklear-style 2\n", "neuklear-dock 1\n",
        "neuklear-style 1\nbutton.normal\n",
        "neuklear-style 1\nbutton.normal 303030\n",
        "neuklear-style 1\nbutton.normal #30303\n",
        "neuklear-style 1\nbutton.normal #30303g\n",
        "neuklear-style 1\nbutton.normal #3030300\n",
        "neuklear-style 1\nbutton.normal #303030 #303030\n",
        "neuklear-style 1\nbutton.rounding\n",
        "neuklear-style 1\nbutton.rounding -\n",
        "neuklear-style 1\nbutton.rounding .\n",
        "neuklear-style 1\nbutton.rounding 1,5\n",
        "neuklear-style 1\nbutton.rounding 1.5.2\n",
        "neuklear-style 1\nbutton.rounding nan\n",
        "neuklear-style 1\nbutton.rounding 99999999999999999999999\n",
        "neuklear-style 1\nbutton.padding 4\n",
        "neuklear-style 1\nbutton.padding 4\n4\n",
        "neuklear-style 1\nbutton.padding 4 4 4\n",
        "neuklear-style 1\ncombo.sym_normal arrow\n",
        "neuklear-style 1\ncombo.sym_normal chevron\n",
        "neuklear-style 1\nbutton.border 7\nchart.show_markers yes\n"
    };
    int i;
    nk_style_default(&ctx);
    ctx.style.button.border = 3;
    ctx.style.button.color_factor_text = 0.3f;
    nk_style_save(&ctx.style, text, sizeof(text));
    for (i = 0; i < (int)NK_LEN(damaged); ++i) {
        CHECK(!load(damaged[i]));
        CHECK(same_as_text());
    }
    /* comments, unknown names, any blanks and line ends, no line end at last */
    CHECK(load("  neuklear-style  1\r\n# button.border 9\r\n\r\nbutton.fur 5 soft\r\n"
        "fur\r\n\tbutton.padding  -1.25\t.5  \r\nbutton.normal #0a0B0c80\r\n"
        "combo.sym_normal chevron-down\r\nslider.show_buttons on"));
    CHECK(ctx.style.button.border == 1); /* not mentioned: the default */
    CHECK(ctx.style.button.color_factor_text == 1);
    CHECK(ctx.style.button.padding.x == -1.25f && ctx.style.button.padding.y == 0.5f);
    CHECK(ctx.style.button.normal.data.color.b == 12 && ctx.style.button.normal.data.color.a == 128);
    CHECK(ctx.style.combo.sym_normal == NK_SYMBOL_CHEVRON_DOWN);
    CHECK(ctx.style.slider.show_buttons == 1);
    CHECK(ctx.style.font == &font);

    /* an image cannot be stored: it becomes the default color */
    ctx.style.button.normal = nk_style_item_image(nk_image_id(5));
    nk_style_save(&ctx.style, text, sizeof(text));
    CHECK(!strstr(text, "\nbutton.normal ") && strstr(text, "\nbutton.hover "));
    CHECK(load(text));
    CHECK(ctx.style.button.normal.type == NK_STYLE_ITEM_COLOR);
}

/* Only sizes grow. */
static void test_scale(void)
{
    struct nk_style before;
    struct nk_style_value value;
    int i;
    nk_style_default(&ctx);
    before = ctx.style;
    nk_style_scale(&ctx.style, 2);
    for (i = 0; nk_style_get_value(&ctx.style, i, &value); ++i) {
        const float *now = (float*)value.data;
        const float *old = (float*)((char*)&before + ((char*)value.data - (char*)&ctx.style));
        if (value.type == NK_STYLE_VALUE_NUMBER) CHECK(now[0] == 2 * old[0]);
        if (value.type == NK_STYLE_VALUE_FACTOR) CHECK(now[0] == old[0]);
        if (value.type == NK_STYLE_VALUE_PAIR)
            CHECK(now[0] == 2 * old[0] && now[1] == 2 * old[1]);
    }
    CHECK(ctx.style.button.rounding == 8 && ctx.style.dock.slide_time == before.dock.slide_time);
    CHECK(ctx.style.font == &font);
}

/* Cut off or changed anywhere it is read or refused, but never crashes. The
 * copy has no zero at the end: reading too far is noticed. */
static void test_damage(void)
{
    nk_size size, i;
    char *copy;
    nk_style_default(&ctx);
    size = nk_style_save(&ctx.style, text, sizeof(text));
    srand(3);
    for (i = 0; i < size; i += 7) {
        copy = (char*)malloc(i ? i : 1);
        memcpy(copy, text, i);
        nk_style_load(&ctx, copy, i);
        free(copy);
    }
    for (i = 0; i < 2000; ++i) {
        memcpy(again, text, size);
        again[(nk_size)rand() % size] = (char)(rand() & 255);
        nk_style_load(&ctx, again, size);
        CHECK(ctx.style.font == &font);
    }
}

/* The files have every member, so that they show all that can be changed. */
static void test_file(const char *folder, const char *name, nk_bool is_default)
{
    char path[512];
    struct nk_style_value value;
    FILE *file;
    nk_size size;
    int i;
    sprintf(path, "%s/%s", folder, name);
    file = fopen(path, "rb");
    CHECK(file != 0);
    if (!file) return;
    size = fread(text, 1, sizeof(text) - 1, file);
    fclose(file);
    text[size] = 0;
    nk_style_default(&ctx);
    CHECK(load(text));
    for (i = 0; nk_style_get_value(&ctx.style, i, &value); ++i) {
        char line[NK_STYLE_NAME_SIZE + 2];
        sprintf(line, "\n%s ", value.name);
        if (!strstr(text, line)) printf("  %s has no %s\n", name, value.name);
        CHECK(strstr(text, line) != 0);
    }
    if (!is_default) return;
    nk_style_save(&ctx.style, text, sizeof(text));
    nk_style_default(&ctx);
    CHECK(same_as_text());
}

int main(int argc, char **argv)
{
    const char *folder = argc > 1 ? argv[1] : "resource/styles";
    font.height = 13;
    font.width = width;
    nk_init_default(&ctx, &font);
    test_members();
    test_round_trip();
    test_reading();
    test_damage();
    test_scale();
    test_file(folder, "classic.txt", nk_true);
    test_file(folder, "renaissance.txt", nk_false);
    nk_free(&ctx);
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
