/*
 * Zoom slider: a bar that chooses the visible part of something long, for example of
 * a picture, a timeline or a map.
 *
 * Define the implementation in one .c file only:
 *
 *     #include "neuklear.h"
 *     #define NK_ZOOM_SLIDER_IMPLEMENTATION
 *     #include "nk_zoom_slider.h"
 *
 *     struct nk_zoom_slider part;
 *     nk_zoom_slider_init(&part);
 *
 * Then every frame, as a widget in a row of your layout:
 *
 *     if (nk_zoom_slider_horizontal(ctx, &part))
 *         show_from_to(part.begin * length, part.end * length);
 *
 * The two ends are dragged to see more or less, the middle to move the part. A click
 * beside it brings the middle there, a double click shows everything.
 *
 * Without a mouse: Enter, then the arrows along the bar move the part, the other two
 * make it smaller or larger; Enter or Escape ends that.
 */
#ifndef NK_ZOOM_SLIDER_H_
#define NK_ZOOM_SLIDER_H_

#ifdef __cplusplus
extern "C" {
#endif

struct nk_zoom_slider {
    float begin, end; /* the visible part, 0 to 1 */
    float smallest;   /* it cannot get smaller than this */

    /* private */
    int held; /* what the mouse has, see enum nkzs_part */
    float held_at, held_begin, held_end;
};

/* Everything is visible. */
NK_API void nk_zoom_slider_init(struct nk_zoom_slider*);
/* Shows a part of this size; it stays between 0 and 1. */
NK_API void nk_zoom_slider_move(struct nk_zoom_slider*, float begin, float size);

/* Both return nk_true when the part has changed. In the vertical one 0 is on top. */
NK_API nk_bool nk_zoom_slider_horizontal(struct nk_context*, struct nk_zoom_slider*);
NK_API nk_bool nk_zoom_slider_vertical(struct nk_context*, struct nk_zoom_slider*);

#ifdef __cplusplus
}
#endif

#endif /* NK_ZOOM_SLIDER_H_ */

#if defined(NK_ZOOM_SLIDER_IMPLEMENTATION) && !defined(NK_ZOOM_SLIDER_IMPLEMENTED_)
#define NK_ZOOM_SLIDER_IMPLEMENTED_

enum nkzs_part {NKZS_NOTHING, NKZS_BEGIN, NKZS_END, NKZS_MIDDLE};

NK_API void
nk_zoom_slider_init(struct nk_zoom_slider *s)
{
    s->begin = 0;
    s->end = 1;
    s->smallest = 0.01f;
    s->held = NKZS_NOTHING;
    s->held_at = s->held_begin = s->held_end = 0;
}

/* The size stays as it is, also at the ends of the bar. */
NK_API void
nk_zoom_slider_move(struct nk_zoom_slider *s, float begin, float size)
{
    size = NK_CLAMP(s->smallest, size, 1.0f);
    s->begin = NK_CLAMP(0.0f, begin, 1.0f - size);
    s->end = s->begin + size;
}

/* "at" is where the mouse is on the bar, 0 to 1. */
static void
nkzs_drag(struct nk_zoom_slider *s, float at)
{
    const float moved = at - s->held_at;
    switch (s->held) {
    case NKZS_BEGIN:
        s->begin = NK_CLAMP(0.0f, s->held_begin + moved, s->end - s->smallest);
        break;
    case NKZS_END:
        s->end = NK_CLAMP(s->begin + s->smallest, s->held_end + moved, 1.0f);
        break;
    default:
        nk_zoom_slider_move(s, s->held_begin + moved, s->held_end - s->held_begin);
        break;
    }
}

static struct nk_rect
nkzs_piece(struct nk_rect bar, nk_bool vertical, float from, float length)
{
    return vertical ? nk_rect(bar.x, bar.y + from, bar.w, length) :
        nk_rect(bar.x + from, bar.y, length, bar.h);
}

static void
nkzs_draw(struct nk_context *ctx, const struct nk_zoom_slider *s, struct nk_rect bar,
    nk_bool vertical, float grip, float room, int hovered)
{
    const struct nk_style_slider *style = &ctx->style.slider;
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    const float begin = grip + s->begin * room, end = grip + s->end * room;
    struct nk_color middle = hovered == NKZS_MIDDLE ? style->bar_hover : style->bar_filled;
    const struct nk_color line = ctx->style.text.color;
    struct nk_rect r;
    int i;
    nk_fill_rect(canvas, bar, grip * 0.3f, style->bar_normal);
    middle.a = (nk_byte)(middle.a / 3);
    nk_fill_rect(canvas, nkzs_piece(bar, vertical, begin, end - begin), 0, middle);
    nk_fill_rect(canvas, nkzs_piece(bar, vertical, begin - grip, grip), grip * 0.4f,
        hovered == NKZS_BEGIN ? style->bar_active : style->bar_filled);
    nk_fill_rect(canvas, nkzs_piece(bar, vertical, end, grip), grip * 0.4f,
        hovered == NKZS_END ? style->bar_active : style->bar_filled);

    /* three lines where the part can be taken */
    if (end - begin < grip) return;
    r = nkzs_piece(bar, vertical, (begin + end) * 0.5f - grip * 0.35f, grip * 0.7f);
    for (i = 0; i < 3; ++i) {
        const float along = (float)i * 0.5f;
        if (vertical) nk_stroke_line(canvas, r.x + r.w * 0.2f, r.y + r.h * along,
            r.x + r.w * 0.8f, r.y + r.h * along, 1, line);
        else nk_stroke_line(canvas, r.x + r.w * along, r.y + r.h * 0.2f,
            r.x + r.w * along, r.y + r.h * 0.8f, 1, line);
    }
}

static nk_bool
nkzs_show(struct nk_context *ctx, struct nk_zoom_slider *s, nk_bool vertical)
{
    const struct nk_input *in = &ctx->input;
    const float old_begin = s->begin, old_end = s->end;
    struct nk_rect bar;
    const enum nk_widget_layout_states state = nk_widget(&bar, ctx);
    const nk_bool usable = state == NK_WIDGET_VALID &&
        !(nk_window_get_panel(ctx)->flags & NK_WINDOW_ROM);
    float grip, room, at;
    int x, y, hovered = NKZS_NOTHING;

    nk_focus_adjust(ctx, nk_focus_widget(ctx, vertical ? "zoom |" : "zoom -", bar, state),
        &x, &y);
    if (x || y) {
        const int along = vertical ? y : x, across = vertical ? x : y;
        const float size = s->end - s->begin;
        if (along) nk_zoom_slider_move(s, s->begin + (float)along * size * 0.1f, size);
        else nk_zoom_slider_move(s, s->begin + (float)across * size * 0.05f,
            size * (across > 0 ? 0.9f : 1 / 0.9f));
    }
    if (state == NK_WIDGET_INVALID || state == NK_WIDGET_DISABLED) s->held = NKZS_NOTHING;
    if (state == NK_WIDGET_INVALID) return s->begin != old_begin || s->end != old_end;

    grip = NK_MIN(vertical ? bar.w : bar.h, (vertical ? bar.h : bar.w) * 0.25f);
    room = NK_MAX((vertical ? bar.h : bar.w) - 2 * grip, 1.0f);
    at = ((vertical ? in->mouse.pos.y - bar.y : in->mouse.pos.x - bar.x) - grip) / room;
    if (s->held && !nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) s->held = NKZS_NOTHING;
    if (s->held) {
        nkzs_drag(s, at);
        hovered = s->held;
    } else if (usable) {
        hovered = at < s->begin - grip / room || at > s->end + grip / room ? NKZS_NOTHING :
            at < s->begin ? NKZS_BEGIN : at > s->end ? NKZS_END : NKZS_MIDDLE;
        if (hovered == NKZS_MIDDLE && nk_input_is_mouse_pressed(in, NK_BUTTON_DOUBLE)) {
            s->begin = 0;
            s->end = 1;
        } else if (nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
            const float size = s->end - s->begin;
            if (!hovered) nk_zoom_slider_move(s, at - size * 0.5f, size);
            s->held = hovered ? hovered : NKZS_MIDDLE;
            s->held_at = at;
            s->held_begin = s->begin;
            s->held_end = s->end;
        }
    }
    nkzs_draw(ctx, s, bar, vertical, grip, room, hovered);
    return s->begin != old_begin || s->end != old_end;
}

NK_API nk_bool
nk_zoom_slider_horizontal(struct nk_context *ctx, struct nk_zoom_slider *s)
{
    return nkzs_show(ctx, s, nk_false);
}

NK_API nk_bool
nk_zoom_slider_vertical(struct nk_context *ctx, struct nk_zoom_slider *s)
{
    return nkzs_show(ctx, s, nk_true);
}

#endif /* NK_ZOOM_SLIDER_IMPLEMENTATION */
