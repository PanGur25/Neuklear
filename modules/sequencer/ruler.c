/* Where the frames are on the screen, and the ruler above the rows. */

enum nksq_hold {
    NKSQ_NOTHING, NKSQ_START, NKSQ_END, NKSQ_BAR, /* of an item */
    NKSQ_FRAME, NKSQ_VIEW
};

/* The part of the window with the time, the same for the ruler and all rows. */
struct nksq_time {
    float x, w;     /* on the screen */
    float first, scale; /* the frame at its left side, pixels for one frame */
};

static struct nksq_time
nksq_time(const struct nk_sequencer *s, float x, float w)
{
    const float all = (float)NK_MAX(s->frame_max - s->frame_min, 1);
    struct nksq_time t;
    t.x = x;
    t.w = NK_MAX(w, 1);
    t.first = (float)s->frame_min + s->view.begin * all;
    t.scale = t.w / (NK_MAX(s->view.end - s->view.begin, 1e-6f) * all);
    return t;
}

static float
nksq_x(const struct nksq_time *t, float frame)
{
    /* the commands for drawing have only short numbers */
    const float x = (frame - t->first) * t->scale;
    return t->x + NK_CLAMP(-4000.0f, x, 12000.0f);
}

static float
nksq_frame_at(const struct nksq_time *t, float x)
{
    return t->first + (x - t->x) / t->scale;
}

static int
nksq_round(float value)
{
    return (int)floor(value + 0.5f);
}

static struct nk_color
nksq_faint(const struct nk_context *ctx, int opacity)
{
    struct nk_color color = ctx->style.text.color;
    color.a = (nk_byte)opacity;
    return color;
}

/* Everything is cut off at the sides of the time. Returns what has to be set again. */
static struct nk_rect
nksq_clip(struct nk_command_buffer *canvas, struct nk_rect r)
{
    const struct nk_rect old = canvas->clip;
    const float x = NK_MAX(old.x, r.x), y = NK_MAX(old.y, r.y);
    nk_push_scissor(canvas, nk_rect(x, y, NK_MAX(NK_MIN(old.x + old.w, r.x + r.w) - x, 0),
        NK_MAX(NK_MIN(old.y + old.h, r.y + r.h) - y, 0)));
    return old;
}

/* Frames between two lines that are at least so many pixels apart: 1, 2, 5, 10... */
static int
nksq_step(const struct nksq_time *t, float pixels)
{
    int step = 1;
    while (step < 100000000) {
        if ((float)step * t->scale >= pixels) break;
        if ((float)step * 2 * t->scale >= pixels) return step * 2;
        if ((float)step * 5 * t->scale >= pixels) return step * 5;
        step *= 10;
    }
    return step;
}

/* The first multiple of step that is seen. */
static int
nksq_first_line(const struct nksq_time *t, int step)
{
    return (int)ceil(t->first / (float)step) * step;
}

/* Upright lines through a row. */
static void
nksq_lines(struct nk_command_buffer *canvas, const struct nksq_time *t, struct nk_rect r,
    struct nk_color color)
{
    const int step = nksq_step(t, 18);
    int frame = nksq_first_line(t, step);
    for (; nksq_x(t, (float)frame) < t->x + t->w; frame += step) {
        const float x = nksq_x(t, (float)frame);
        nk_stroke_line(canvas, x, r.y, x, r.y + r.h, 1, color);
    }
}

/* Changes the frame, returns nk_true then. */
static nk_bool
nksq_ruler(struct nk_context *ctx, struct nk_sequencer *s, const struct nksq_time *t)
{
    const struct nk_input *in = &ctx->input;
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    const struct nk_user_font *font = ctx->style.font;
    const int old = s->frame, large = nksq_step(t, 70), small = nksq_step(t, 8);
    struct nk_rect r, clip;
    const enum nk_widget_layout_states state = nk_widget(&r, ctx);
    int x, y, frame;

    nk_focus_adjust(ctx, nk_focus_widget(ctx, "ruler", r, state), &x, &y);
    s->frame += x + y * 10;
    if (state == NK_WIDGET_INVALID) return nk_false;
    if (state == NK_WIDGET_VALID && !(nk_window_get_panel(ctx)->flags & NK_WINDOW_ROM) &&
        nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) s->held = NKSQ_FRAME;
    if (s->held == NKSQ_FRAME) s->frame = nksq_round(nksq_frame_at(t, in->mouse.pos.x));
    s->frame = NK_CLAMP(s->frame_min, s->frame, s->frame_max);

    clip = nksq_clip(canvas, r);
    for (frame = nksq_first_line(t, small); nksq_x(t, (float)frame) < t->x + t->w; frame += small) {
        const float at = nksq_x(t, (float)frame);
        nk_stroke_line(canvas, at, r.y + r.h * (frame % large ? 0.75f : 0.3f), at, r.y + r.h, 1,
            nksq_faint(ctx, 110));
    }
    frame = nksq_first_line(t, large) - large;
    for (; nksq_x(t, (float)frame) < t->x + t->w; frame += large) {
        char text[16];
        const int length = sprintf(text, "%d", frame);
        nk_draw_text(canvas, nk_rect(nksq_x(t, (float)frame) + 3, r.y, 80, font->height), text,
            length, font, nk_rgba(0, 0, 0, 0), ctx->style.text.color);
    }
    nk_push_scissor(canvas, clip);
    return s->frame != old;
}
