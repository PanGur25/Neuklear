/*
 * Tests of the interface drawn by the graphics card: the same frame is drawn by
 * the processor too, and the two pictures have to look the same.
 *
 *     cl /Zi /fsanitize=address debug\graphics\test_graphics.c
 *     cc -g -fsanitize=address,undefined debug/graphics/test_graphics.c \
 *         -lX11 -lXext -lm -ldl
 *
 * Without more switches it tests OpenGL, on Windows also Direct3D. Define
 * TEST_VULKAN for Vulkan too, its headers are needed then.
 *
 * It opens windows, so it is not a part of "make test". On Windows they are on a
 * desktop of their own that is never shown. On Linux run it in an X server of its
 * own with a window manager, for the mouse is moved. With an argument, the start of a
 * file name, the pictures are saved as NAME_*.ppm.
 */
#ifdef _MSC_VER
  #define _CRT_SECURE_NO_WARNINGS
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_UINT_DRAW_INDEX
#define NK_IMPLEMENTATION
#define NK_SYSTEM_IMPLEMENTATION
#ifdef _WIN32
  #define NK_SYSTEM_D3D9
  #define NK_SYSTEM_D3D11
  #define NK_SYSTEM_D3D12
#endif
#ifdef TEST_VULKAN
  #define NK_SYSTEM_VULKAN
#endif
#include "../../neuklear.h"
#include "../../src/system/neuklear_system.h"

static int failures, checks;
#define CHECK(e) do { ++checks; if (!(e)) { ++failures; \
    printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #e); } } while (0)

enum { WIDTH = 640, HEIGHT = 480 };

static struct nk_system *window;
static struct nk_context *ctx;
static const char *save_as;

/* One way to the graphics card, each in a file of its own. */
struct way {
    const char *name;
    struct nk_system *(*open)(void);
    /* A texture that belongs to the program, 64 by 64. */
    struct nk_image (*add_texture)(const nk_byte *rgba);
    void (*remove_texture)(struct nk_image image);
    void (*fill)(void); /* the window with BACK, as a program would */
    void (*read)(nk_uint *pixels); /* the window, before it is shown */
    void (*check)(void); /* no errors until now */
    void (*test_more)(void);
};
static const struct way *way;

static nk_uint by_processor[WIDTH * HEIGHT], by_card[WIDTH * HEIGHT];

#define BACK_R 40
#define BACK_G 60
#define BACK_B 80

static struct nkp_card*
window_card(void)
{
    return nkp_get_card(window);
}

/* --------------------------------------------------------------- pictures */

static void
save(const char *name, const nk_uint *pixels)
{
    char path[512];
    FILE *file;
    int i;
    if (!save_as) return;
    sprintf(path, "%.300s_%.80s_%.80s.ppm", save_as, way->name, name);
    file = fopen(path, "wb");
    if (!file) return;
    fprintf(file, "P6 %d %d 255\n", WIDTH, HEIGHT);
    for (i = 0; i < WIDTH * HEIGHT; ++i) {
        fputc((int)(pixels[i] >> 16 & 255), file);
        fputc((int)(pixels[i] >> 8 & 255), file);
        fputc((int)(pixels[i] & 255), file);
    }
    fclose(file);
}

/* Red, green, blue of one pixel. */
static nk_uint
at(const nk_uint *pixels, int x, int y)
{
    return pixels[y * WIDTH + x] & 0xFFFFFFu;
}

static int
is_near(nk_uint a, nk_uint b, int limit)
{
    int i;
    for (i = 0; i < 24; i += 8)
        if (abs((int)(a >> i & 255) - (int)(b >> i & 255)) > limit) return 0;
    return 1;
}

/* Edges are smoothed in two different ways, so single pixels may differ. */
static void
compare(const char *name)
{
    char file[128];
    double sum = 0;
    int i, k, far_off = 0;
    for (i = 0; i < WIDTH * HEIGHT; ++i) {
        for (k = 0; k < 24; k += 8)
            sum += abs((int)(by_processor[i] >> k & 255) -
                (int)(by_card[i] >> k & 255));
        far_off += !is_near(by_processor[i], by_card[i], 100);
    }
    sum /= WIDTH * HEIGHT * 3;
    printf("  %-10s mean difference %.3f of 255, %d pixels far off\n", name,
        sum, far_off);
    CHECK(sum < 1.0);
    CHECK(far_off < WIDTH * HEIGHT / 200);
    sprintf(file, "%s_processor", name); save(file, by_processor);
    sprintf(file, "%s_card", name); save(file, by_card);
}

/* Draws what is queued with both, into memory. Nothing is cleared. */
static void
draw_both(int left, int top)
{
    const struct nk_color back = nk_rgb(BACK_R, BACK_G, BACK_B);
    nk_software_draw_surface(window->gui, 0, by_processor, WIDTH, HEIGHT,
        WIDTH * 4, left, top, back);
    nkp_card_draw_surface(window->renderer, window->gui, 0, by_card, WIDTH, HEIGHT,
        WIDTH * 4, left, top, back);
    way->check();
}

static void
end_frame(void)
{
    nk_system_end_frame(window, nk_rgba(0, 0, 0, 0));
}

/* An empty window over everything to draw into. */
static struct nk_command_buffer*
begin_canvas(void)
{
    CHECK(nk_system_begin_frame(window));
    nk_style_push_style_item(ctx, &ctx->style.window.fixed_background,
        nk_style_item_color(nk_rgba(0, 0, 0, 0)));
    nk_begin(ctx, "canvas", nk_rect(0, 0, WIDTH, HEIGHT),
        NK_WINDOW_NO_SCROLLBAR);
    return nk_window_get_canvas(ctx);
}

static void
end_canvas(void)
{
    nk_end(ctx);
    nk_style_pop_style_item(ctx);
}

/* ------------------------------------------------------------------ tests */

static void
build_widgets(void)
{
    static float number = 0.4f;
    static nk_size progress = 40;
    static int choice = 1;
    static nk_bool on = 1;
    static struct nk_colorf color = {0.9f, 0.4f, 0.1f, 1.0f};
    int i;
    if (nk_begin(ctx, "Widgets", nk_rect(20, 20, 280, 430), NK_WINDOW_BORDER |
        NK_WINDOW_TITLE | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE)) {
        nk_layout_row_dynamic(ctx, 26, 2);
        nk_button_label(ctx, "Button");
        nk_checkbox_label(ctx, "Check", &on);
        if (nk_option_label(ctx, "one", choice == 0)) choice = 0;
        if (nk_option_label(ctx, "two", choice == 1)) choice = 1;
        nk_slider_float(ctx, 0, &number, 1, 0.01f);
        nk_progress(ctx, &progress, 100, 1);
        nk_layout_row_dynamic(ctx, 150, 1);
        color = nk_color_picker(ctx, color, NK_RGBA);
        nk_layout_row_dynamic(ctx, 20, 1);
        for (i = 0; i < 20; ++i) nk_labelf(ctx, NK_TEXT_LEFT, "line %d", i);
    }
    nk_end(ctx);
}

static void
test_widgets(void)
{
    CHECK(nk_system_begin_frame(window));
    build_widgets();
    draw_both(0, 0);
    compare("widgets");
    draw_both(15, 10); /* a surface that does not begin at the corner */
    compare("moved");
    end_frame();
}

/* Left out is what neuklear.h itself does in another way for a graphics card:
 * a thick border lies half outside, and four different colours are blended in
 * two triangles. */
static void
test_shapes(void)
{
    const float corners[] = {330, 30, 420, 60, 390, 140, 340, 120};
    const struct nk_user_font *font = ctx->style.font;
    struct nk_command_buffer *b = begin_canvas();
    nk_fill_rect(b, nk_rect(20, 20, 120, 70), 12, nk_rgb(200, 60, 60));
    nk_stroke_rect(b, nk_rect(20, 110, 120, 70), 8, 1, nk_rgb(240, 220, 60));
    nk_fill_circle(b, nk_rect(170, 20, 120, 120), nk_rgba(60, 200, 90, 128));
    nk_stroke_circle(b, nk_rect(170, 160, 90, 90), 1, nk_rgb(255, 255, 255));
    nk_fill_polygon(b, corners, 4, nk_rgb(90, 90, 230));
    nk_stroke_polygon(b, corners, 4, 2, nk_rgb(255, 255, 255));
    nk_stroke_line(b, 20, 300, 300, 260, 1, nk_rgb(255, 255, 255));
    nk_stroke_curve(b, 20, 330, 120, 250, 220, 450, 320, 330, 3,
        nk_rgb(255, 128, 0));
    nk_fill_arc(b, 400, 240, 60, 0, 2, nk_rgb(0, 200, 200));
    nk_fill_triangle(b, 480, 40, 600, 60, 520, 160, nk_rgb(220, 120, 220));
    nk_fill_rect_multi_color(b, nk_rect(480, 200, 130, 100), nk_rgb(255, 0, 0),
        nk_rgb(0, 0, 255), nk_rgb(0, 0, 255), nk_rgb(255, 0, 0));
    nk_draw_text(b, nk_rect(20, 400, 300, 20), "Plain text", 10, font,
        nk_rgba(0, 0, 0, 0), nk_rgb(255, 255, 255));
    nk_draw_text_turned(b, nk_rect(350, 340, 20, 120), "Turned", 6, font,
        nk_rgba(0, 0, 0, 0), nk_rgb(255, 255, 255), NK_TEXT_UPWARD);
    end_canvas();
    draw_both(0, 0);
    compare("shapes");
    end_frame();
}

static int
count_textures(void)
{
    const struct nkp_texture *t = window_card()->textures;
    int count = 0;
    for (; t; t = t->next) ++count;
    return count;
}

/* New pixels in every frame, as for the picture of a game. */
static void
test_changing_image(void)
{
    enum { W = 1280, H = 720, FRAMES = 30 };
    static nk_byte rgba[W * H * 4], part[40 * 40 * 4];
    struct nk_image image;
    nk_handle name = nk_handle_ptr(0);
    double time = 0;
    int i, count = 0;
    memset(rgba, 255, sizeof(rgba));
    image = nk_system_add_image(window, rgba, W, H);
    for (i = 0; i < FRAMES; ++i) {
        struct nk_command_buffer *b;
        const unsigned want = i % 2 ? 0xFF0000 : 0x0000FF;
        double start;
        nk_size n;
        for (n = 0; n < sizeof(rgba); n += 4) {
            rgba[n] = (nk_byte)(i % 2 ? 255 : 0); rgba[n+1] = 0;
            rgba[n+2] = (nk_byte)(i % 2 ? 0 : 255);
        }
        start = nk_system_time();
        CHECK(nk_system_update_image(window, image, rgba, 0, 0, W, H));
        time += nk_system_time() - start;
        b = begin_canvas();
        /* twice: it is copied to the card only once */
        nk_draw_image(b, nk_rect(20, 20, 160, 90), &image, nk_white);
        nk_draw_image(b, nk_rect(200, 20, 160, 90), &image, nk_white);
        end_canvas();
        start = nk_system_time();
        nkp_card_draw_surface(window->renderer, window->gui, 0, by_card, WIDTH, HEIGHT,
            WIDTH * 4, 0, 0, nk_rgb(BACK_R, BACK_G, BACK_B));
        time += nk_system_time() - start;
        CHECK((unsigned)at(by_card, 100, 60) == want && (unsigned)at(by_card, 300, 60) == want);
        /* it stays the same one, with new pixels */
        if (!i) { count = count_textures(); name = window_card()->textures->name; }
        CHECK(count_textures() == count);
        CHECK(window_card()->textures->name.ptr == name.ptr);
        end_frame();
    }
    printf("  changing %d x %d: %.2f ms a frame\n", (int)W, (int)H, time * 1000 / FRAMES);

    /* a part of it */
    for (i = 0; i < (int)sizeof(part); i += 4) {
        part[i] = 0; part[i+1] = part[i+3] = 255; part[i+2] = 0;
    }
    CHECK(nk_system_update_image(window, image, part, W - 40, H - 40, 40, 40));
    CHECK(!nk_system_update_image(window, image, part, W - 39, H - 40, 40, 40));
    {
        struct nk_command_buffer *b = begin_canvas();
        const struct nk_image corner = nk_subimage_ptr(image.handle.ptr, W, H,
            nk_rect(W - 80, H - 80, 80, 80));
        nk_draw_image(b, nk_rect(20, 20, 80, 80), &corner, nk_white);
        end_canvas();
        draw_both(0, 0);
        CHECK(at(by_card, 80, 80) == 0x00FF00 && at(by_card, 40, 40) == 0xFF0000);
        CHECK(at(by_card, 80, 40) == 0xFF0000);
        end_frame();
    }
    nk_system_remove_image(window, image);
}

/* The smaller copies are made only when somebody needs them: a changed picture is
 * shown in its own size first, then reduced, then both ways, also half transparent. */
static void
test_changing_sizes(void)
{
    enum { W = 200, H = 120, FRAMES = 12 };
    static nk_byte rgba[W * H * 4];
    struct nk_image image;
    int i, n;
    memset(rgba, 255, sizeof(rgba));
    image = nk_system_add_image(window, rgba, W, H);
    for (i = 0; i < FRAMES; ++i) {
        struct nk_command_buffer *b;
        if (i % 3 != 1) { /* in between the old pixels are shown in another size */
            for (n = 0; n < W * H; ++n) {
                rgba[n*4] = (nk_byte)(i * 20);
                rgba[n*4+1] = (nk_byte)(n % W);
                rgba[n*4+2] = (nk_byte)(255 - i * 20);
                rgba[n*4+3] = (nk_byte)(i < FRAMES / 2 ? 255 : 100 + n / W);
            }
            CHECK(nk_system_update_image(window, image, rgba, 0, 0, W, H));
        }
        b = begin_canvas();
        if (i % 3 != 1) nk_draw_image(b, nk_rect(20, 20, W, H), &image, nk_white);
        if (i % 3 != 0) nk_draw_image(b, nk_rect(300, 20, W / 4, H / 4), &image, nk_white);
        end_canvas();
        draw_both(0, 0);
        compare("changing sizes");
        end_frame();
    }
    way->check();
    nk_system_remove_image(window, image);
}

/* Two pictures with the same pixels in one view, one of them sharp. */
static void
test_sharp_image(void)
{
    enum { SIDE = 8, ZOOM = 25 };
    nk_byte rgba[SIDE * SIDE * 4];
    struct nk_image smooth, sharp;
    struct nk_command_buffer *b;
    int i, x, y, turn, mixed;
    for (i = 0; i < SIDE * SIDE; ++i) {
        const int is_light = (i % SIDE + i / SIDE) % 2;
        rgba[i*4] = (nk_byte)(is_light ? 255 : 0);
        rgba[i*4+1] = (nk_byte)(i % SIDE * 30);
        rgba[i*4+2] = (nk_byte)(i / SIDE * 30);
        rgba[i*4+3] = 255;
    }
    smooth = nk_system_add_image(window, rgba, SIDE, SIDE);
    sharp = nk_system_add_image(window, rgba, SIDE, SIDE);
    for (turn = 0; turn < 2; ++turn) { /* and the other way round */
        nk_system_sharpen_image(window, sharp, !turn);
        nk_system_sharpen_image(window, smooth, turn);
        b = begin_canvas();
        nk_draw_image(b, nk_rect(20, 20, SIDE * ZOOM, SIDE * ZOOM), &smooth, nk_white);
        nk_draw_image(b, nk_rect(240, 20, SIDE * ZOOM, SIDE * ZOOM), &sharp, nk_white);
        nk_draw_image(b, nk_rect(20, 240, SIDE * ZOOM, SIDE * ZOOM), &smooth, nk_white);
        nk_draw_image(b, nk_rect(460, 20, 5, 5), &sharp, nk_white); /* smaller */
        end_canvas();
        draw_both(0, 0);
        compare(turn ? "sharp the other way round" : "sharp");
        for (i = 0; i < 2; ++i) {
            const int left = i ? 240 : 20;
            for (mixed = 0, y = 0; y < SIDE * ZOOM; ++y)
            for (x = 0; x < SIDE * ZOOM; ++x) {
                const nk_byte *p = rgba + (y / ZOOM * SIDE + x / ZOOM) * 4;
                mixed += !is_near(at(by_card, left + x, 20 + y),
                    (nk_uint)p[0] << 16 | (nk_uint)p[1] << 8 | p[2], 1);
            }
            CHECK(i != turn ? !mixed : mixed > SIDE * ZOOM * ZOOM);
        }
        end_frame();
    }
    way->check();
    nk_system_remove_image(window, smooth);
    nk_system_remove_image(window, sharp);
}

static void
test_images(void)
{
    static nk_byte rgba[64 * 64 * 4], other[64 * 64 * 4];
    struct nk_image image, second;
    struct nk_command_buffer *b;
    int i;
    for (i = 0; i < 64 * 64; ++i) {
        const int is_inside = i % 64 >= 16 && i % 64 < 48;
        rgba[i*4] = (nk_byte)(i < 32 * 64 ? 255 : 0); /* the upper half red */
        rgba[i*4+1] = (nk_byte)(i < 32 * 64 ? 0 : 255);
        rgba[i*4+2] = 0;
        rgba[i*4+3] = (nk_byte)(is_inside ? 255 : 0);
        other[i*4] = other[i*4+1] = 0;
        other[i*4+2] = other[i*4+3] = 255;
    }
    image = nk_system_add_image(window, rgba, 64, 64);
    b = begin_canvas();
    nk_draw_image(b, nk_rect(20, 20, 200, 200), &image, nk_white);
    nk_draw_image(b, nk_rect(240, 20, 20, 20), &image, nk_white);
    nk_draw_image(b, nk_rect(300, 20, 64, 64), &image, nk_rgba(255, 255, 255, 128));
    end_canvas();
    draw_both(0, 0);
    compare("images");
    CHECK(at(by_card, 120, 60) == 0xFF0000);
    CHECK(at(by_card, 120, 180) == 0x00FF00);
    CHECK(at(by_card, 30, 60) == 0x283C50); /* the transparent edge */
    end_frame();

    /* another picture, most likely at the address of the released one */
    nk_system_remove_image(window, image);
    second = nk_system_add_image(window, other, 64, 64);
    b = begin_canvas();
    nk_draw_image(b, nk_rect(20, 20, 200, 200), &second, nk_white);
    end_canvas();
    draw_both(0, 0);
    CHECK(at(by_card, 120, 60) == 0x0000FF);
    end_frame();
    nk_system_remove_image(window, second);

    test_changing_image();
    test_changing_sizes();
    test_sharp_image();

    /* a texture that belongs to the program */
    image = way->add_texture(rgba);
    b = begin_canvas();
    nk_draw_image(b, nk_rect(20, 20, 200, 200), &image, nk_white);
    end_canvas();
    nkp_card_draw_surface(window->renderer, window->gui, 0, by_card, WIDTH, HEIGHT,
        WIDTH * 4, 0, 0, nk_rgb(BACK_R, BACK_G, BACK_B));
    CHECK(at(by_card, 120, 60) == 0xFF0000);
    CHECK(at(by_card, 120, 180) == 0x00FF00);
    CHECK(at(by_card, 30, 60) == 0x283C50);
    end_frame();
    way->check();
    way->remove_texture(image);
}

static void
test_font_change(void)
{
    ctx->style.cursor_visible = nk_false;
    CHECK(nk_system_set_font(window, 0, 26));
    CHECK(!ctx->style.cursor_visible); /* it was hidden before */
    CHECK(nk_system_begin_frame(window));
    build_widgets();
    draw_both(0, 0);
    compare("font");
    end_frame();
    CHECK(nk_system_set_font(window, 0, 13));
}

/* Three fonts in one window, symbols of another one inside of a text, and more
 * letters than the first picture had. */
static void
test_fonts(void)
{
    static const nk_rune arrows[] = {0x2190, 0x2193, 0};
    static const char mono[] = "resource/CC0_fonts/Found/bedstead.ttf";
    struct nk_system_font list[4];
    struct nk_command_buffer *b;
    memset(list, 0, sizeof(list));
    list[0].height = 16;
    list[1].path = mono; list[1].height = 20;
    list[1].range = arrows; list[1].joins = nk_true;
    list[2].path = mono; list[2].height = 20;
    list[3].height = 60;
    CHECK(nk_system_set_fonts(window, list, 4));
    b = begin_canvas();
    nk_draw_text(b, nk_rect(20, 20, 400, 30), "Text \xE2\x86\x90 \xE2\x86\x92", 12,
        nk_system_get_font(window, 0), nk_rgba(0, 0, 0, 0), nk_white);
    nk_draw_text(b, nk_rect(20, 60, 400, 30), "int main(void)", 14,
        nk_system_get_font(window, 2), nk_rgba(0, 0, 0, 0), nk_white);
    nk_draw_text(b, nk_rect(20, 120, 400, 70), "Large", 5,
        nk_system_get_font(window, 3), nk_rgba(0, 0, 0, 0), nk_white);
    end_canvas();
    draw_both(0, 0);
    compare("fonts");
    end_frame();
    list[2].path = "no such file";
    CHECK(!nk_system_set_fonts(window, list, 4));
    CHECK(nk_system_get_font(window, 3)->height == 60);
    CHECK(nk_system_set_font(window, 0, 13));
    CHECK(!nk_system_get_font(window, 1));
}

/* More than 16 bits can count. */
static void
test_many(void)
{
    struct nk_command_buffer *b = begin_canvas();
    int i;
    for (i = 0; i < 30000; ++i)
        nk_fill_rect(b, nk_rect((float)(i % 200) * 3, (float)(i / 200) * 3, 2, 2),
            0, nk_rgb(i % 256, i / 256, 200));
    end_canvas();
    draw_both(0, 0);
    compare("many");
    end_frame();
}

/* What the user sees: over the picture of the program. */
static void
test_window(void)
{
    const struct nkp_card_calls *call = window_card()->call;
    enum { FRAMES = 100 };
    double start, processor, card, copy;
    struct nkp_view view;
    int i;
    CHECK(nk_system_begin_frame(window));
    build_widgets();
    nk_software_draw_surface(window->gui, 0, by_processor, WIDTH, HEIGHT,
        WIDTH * 4, 0, 0, nk_rgb(BACK_R, BACK_G, BACK_B));
    way->fill();
    memset(&view, 0, sizeof(view));
    view.width = WIDTH;
    view.height = HEIGHT;
    CHECK(nkp_draw_view(window_card(), window->gui, &view, nk_rgba(0, 0, 0, 0),
        0, 0));
    way->read(by_card);
    compare("window");

    start = nk_system_time();
    for (i = 0; i < FRAMES; ++i)
        nk_software_draw_surface(window->gui, 0, by_card, WIDTH, HEIGHT,
            WIDTH * 4, 0, 0, nk_rgb(BACK_R, BACK_G, BACK_B));
    processor = nk_system_time() - start;
    start = nk_system_time();
    for (i = 0; i < FRAMES; ++i)
        nkp_card_draw_surface(window->renderer, window->gui, 0, by_card, WIDTH,
            HEIGHT, WIDTH * 4, 0, 0, nk_rgb(BACK_R, BACK_G, BACK_B));
    copy = nk_system_time() - start;
    call->show(window_card());
    start = nk_system_time();
    for (i = 0; i < FRAMES; ++i) {
        call->begin(window_card(), WIDTH, HEIGHT);
        nkp_draw_view(window_card(), window->gui, &view, nk_rgb(BACK_R, BACK_G,
            BACK_B), 0, 0);
        call->show(window_card());
    }
    card = nk_system_time() - start;
    printf("  one frame: processor %.3f ms, card %.3f ms with showing it, "
        "card and back into memory %.3f ms\n", processor * 1000 / FRAMES,
        card * 1000 / FRAMES, copy * 1000 / FRAMES);
    call->begin(window_card(), WIDTH, HEIGHT);
    end_frame();
    way->check();
}

/* The window gets another size, and frames are left without their end. */
static void
test_resize(void)
{
    static const int sizes[][2] = {{300, 200}, {700, 500}, {WIDTH, HEIGHT}};
    int i;
    for (i = 0; i < 3; ++i) {
        struct nkp_card *card = window_card();
        CHECK(nk_system_begin_frame(window));
        card->call->begin(card, sizes[i][0], sizes[i][1]);
        way->fill();
        card->call->show(card);
        way->check();
    }
    CHECK(nk_system_begin_frame(window));
    CHECK(nk_system_begin_frame(window));
    build_widgets();
    draw_both(0, 0);
    compare("resized");
    end_frame();
    way->check();
}

#include "test_graphics_drag.h"
#include "test_graphics_gl.h"
#ifdef _WIN32
#include "test_graphics_d3d.h"
#endif
#ifdef TEST_VULKAN
#include "test_graphics_vk.h"
#endif

static const struct way *const ways[] = {
    &way_gl,
#if defined(_WIN32) && !defined(NK_TEST_ONLY_OPENGL)
    &way_d3d9, &way_d3d11, &way_d3d12,
#endif
#ifdef TEST_VULKAN
    &way_vk,
#endif
    0
};

static void
test_way(void)
{
    printf("%s\n", way->name);
    window = way->open();
    CHECK(window != 0);
    if (!window) return;
    ctx = nk_system_context(window);
    test_window();
    test_widgets();
    test_shapes();
    test_images();
    test_font_change();
    test_fonts();
    test_many();
    test_resize();
    test_drag();
    if (way->test_more) way->test_more();
    nk_system_close(window);
}

#ifdef _WIN32
#include "../hidden_desktop.h"
#include "../backends/opengl_probe.h"
#endif

int
main(int argc, char **argv)
{
    int i;
    if (argc > 1) save_as = argv[1];
#ifdef _WIN32
    if (!is_hidden()) return run_hidden();
#endif
    for (i = 0; ways[i]; ++i) {
        way = ways[i];
#ifdef _WIN32
        if (way == &way_gl) { /* Windows is asked, not Neuklear */
            const enum gl_probe answer = gl_probe(3, 2);
            if (answer == GL_PROBE_MISSING) continue;
            CHECK(answer == GL_PROBE_AVAILABLE);
        }
#endif
        test_way();
    }
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
