/*
 * Color row: a color as four numbers with a sample and a name, all in one row. Good
 * for a long list of colors.
 *
 * Define the implementation in one .c file only:
 *
 *     #include "neuklear.h"
 *     #define NK_COLOR_ROW_IMPLEMENTATION
 *     #include "nk_color_row.h"
 *
 * Then between nk_begin() and nk_end():
 *
 *     if (nk_color_row(ctx, "Background", &color)) redraw();
 *
 * Red, green, blue and opacity are dragged with the mouse, or typed after a click. A
 * click on the sample opens a color picker. Behind a color that is not opaque there
 * are squares.
 */
#ifndef NK_COLOR_ROW_H_
#define NK_COLOR_ROW_H_

#ifdef __cplusplus
extern "C" {
#endif

/* Makes a row of its own. Returns nk_true when the color has changed. */
NK_API nk_bool nk_color_row(struct nk_context*, const char *name, struct nk_color*);

#ifdef __cplusplus
}
#endif

#endif /* NK_COLOR_ROW_H_ */

#if defined(NK_COLOR_ROW_IMPLEMENTATION) && !defined(NK_COLOR_ROW_IMPLEMENTED_)
#define NK_COLOR_ROW_IMPLEMENTED_

static void
nkcr_sample(struct nk_command_buffer *canvas, struct nk_rect r, struct nk_color color)
{
    if (color.a < 255) {
        const float w = r.w / 4, h = r.h / 4;
        int i;
        nk_fill_rect(canvas, r, 0, nk_rgb(150, 150, 150));
        for (i = 0; i < 16; ++i)
            if ((i + i / 4) % 2) nk_fill_rect(canvas, nk_rect(r.x + (float)(i % 4) * w,
                r.y + (float)(i / 4) * h, w, h), 0, nk_rgb(90, 90, 90));
    }
    nk_fill_rect(canvas, r, 0, color);
}

NK_API nk_bool
nk_color_row(struct nk_context *ctx, const char *name, struct nk_color *color)
{
    static const float widths[] = {0.16f, 0.16f, 0.16f, 0.16f, 0.06f, 0.29f};
    const struct nk_color old = *color;
    const float height = ctx->style.font->height + 8;
    struct nk_color marks[4];
    int values[4], i;
    marks[0] = nk_rgb(220, 30, 30);
    marks[1] = nk_rgb(30, 200, 30);
    marks[2] = nk_rgb(40, 40, 220);
    marks[3] = nk_rgb(150, 150, 150);
    values[0] = color->r;
    values[1] = color->g;
    values[2] = color->b;
    values[3] = color->a;

    nk_id_push(ctx, name);
    nk_layout_row(ctx, NK_DYNAMIC, height, 6, widths);
    for (i = 0; i < 4; ++i) {
        const struct nk_rect r = nk_widget_bounds(ctx);
        nk_property_int(ctx, "#", 0, &values[i], 255, 1, 1);
        nk_fill_rect(nk_window_get_canvas(ctx), nk_rect(r.x, r.y, 3, r.h), 0, marks[i]);
    }
    color->r = (nk_byte)values[0];
    color->g = (nk_byte)values[1];
    color->b = (nk_byte)values[2];
    color->a = (nk_byte)values[3];
    {
        const struct nk_rect r = nk_widget_bounds(ctx);
        const nk_bool open = nk_combo_begin_color(ctx, *color, nk_vec2(220, 200));
        if (open) {
            struct nk_colorf picked = nk_color_cf(*color);
            nk_layout_row_dynamic(ctx, 180, 1);
            if (nk_color_pick(ctx, &picked, NK_RGBA)) *color = nk_rgba_cf(picked);
            nk_combo_end(ctx);
        }
        nkcr_sample(nk_window_get_canvas(ctx), r, *color);
    }
    nk_label(ctx, name, NK_TEXT_LEFT);
    nk_id_pop(ctx);
    return old.r != color->r || old.g != color->g || old.b != color->b || old.a != color->a;
}

#endif /* NK_COLOR_ROW_IMPLEMENTATION */
