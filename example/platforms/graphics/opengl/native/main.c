/* A picture of your own, drawn with OpenGL, under the interface. The window and
 * its OpenGL context come from src/system/neuklear_system.h: no library, not
 * even a header of OpenGL is needed. */
#define _CRT_SECURE_NO_WARNINGS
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
/* These two let the graphics card draw the interface too. */
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_UINT_DRAW_INDEX
#define NK_IMPLEMENTATION
#define NK_SYSTEM_IMPLEMENTATION
#include "../../../../../neuklear.h"
#include "../../../../../src/system/neuklear_system.h"

#include "cube.c"

int main(void)
{
    struct nk_system *p = nk_system_open_gl("Neuklear and OpenGL", 800, 600, 3, 2);
    struct nk_context *ctx;
    struct cube cube;
    struct nk_colorf back = {0.10f, 0.18f, 0.24f, 1.0f};
    float speed = 1, turned = 0;
    if (!p) {
        fprintf(stderr, "There is no OpenGL 3.2 here.\n");
        return EXIT_FAILURE;
    }
    ctx = nk_system_context(p);
    if (!cube_create(&cube)) {
        nk_system_close(p);
        return EXIT_FAILURE;
    }

    while (nk_system_begin_frame(p)) {
        int width, height;
        nk_system_get_size(p, &width, &height);

        if (nk_begin(ctx, "Cube", nk_rect(30, 30, 230, 300), NK_WINDOW_BORDER |
            NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE | NK_WINDOW_TITLE)) {
            nk_layout_row_dynamic(ctx, 25, 1);
            nk_property_float(ctx, "Speed:", -5, &speed, 5, 0.1f, 0.02f);
            if (nk_button_label(ctx, "Stop")) speed = 0;
            nk_label(ctx, "Background:", NK_TEXT_LEFT);
            nk_layout_row_dynamic(ctx, 140, 1);
            back = nk_color_picker(ctx, back, NK_RGB);
        }
        nk_end(ctx);

        turned += speed * ctx->delta_time_seconds;
        cube_draw(&cube, width, height, turned, back);
        /* the interface goes over the cube, its own background is invisible */
        nk_system_end_frame(p, nk_rgba(0, 0, 0, 0));
    }
    cube_destroy(&cube);
    nk_system_close(p);
    return EXIT_SUCCESS;
}
