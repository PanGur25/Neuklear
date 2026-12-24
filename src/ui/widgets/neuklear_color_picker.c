#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ==============================================================
 *
 *                          COLOR PICKER
 *
 * ===============================================================*/
NK_LIB nk_bool
nk_color_picker_behavior(nk_flags *state,
    const struct nk_rect *bounds, const struct nk_rect *matrix,
    const struct nk_rect *hue_bar, const struct nk_rect *alpha_bar,
    struct nk_colorf *color, const struct nk_input *in)
{
    float hsva[4];
    nk_bool value_changed = 0;
    nk_bool hsv_changed = 0;

    NK_ASSERT(state);
    NK_ASSERT(matrix);
    NK_ASSERT(hue_bar);
    NK_ASSERT(color);

    /* color matrix */
    nk_colorf_hsva_fv(hsva, *color);
    if (nk_button_behavior(state, *matrix, in, NK_BUTTON_REPEATER)) {
        hsva[1] = NK_SATURATE((in->mouse.pos.x - matrix->x) / (matrix->w-1));
        hsva[2] = 1.0f - NK_SATURATE((in->mouse.pos.y - matrix->y) / (matrix->h-1));
        value_changed = hsv_changed = 1;
    }
    /* hue bar */
    if (nk_button_behavior(state, *hue_bar, in, NK_BUTTON_REPEATER)) {
        hsva[0] = NK_SATURATE((in->mouse.pos.y - hue_bar->y) / (hue_bar->h-1));
        value_changed = hsv_changed = 1;
    }
    /* alpha bar */
    if (alpha_bar) {
        if (nk_button_behavior(state, *alpha_bar, in, NK_BUTTON_REPEATER)) {
            hsva[3] = 1.0f - NK_SATURATE((in->mouse.pos.y - alpha_bar->y) / (alpha_bar->h-1));
            value_changed = 1;
        }
    }
    nk_widget_state_reset(state);
    if (hsv_changed) {
        *color = nk_hsva_colorfv(hsva);
        *state = NK_WIDGET_STATE_ACTIVE;
    }
    if (value_changed) {
        color->a = hsva[3];
        *state = NK_WIDGET_STATE_ACTIVE;
    }
    /* set color picker widget state */
    if (nk_input_is_mouse_hovering_rect(in, *bounds))
        *state = NK_WIDGET_STATE_HOVERED;
    if (*state & NK_WIDGET_STATE_HOVER && !nk_input_is_mouse_prev_hovering_rect(in, *bounds))
        *state |= NK_WIDGET_STATE_ENTERED;
    else if (nk_input_is_mouse_prev_hovering_rect(in, *bounds))
        *state |= NK_WIDGET_STATE_LEFT;
    return value_changed;
}
NK_LIB void
nk_draw_color_picker(struct nk_command_buffer *o, const struct nk_rect *matrix,
    const struct nk_rect *hue_bar, const struct nk_rect *alpha_bar,
    struct nk_colorf col)
{
    NK_STORAGE const struct nk_color black = {0,0,0,255};
    NK_STORAGE const struct nk_color white = {255, 255, 255, 255};
    NK_STORAGE const struct nk_color black_trans = {0,0,0,0};

    const float crosshair_size = 7.0f;
    struct nk_color temp;
    float hsva[4];
    float line_y;
    int i;

    NK_ASSERT(o);
    NK_ASSERT(matrix);
    NK_ASSERT(hue_bar);

    /* draw hue bar */
    nk_colorf_hsva_fv(hsva, col);
    for (i = 0; i < 6; ++i) {
        NK_GLOBAL const struct nk_color hue_colors[] = {
            {255, 0, 0, 255}, {255,255,0,255}, {0,255,0,255}, {0, 255,255,255},
            {0,0,255,255}, {255, 0, 255, 255}, {255, 0, 0, 255}
        };
        nk_fill_rect_multi_color(o,
            nk_rect(hue_bar->x, hue_bar->y + (float)i * (hue_bar->h/6.0f) + 0.5f,
                hue_bar->w, (hue_bar->h/6.0f) + 0.5f), hue_colors[i], hue_colors[i],
                hue_colors[i+1], hue_colors[i+1]);
    }
    line_y = (float)(int)(hue_bar->y + hsva[0] * matrix->h + 0.5f);
    nk_stroke_line(o, hue_bar->x-1, line_y, hue_bar->x + hue_bar->w + 2,
        line_y, 1, nk_rgb(255,255,255));

    /* draw alpha bar */
    if (alpha_bar) {
        float alpha = NK_SATURATE(col.a);
        line_y = (float)(int)(alpha_bar->y +  (1.0f - alpha) * matrix->h + 0.5f);

        nk_fill_rect_multi_color(o, *alpha_bar, white, white, black, black);
        nk_stroke_line(o, alpha_bar->x-1, line_y, alpha_bar->x + alpha_bar->w + 2,
            line_y, 1, nk_rgb(255,255,255));
    }

    /* draw color matrix */
    temp = nk_hsv_f(hsva[0], 1.0f, 1.0f);
    nk_fill_rect_multi_color(o, *matrix, white, temp, temp, white);
    nk_fill_rect_multi_color(o, *matrix, black_trans, black_trans, black, black);

    /* draw cross-hair */
    {struct nk_vec2 p; float S = hsva[1]; float V = hsva[2];
    p.x = (float)(int)(matrix->x + S * matrix->w);
    p.y = (float)(int)(matrix->y + (1.0f - V) * matrix->h);
    nk_stroke_line(o, p.x - crosshair_size, p.y, p.x-2, p.y, 1.0f, white);
    nk_stroke_line(o, p.x + crosshair_size + 1, p.y, p.x+3, p.y, 1.0f, white);
    nk_stroke_line(o, p.x, p.y + crosshair_size + 1, p.x, p.y+3, 1.0f, white);
    nk_stroke_line(o, p.x, p.y - crosshair_size, p.x, p.y-2, 1.0f, white);}
}
struct nk_color_picker_parts { struct nk_rect whole, matrix, hue, alpha; };
NK_INTERN struct nk_color_picker_parts
nk_color_picker_divide(struct nk_rect bounds, struct nk_vec2 padding, float bar_w)
{
    struct nk_color_picker_parts p;
    bounds.x += padding.x;
    bounds.y += padding.x;
    bounds.w -= 2 * padding.x;
    bounds.h -= 2 * padding.y;
    p.whole = bounds;

    p.matrix.x = bounds.x;
    p.matrix.y = bounds.y;
    p.matrix.h = bounds.h;
    p.matrix.w = bounds.w - (3 * padding.x + 2 * bar_w);

    p.hue.w = bar_w;
    p.hue.y = bounds.y;
    p.hue.h = p.matrix.h;
    p.hue.x = p.matrix.x + p.matrix.w + padding.x;

    p.alpha.x = p.hue.x + p.hue.w + padding.x;
    p.alpha.y = bounds.y;
    p.alpha.w = bar_w;
    p.alpha.h = p.matrix.h;
    return p;
}
NK_LIB nk_bool
nk_do_color_picker(nk_flags *state,
    struct nk_command_buffer *out, struct nk_colorf *col,
    enum nk_color_format fmt, struct nk_rect bounds,
    struct nk_vec2 padding, const struct nk_input *in,
    const struct nk_user_font *font)
{
    int ret = 0;
    struct nk_color_picker_parts p;

    NK_ASSERT(out);
    NK_ASSERT(col);
    NK_ASSERT(state);
    NK_ASSERT(font);
    if (!out || !col || !state || !font)
        return ret;

    p = nk_color_picker_divide(bounds, padding, font->height);
    ret = nk_color_picker_behavior(state, &p.whole, &p.matrix, &p.hue,
        (fmt == NK_RGBA) ? &p.alpha:0, col, in);
    nk_draw_color_picker(out, &p.matrix, &p.hue, (fmt == NK_RGBA) ? &p.alpha:0, *col);
    return ret;
}
/* Every part gets the focus for itself, see nk_focus_adjust. */
NK_INTERN nk_bool
nk_color_picker_focus(struct nk_context *ctx, struct nk_colorf *color,
    enum nk_color_format fmt, struct nk_rect bounds, enum nk_widget_layout_states state)
{
    const float step = 0.02f;
    /* black and white would forget the rest of the color */
    const float least = 0.001f;
    const struct nk_color_picker_parts p =
        nk_color_picker_divide(bounds, nk_vec2(0,0), ctx->style.font->height);
    struct nk_rect parts[3];
    const int count = fmt == NK_RGBA ? 3 : 2;
    const nk_hash id = nk_item_data(ctx, "#color", 6);
    const nk_bool named = ctx->item_named;
    nk_bool changed = nk_false, here = nk_false;
    int i, x, y;
    parts[0] = p.matrix;
    parts[1] = p.hue;
    parts[2] = p.alpha;
    for (i = 0; i < count; ++i) {
        const nk_hash part = i ? nk_murmur_hash(&i, (int)sizeof(i), id) : id;
        nk_bool pressed;
        ctx->item_named = named;
        pressed = nk_focus_item(ctx, part, parts[i], state);
        nk_focus_adjust(ctx, pressed, &x, &y);
        here |= ctx->focus.here;
        if (i ? !y : !x && !y) continue;
        changed = nk_true;
        if (i == 2) color->a = NK_SATURATE(color->a - (float)y * step);
        else {
            const float alpha = color->a;
            float hsva[4];
            nk_colorf_hsva_fv(hsva, *color);
            if (i == 1) { /* around the circle of colors */
                hsva[0] += (float)y * step;
                if (hsva[0] < 0) hsva[0] += 1;
                if (hsva[0] >= 1) hsva[0] -= 1;
            } else {
                hsva[1] += (float)x * step;
                hsva[2] -= (float)y * step;
            }
            hsva[1] = NK_CLAMP(least, hsva[1], 1.0f);
            hsva[2] = NK_CLAMP(least, hsva[2], 1.0f);
            *color = nk_hsva_colorfv(hsva);
            color->a = alpha;
        }
    }
    ctx->focus.here = here;
    return changed;
}
NK_API nk_bool
nk_color_pick(struct nk_context * ctx, struct nk_colorf *color,
    enum nk_color_format fmt)
{
    struct nk_window *win;
    struct nk_panel *layout;
    const struct nk_style *config;
    const struct nk_input *in;

    enum nk_widget_layout_states state;
    struct nk_rect bounds;
    struct nk_colorf old;
    nk_bool changed;

    NK_ASSERT(ctx);
    NK_ASSERT(color);
    NK_ASSERT(ctx->current);
    NK_ASSERT(ctx->current->layout);
    if (!ctx || !ctx->current || !ctx->current->layout || !color)
        return 0;

    win = ctx->current;
    config = &ctx->style;
    layout = win->layout;
    state = nk_widget(&bounds, ctx);
    old = *color;
    changed = nk_color_picker_focus(ctx, color, fmt, bounds, state);
    if (!state) {
        nk_edit_watch_mouse(ctx, changed, bounds);
        return changed;
    }
    in = (state == NK_WIDGET_ROM || state == NK_WIDGET_DISABLED || layout->flags & NK_WINDOW_ROM) ? 0 : &ctx->input;
    if (nk_do_color_picker(&ctx->last_widget_state, &win->buffer, color, fmt, bounds,
            nk_vec2(0,0), in, config->font)) changed = nk_true;
    nk_edit_watch_mouse(ctx, changed && (old.r != color->r || old.g != color->g ||
        old.b != color->b || old.a != color->a), bounds);
    return changed;
}
NK_API struct nk_colorf
nk_color_picker(struct nk_context *ctx, struct nk_colorf color,
    enum nk_color_format fmt)
{
    nk_color_pick(ctx, &color, fmt);
    return color;
}
