/*
 * Tests of neuklear.h: the command buffer and running out of memory.
 *
 *     cl /Zi /fsanitize=address debug\test_memory.c
 *     cc -g -fsanitize=address,undefined debug/test_memory.c -lm
 */
#ifdef _MSC_VER
  #define _CRT_SECURE_NO_WARNINGS
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Counting allocator: finds leaks and can fail on request. */
static long live_blocks;
static long fail_after = -1; /* number of allocations that still succeed */
static long fail_once = -1;  /* number of allocations before a single failure */
static void *test_malloc(size_t n)
{
    void *p;
    if (fail_once >= 0 && fail_once-- == 0) return 0;
    if (fail_after == 0) return 0;
    if (fail_after > 0) --fail_after;
    p = malloc(n);
    if (p) ++live_blocks;
    return p;
}
static void test_free(void *p)
{
    if (p) --live_blocks;
    free(p);
}
#define malloc test_malloc
#define free test_free

static int quiet_asserts;
#define NK_ASSERT(e) do { if (!quiet_asserts) assert(e); } while (0)
#define STBTT_assert(e) NK_ASSERT(e)

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#include "../neuklear.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

/* N-35: drawing the cursor in nk__begin() may move the command buffer. */
static struct nk_buffer *watched;
static int moved;
static void *watch_alloc(nk_handle h, void *old, nk_size size)
{
    (void)h; (void)old;
    return malloc(size);
}
static void watch_free(nk_handle h, void *p)
{
    (void)h;
    if (watched && p == watched->memory.ptr) moved = 1;
    free(p);
}
static float no_width(nk_handle h, float height, const char *s, int len)
{
    (void)h; (void)height; (void)s; (void)len;
    return 0;
}
static void test_moved_buffer(void)
{
    static struct nk_context ctx;
    static struct nk_cursor cursor;
    const long before = live_blocks;
    struct nk_allocator a;
    struct nk_user_font font;
    int n, times = 0;
    a.userdata.ptr = 0; a.alloc = watch_alloc; a.free = watch_free;
    memset(&font, 0, sizeof(font));
    font.height = 10; font.width = no_width;
    cursor.size = nk_vec2(8, 8);
    for (n = 1; n < 400; ++n) {
        const struct nk_command *cmd;
        int i, seen = 0;
        CHECK(nk_init(&ctx, &a, &font));
        nk_style_load_cursor(&ctx, NK_CURSOR_ARROW, &cursor);
        nk_style_show_cursor(&ctx);
        if (nk_begin(&ctx, "w", nk_rect(0, 0, 100, 100), 0))
            for (i = 0; i < n; ++i)
                nk_fill_rect(nk_window_get_canvas(&ctx), nk_rect(1, 1, 5, 5), 0, nk_white);
        nk_end(&ctx);
        watched = &ctx.memory; moved = 0;
        cmd = nk__begin(&ctx);
        times += moved;
        watched = 0;
        for (; cmd; cmd = nk__next(&ctx, cmd))
            if (cmd->type == NK_COMMAND_RECT_FILLED) ++seen;
        if (seen < n) { CHECK(!"commands lost"); break; }
        nk_free(&ctx);
    }
    CHECK(times > 0); /* otherwise nothing was tested */
    CHECK(live_blocks == before);
}

/* N-36: the atlas survives each failing allocation, with merged fonts and
 * with glyphs large enough to need more memory in stb_truetype. */
static int fill_atlas(struct nk_font_atlas *atlas, float size)
{
    int w, h, ok;
    struct nk_font_config merged = nk_font_config(size);
    const void *image;
    merged.merge_mode = 1;
    nk_font_atlas_init_default(atlas);
    nk_font_atlas_begin(atlas);
    ok = nk_font_atlas_add_default(atlas, size, 0) != 0;
    nk_font_atlas_add_default(atlas, size, &merged);
    ok = ok && atlas->font_num == 2;
    image = nk_font_atlas_bake(atlas, &w, &h, NK_FONT_ATLAS_RGBA32);
    ok = ok && image;
    if (image) nk_font_atlas_end(atlas, nk_handle_ptr(0), 0);
    nk_font_atlas_clear(atlas);
    return ok;
}
static void test_font_memory(void)
{
    struct nk_font_atlas atlas;
    const long before = live_blocks;
    int big;
    for (big = 0; big < 2; ++big) {
        long n, total;
        fail_after = 1000000;
        CHECK(fill_atlas(&atlas, big ? 200.0f : 13.0f));
        total = 1000000 - fail_after;
        quiet_asserts = 1;
        /* all of the first ones, then a sample of the thousands for glyphs */
        for (n = 0; n < total; n += n < 100 ? 1 : 1 + total / 200) {
            fail_after = n;
            fill_atlas(&atlas, big ? 200.0f : 13.0f);
            fail_after = -1;
            if (live_blocks != before) {
                printf("  %ld blocks left when allocation %ld of %ld fails\n",
                    live_blocks - before, n + 1, total);
                CHECK(!"leak");
                live_blocks = before;
            }
        }
        quiet_asserts = 0;
        printf("  %ld allocations\n", total);
    }
    fail_after = -1;
}

/* N-38: a buffer that cannot grow keeps its memory and its contents. */
static void *grow_alloc(nk_handle h, void *old, nk_size size)
{
    (void)h; (void)old;
    return malloc(size);
}
static void grow_free(nk_handle h, void *p) { (void)h; free(p); }
static void test_buffer_growth(void)
{
    const long before = live_blocks;
    struct nk_allocator a;
    struct nk_buffer b;
    void *old;
    char *back, *front;
    int i;
    a.userdata.ptr = 0; a.alloc = grow_alloc; a.free = grow_free;

    nk_buffer_init(&b, &a, 64);
    nk_buffer_push(&b, NK_BUFFER_FRONT, "neuklear", 9, 0);
    old = b.memory.ptr;
    quiet_asserts = 1;
    fail_after = 0;
    CHECK(!nk_buffer_alloc(&b, NK_BUFFER_FRONT, 100, 0));
    fail_after = -1;
    quiet_asserts = 0;
    CHECK(b.memory.ptr == old && b.memory.size == 64 && b.allocated == 9);
    CHECK(nk_buffer_alloc(&b, NK_BUFFER_FRONT, 100, 0) != 0);
    CHECK(b.memory.ptr && !memcmp(b.memory.ptr, "neuklear", 9));
    nk_buffer_free(&b);

    /* nothing at the start, memory later */
    quiet_asserts = 1;
    fail_after = 0;
    nk_buffer_init(&b, &a, 64);
    fail_after = -1;
    quiet_asserts = 0;
    front = (char*)nk_buffer_alloc(&b, NK_BUFFER_FRONT, 10, 0);
    CHECK(front != 0);
    if (front) memset(front, 1, 10);
    nk_buffer_free(&b);

    /* growing for the front leaves room for the back */
    nk_buffer_init(&b, &a, 64);
    back = (char*)nk_buffer_alloc(&b, NK_BUFFER_BACK, 40, 0);
    memset(back, 7, 40);
    front = (char*)nk_buffer_alloc(&b, NK_BUFFER_FRONT, 120, 0);
    CHECK(b.allocated <= b.size);
    memset(front, 1, 120);
    back = (char*)b.memory.ptr + b.size;
    for (i = 0; i < 40; ++i) if (back[i] != 7) break;
    CHECK(i == 40);
    nk_buffer_free(&b);
    CHECK(live_blocks == before);
}

/* N-38: a whole interface survives each failing allocation. */
struct vertex { float pos[2], uv[2]; nk_byte col[4]; };
static float some_width(nk_handle h, float height, const char *s, int len)
{
    (void)h; (void)s;
    return height * 0.5f * (float)len;
}
static void some_glyph(nk_handle h, float height, struct nk_user_font_glyph *g,
    nk_rune c, nk_rune next)
{
    (void)h; (void)c; (void)next;
    memset(g, 0, sizeof(*g));
    g->width = g->xadvance = height * 0.5f;
    g->height = height;
}
static int popups_seen;
static void draw_frame(struct nk_context *ctx, int frame)
{
    static const char *items[] = {"one", "two", "three"};
    struct nk_list_view view;
    static char text[64];
    static int len;
    int i;

    nk_input_begin(ctx);
    if (frame == 1) { /* opens the combo */
        nk_input_motion(ctx, 60, 50);
        nk_input_button(ctx, NK_BUTTON_LEFT, 60, 50, 1);
    } else nk_input_button(ctx, NK_BUTTON_LEFT, 60, 50, 0);
    nk_input_end(ctx);

    if (nk_begin(ctx, "main", nk_rect(0, 0, 400, 500), NK_WINDOW_BORDER|NK_WINDOW_TITLE)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        nk_combo(ctx, items, 3, 0, 20, nk_vec2(200, 200));
        if (ctx->current && ctx->current->popup.active) ++popups_seen;
        nk_button_label(ctx, "button");
        nk_edit_string(ctx, NK_EDIT_FIELD, text, &len, 64, nk_filter_default);
        if (nk_tree_push(ctx, NK_TREE_TAB, "tree", NK_MAXIMIZED)) {
            nk_label(ctx, "label", NK_TEXT_LEFT);
            nk_tree_pop(ctx);
        }
        nk_layout_row_dynamic(ctx, 100, 1);
        if (nk_group_begin(ctx, "group", NK_WINDOW_BORDER)) {
            nk_layout_row_dynamic(ctx, 20, 2);
            for (i = 0; i < 10; ++i) nk_label(ctx, "item", NK_TEXT_LEFT);
            nk_group_end(ctx);
        }
        if (nk_list_view_begin(ctx, &view, "list", NK_WINDOW_BORDER, 20, 50)) {
            nk_layout_row_dynamic(ctx, 20, 1);
            for (i = view.begin; i < view.end; ++i) nk_label(ctx, "row", NK_TEXT_LEFT);
            nk_list_view_end(&view);
        }
    }
    nk_end(ctx);
    if (nk_begin(ctx, "second", nk_rect(420, 0, 200, 300), NK_WINDOW_BORDER)) {
        if (nk_popup_begin(ctx, NK_POPUP_STATIC, "popup", 0, nk_rect(10, 10, 100, 100))) {
            ++popups_seen;
            nk_layout_row_dynamic(ctx, 20, 1);
            nk_label(ctx, "inside", NK_TEXT_LEFT);
            nk_popup_end(ctx);
        }
        for (i = 0; i < 200; ++i)
            nk_stroke_circle(nk_window_get_canvas(ctx), nk_rect(430, 20, 50, 50), 2, nk_white);
    }
    nk_end(ctx);
    if (nk_begin(ctx, "third", nk_rect(420, 310, 200, 100), 0)) {
        if (nk_tooltip_begin(ctx, 100)) {
            nk_layout_row_dynamic(ctx, 20, 1);
            nk_label(ctx, "tip", NK_TEXT_LEFT);
            nk_tooltip_end(ctx);
        }
    }
    nk_end(ctx);
}
static nk_flags run_interface(void)
{
    static const struct nk_draw_vertex_layout_element layout[] = {
        {NK_VERTEX_POSITION, NK_FORMAT_FLOAT, NK_OFFSETOF(struct vertex, pos)},
        {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT, NK_OFFSETOF(struct vertex, uv)},
        {NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8, NK_OFFSETOF(struct vertex, col)},
        {NK_VERTEX_LAYOUT_END}
    };
    static struct nk_context ctx;
    static struct nk_cursor cursor;
    struct nk_convert_config config;
    struct nk_user_font font;
    nk_flags result = 0;
    int frame;

    memset(&font, 0, sizeof(font));
    font.height = 12; font.width = some_width; font.query = some_glyph;
    memset(&config, 0, sizeof(config));
    config.vertex_layout = layout;
    config.vertex_size = sizeof(struct vertex);
    config.vertex_alignment = NK_ALIGNOF(struct vertex);
    config.circle_segment_count = config.curve_segment_count = config.arc_segment_count = 22;
    config.global_alpha = 1;
    config.shape_AA = config.line_AA = NK_ANTI_ALIASING_ON;

    nk_init_default(&ctx, &font);
    cursor.size = nk_vec2(8, 8);
    nk_style_load_cursor(&ctx, NK_CURSOR_ARROW, &cursor);
    nk_style_show_cursor(&ctx);
    for (frame = 0; frame < 4; ++frame) {
        const struct nk_command *cmd;
        const struct nk_draw_command *draw;
        struct nk_buffer cmds, vertices, elements;
        long steps = 0;
        draw_frame(&ctx, frame);
        nk_foreach(cmd, &ctx) if (++steps > 100000) break;
        if (steps > 100000) { CHECK(!"endless command list"); break; }
        nk_buffer_init_default(&cmds);
        nk_buffer_init_default(&vertices);
        nk_buffer_init_default(&elements);
        result |= nk_convert(&ctx, &cmds, &vertices, &elements, &config);
        nk_draw_foreach(draw, &ctx, &cmds) steps += (long)draw->elem_count;
        nk_buffer_free(&cmds);
        nk_buffer_free(&vertices);
        nk_buffer_free(&elements);
        nk_clear(&ctx);
    }
    nk_free(&ctx);
    return result;
}
static void test_interface_memory(void)
{
    const long before = live_blocks;
    long n, total;
    fail_after = 1000000;
    CHECK(run_interface() == NK_CONVERT_SUCCESS);
    total = 1000000 - fail_after;
    CHECK(popups_seen > 4); /* the combo and the popup were open */
    CHECK(live_blocks == before);
    quiet_asserts = 1;
    for (n = 0; n < total; ++n) {
        fail_after = n; /* no memory from here on */
        run_interface();
        fail_after = -1;
        CHECK(live_blocks == before);
        live_blocks = before;
        fail_once = n; /* only this one fails */
        run_interface();
        fail_once = -1;
        CHECK(live_blocks == before);
        live_blocks = before;
    }
    quiet_asserts = 0;
    printf("  interface: %ld allocations\n", total);
}

/* N-39: the image goes back to the allocator it came from. */
static long temporary_blocks, permanent_blocks;
static void *owned_alloc(nk_handle h, void *old, nk_size size)
{
    void *p = malloc(size);
    (void)old;
    if (p) ++*(long*)h.ptr;
    return p;
}
static void owned_free(nk_handle h, void *p)
{
    if (p) --*(long*)h.ptr;
    free(p);
}
static void test_atlas_owner(void)
{
    struct nk_font_atlas atlas;
    struct nk_allocator permanent, temporary;
    int again, w, h;
    permanent.userdata.ptr = &permanent_blocks;
    temporary.userdata.ptr = &temporary_blocks;
    permanent.alloc = temporary.alloc = owned_alloc;
    permanent.free = temporary.free = owned_free;
    for (again = 0; again < 2; ++again) {
        nk_font_atlas_init_custom(&atlas, &permanent, &temporary);
        nk_font_atlas_begin(&atlas);
        nk_font_atlas_add_default(&atlas, 13, 0);
        CHECK(nk_font_atlas_bake(&atlas, &w, &h, NK_FONT_ATLAS_ALPHA8) != 0);
        CHECK(temporary_blocks == 1);
        if (again) { /* no nk_font_atlas_end: begin has to free the image */
            nk_font_atlas_begin(&atlas);
            CHECK(temporary_blocks == 0);
        }
        nk_font_atlas_clear(&atlas);
        CHECK(temporary_blocks == 0);
        CHECK(permanent_blocks == 0);
        temporary_blocks = permanent_blocks = 0;
    }
}

int main(int argc, char **argv)
{
    setvbuf(stdout, 0, _IONBF, 0);
    if (argc < 2 || !strcmp(argv[1], "buffer")) test_moved_buffer();
    if (argc < 2 || !strcmp(argv[1], "growth")) test_buffer_growth();
    if (argc < 2 || !strcmp(argv[1], "interface")) test_interface_memory();
    if (argc < 2 || !strcmp(argv[1], "owner")) test_atlas_owner();
    if (argc < 2 || !strcmp(argv[1], "font")) test_font_memory();
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
