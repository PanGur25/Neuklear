/* How the curves look and what mouse and keyboard do with them. */

enum nkce_hold {NKCE_NOTHING, NKCE_POINTS, NKCE_BOX, NKCE_VIEW};
#define NKCE_REACH 7.0f /* pixels around a point */

/* The field on the screen with the values it shows. */
struct nkce_field {
    struct nk_rect r;
    struct nk_vec2 low, scale; /* pixels for 1 */
};

static struct nkce_field
nkce_field(const struct nk_curve_editor *e, struct nk_rect r)
{
    struct nkce_field f;
    f.r = r;
    f.low = e->low;
    f.scale.x = r.w / NK_MAX(e->high.x - e->low.x, 1e-6f);
    f.scale.y = r.h / NK_MAX(e->high.y - e->low.y, 1e-6f);
    return f;
}

static struct nk_vec2
nkce_to_screen(const struct nkce_field *f, struct nk_vec2 at)
{
    /* far outside it makes no difference, but the drawing has only short numbers */
    const float x = (at.x - f->low.x) * f->scale.x, y = f->r.h - (at.y - f->low.y) * f->scale.y;
    return nk_vec2(f->r.x + NK_CLAMP(-4000.0f, x, 12000.0f),
        f->r.y + NK_CLAMP(-4000.0f, y, 12000.0f));
}

static struct nk_vec2
nkce_from_screen(const struct nkce_field *f, struct nk_vec2 at)
{
    return nk_vec2(f->low.x + (at.x - f->r.x) / f->scale.x,
        f->low.y + (f->r.y + f->r.h - at.y) / f->scale.y);
}

static struct nk_rect
nkce_common(struct nk_rect a, struct nk_rect b)
{
    const float x = NK_MAX(a.x, b.x), y = NK_MAX(a.y, b.y);
    return nk_rect(x, y, NK_MAX(NK_MIN(a.x + a.w, b.x + b.w) - x, 0),
        NK_MAX(NK_MIN(a.y + a.h, b.y + b.h) - y, 0));
}

/* ------------------------------------------------------------------ picture */

/* A line of any length, in pieces that fit into one command. */
struct nkce_pen {
    struct nk_command_buffer *canvas;
    struct nk_color color;
    float points[128];
    int count;
};

static void
nkce_pen_end(struct nkce_pen *pen)
{
    if (pen->count > 1)
        nk_stroke_polyline(pen->canvas, pen->points, pen->count, 2, pen->color);
    pen->count = 0;
}

static void
nkce_pen_to(struct nkce_pen *pen, struct nk_vec2 at)
{
    if (pen->count == 64) {
        nkce_pen_end(pen);
        pen->points[0] = pen->points[126];
        pen->points[1] = pen->points[127];
        pen->count = 1;
    }
    pen->points[pen->count * 2] = at.x;
    pen->points[pen->count * 2 + 1] = at.y;
    pen->count++;
}

static void
nkce_draw_curve(struct nk_command_buffer *canvas, const struct nkce_field *f,
    const struct nk_curve *curve)
{
    const float right = f->low.x + f->r.w / f->scale.x;
    struct nkce_pen pen;
    int i, k;
    pen.canvas = canvas;
    pen.color = curve->color;
    pen.count = 0;
    for (i = 0; i + 1 < curve->count; ++i) {
        const struct nk_vec2 a = curve->points[i], b = curve->points[i + 1];
        const float from = NK_MAX(a.x, f->low.x), to = NK_MIN(b.x, right);
        /* a piece for every four pixels, only where it bends */
        const int pieces = curve->kind != NK_CURVE_SMOOTH || to <= from ? 1 :
            1 + (int)((to - from) * f->scale.x / 4);
        if (to < from) continue;
        for (k = 0; k <= pieces; ++k) {
            const float x = from + (to - from) * (float)k / (float)pieces;
            const float y = k == pieces && x >= b.x && curve->kind != NK_CURVE_STEP ? b.y :
                curve->kind == NK_CURVE_STEP ? a.y : nkce_between(curve->kind, a, b, x);
            nkce_pen_to(&pen, nkce_to_screen(f, nk_vec2(x, y)));
        }
        if (curve->kind == NK_CURVE_STEP && b.x <= right) nkce_pen_to(&pen, nkce_to_screen(f, b));
    }
    nkce_pen_end(&pen);
}

/* A style changes them in a block "module curve_editor". */
struct nkce_look {struct nk_color point, point_border, chosen_point, chosen_border;};
#define NKCE_COLOR(name, standard) \
    {#name, NK_STYLE_VALUE_COLOR, NK_OFFSETOF(struct nkce_look, name), standard}
static const struct nk_style_own_value nkce_look_values[] = {
    NKCE_COLOR(point, "#141414"),
    NKCE_COLOR(point_border, "#ff8c14"),
    NKCE_COLOR(chosen_point, "#ff8c14"),
    NKCE_COLOR(chosen_border, "#ffffff"),
    {0, NK_STYLE_VALUE_NONE, 0, 0}
};
static const struct nk_style_own nkce_look_own = {"curve_editor", nk_true, nkce_look_values};

static void
nkce_draw_point(struct nk_command_buffer *canvas, const struct nkce_look *look,
    struct nk_vec2 at, nk_bool chosen, nk_bool hovered)
{
    const float r = hovered ? 6.0f : 5.0f;
    const struct nk_color border = chosen ? look->chosen_border : look->point_border;
    float p[8];
    p[0] = at.x;     p[1] = at.y - r;
    p[2] = at.x + r; p[3] = at.y;
    p[4] = at.x;     p[5] = at.y + r;
    p[6] = at.x - r; p[7] = at.y;
    nk_fill_polygon(canvas, p, 4, chosen ? look->chosen_point : look->point);
    nk_stroke_polygon(canvas, p, 4, 2, border);
}

/* 1, 2 or 5 with zeros: the smallest that is not less than "least". */
static float
nkce_round_step(float least)
{
    float step = (float)pow(10, floor(log10(NK_MAX(least, 1e-6f))));
    if (step * 5 < least) return step * 10;
    return step >= least ? step : step * 2 >= least ? step * 2 : step * 5;
}

static void
nkce_draw_grid(struct nk_command_buffer *canvas, const struct nkce_field *f, int distance,
    struct nk_color color)
{
    const float step_x = nkce_round_step((float)distance / f->scale.x);
    const float step_y = nkce_round_step((float)distance / f->scale.y);
    float at = (float)ceil(f->low.x / step_x) * step_x;
    int i, count = (int)(f->r.w / (step_x * f->scale.x)) + 1;
    for (i = 0; i < count; ++i) {
        const float x = nkce_to_screen(f, nk_vec2(at + (float)i * step_x, 0)).x;
        nk_stroke_line(canvas, x, f->r.y, x, f->r.y + f->r.h, 1, color);
    }
    at = (float)ceil(f->low.y / step_y) * step_y;
    count = (int)(f->r.h / (step_y * f->scale.y)) + 1;
    for (i = 0; i < count; ++i) {
        const float y = nkce_to_screen(f, nk_vec2(0, at + (float)i * step_y)).y;
        nk_stroke_line(canvas, f->r.x, y, f->r.x + f->r.w, y, 1, color);
    }
}

static void
nkce_draw(struct nk_context *ctx, const struct nk_curve_editor *e,
    const struct nkce_field *f, const struct nk_curve *curves, int count,
    const struct nkce_choice *hovered)
{
    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    const struct nk_rect clip = canvas->clip;
    struct nk_color grid = ctx->style.text.color, bright = grid;
    struct nk_color back = ctx->style.window.background;
    struct nkce_look look;
    int i, k;
    nk_style_own(ctx, &nkce_look_own, &look);
    grid.a = 20;
    bright.a = 30;
    back.a = 255;
    nk_push_scissor(canvas, nkce_common(clip, f->r));
    nk_fill_rect(canvas, f->r, 0, back);
    nk_fill_rect(canvas, f->r, 0, nk_rgba(grid.r, grid.g, grid.b, 12));
    if (e->mark_to > e->mark_from) {
        const float from = nkce_to_screen(f, nk_vec2(e->mark_from, 0)).x;
        const float to = nkce_to_screen(f, nk_vec2(e->mark_to, 0)).x;
        nk_fill_rect(canvas, nk_rect(from, f->r.y, to - from, f->r.h), 0, bright);
    }
    if (e->grid > 0) nkce_draw_grid(canvas, f, e->grid, grid);
    for (i = 0; i < count; ++i)
        if (!curves[i].hidden) nkce_draw_curve(canvas, f, &curves[i]);
    for (i = 0; i < count; ++i) for (k = 0; k < curves[i].count && !curves[i].hidden; ++k)
        nkce_draw_point(canvas, &look, nkce_to_screen(f, curves[i].points[k]),
            nkce_find(e, i, k) >= 0, hovered->curve == i && hovered->point == k);
    if (e->held == NKCE_BOX) {
        const struct nk_vec2 a = e->box_from, b = ctx->input.mouse.pos;
        const struct nk_rect box = nk_rect(NK_MIN(a.x, b.x), NK_MIN(a.y, b.y),
            NK_ABS(a.x - b.x), NK_ABS(a.y - b.y));
        nk_fill_rect(canvas, box, 0, bright);
        nk_stroke_rect(canvas, box, 0, 1, ctx->style.text.color);
    }
    nk_push_scissor(canvas, clip);
}

/* -------------------------------------------------------------------- mouse */

static struct nkce_choice
nkce_point_at(const struct nkce_field *f, const struct nk_curve *curves, int count,
    struct nk_vec2 mouse)
{
    struct nkce_choice found;
    float best = NKCE_REACH;
    int i, k;
    memset(&found, 0, sizeof(found));
    found.curve = found.point = -1;
    for (i = 0; i < count; ++i) for (k = 0; k < curves[i].count && !curves[i].hidden; ++k) {
        const struct nk_vec2 at = nkce_to_screen(f, curves[i].points[k]);
        const float away = NK_MAX(NK_ABS(at.x - mouse.x), NK_ABS(at.y - mouse.y));
        if (away > best) continue;
        best = away;
        found.curve = i;
        found.point = k;
    }
    return found;
}

/* The curve that passes nearest above or below, -1 without any. */
static int
nkce_curve_at(const struct nk_curve *curves, int count, struct nk_vec2 at)
{
    int i, best = -1;
    float least = 0;
    for (i = 0; i < count; ++i) {
        const float away = NK_ABS(nk_curve_value(&curves[i], at.x) - at.y);
        if (curves[i].hidden || (best >= 0 && away >= least)) continue;
        best = i;
        least = away;
    }
    return best;
}

static struct nk_vec2
nkce_snap(const struct nk_curve_editor *e, struct nk_vec2 at)
{
    if (e->step.x > 0) at.x = (float)floor(at.x / e->step.x + 0.5f) * e->step.x;
    if (e->step.y > 0) at.y = (float)floor(at.y / e->step.y + 0.5f) * e->step.y;
    return at;
}

static nk_bool
nkce_new_point(struct nk_curve_editor *e, struct nk_curve *curves, int count, struct nk_vec2 at)
{
    const int curve = nkce_curve_at(curves, count, at);
    int point;
    if (curve < 0) return nk_false;
    at = nkce_snap(e, at);
    if (e->most.x > e->least.x) at.x = NK_CLAMP(e->least.x, at.x, e->most.x);
    if (e->most.y > e->least.y) at.y = NK_CLAMP(e->least.y, at.y, e->most.y);
    point = nk_curve_add(&curves[curve], at);
    if (point < 0) return nk_false;
    e->chosen_count = 0;
    nkce_choose(e, curve, point);
    return nk_true;
}

static void
nkce_press(struct nk_curve_editor *e, const struct nk_curve *curves,
    const struct nkce_choice *hovered, struct nk_vec2 mouse, struct nk_vec2 value, nk_bool shift)
{
    const int known = nkce_find(e, hovered->curve, hovered->point);
    e->held_at = value;
    e->box_from = mouse;
    if (hovered->curve < 0) {
        if (!shift) e->chosen_count = 0;
        e->held = NKCE_BOX;
        return;
    }
    if (shift && known >= 0) {
        nkce_forget(e, known);
        return;
    }
    if (known < 0) {
        if (!shift) e->chosen_count = 0;
        nkce_choose(e, hovered->curve, hovered->point);
    }
    nkce_remember_places(e, curves);
    e->grabbed = *hovered;
    e->grabbed.from = curves[hovered->curve].points[hovered->point];
    e->held = NKCE_POINTS;
}

static void
nkce_choose_box(struct nk_curve_editor *e, const struct nkce_field *f,
    const struct nk_curve *curves, int count, struct nk_vec2 mouse)
{
    int i, k;
    for (i = 0; i < count; ++i) for (k = 0; k < curves[i].count && !curves[i].hidden; ++k) {
        const struct nk_vec2 at = nkce_to_screen(f, curves[i].points[k]);
        if (at.x >= NK_MIN(mouse.x, e->box_from.x) && at.x <= NK_MAX(mouse.x, e->box_from.x) &&
            at.y >= NK_MIN(mouse.y, e->box_from.y) && at.y <= NK_MAX(mouse.y, e->box_from.y))
            nkce_choose(e, i, k);
    }
}

/* The place under the mouse stays there. */
static void
nkce_zoom(struct nk_curve_editor *e, struct nk_vec2 at, float factor, nk_bool only_y)
{
    if (!e->fixed_x && !only_y) {
        e->low.x = at.x + (e->low.x - at.x) * factor;
        e->high.x = at.x + (e->high.x - at.x) * factor;
    }
    if (!e->fixed_x || only_y) {
        e->low.y = at.y + (e->low.y - at.y) * factor;
        e->high.y = at.y + (e->high.y - at.y) * factor;
    }
}

static nk_bool
nkce_mouse(struct nk_context *ctx, struct nk_curve_editor *e, const struct nkce_field *f,
    struct nk_curve *curves, int count, const struct nkce_choice *hovered, nk_bool usable)
{
    struct nk_input *in = &ctx->input;
    const struct nk_vec2 mouse = in->mouse.pos, value = nkce_from_screen(f, mouse);
    const nk_bool shift = nk_input_is_key_down(in, NK_KEY_SHIFT);
    nk_bool changed = nk_false;
    if (e->held == NKCE_VIEW && !nk_input_is_mouse_down(in, NK_BUTTON_MIDDLE))
        e->held = NKCE_NOTHING;
    if ((e->held == NKCE_POINTS || e->held == NKCE_BOX) &&
        !nk_input_is_mouse_down(in, NK_BUTTON_LEFT)) {
        if (e->held == NKCE_BOX) nkce_choose_box(e, f, curves, count, mouse);
        e->held = NKCE_NOTHING;
    }
    if (e->held == NKCE_VIEW) {
        const struct nk_vec2 by = nk_vec2(e->held_at.x - value.x, e->held_at.y - value.y);
        if (!e->fixed_x) {
            e->low.x += by.x;
            e->high.x += by.x;
        }
        e->low.y += by.y;
        e->high.y += by.y;
    } else if (e->held == NKCE_POINTS) {
        const struct nk_vec2 from = e->grabbed.from;
        const struct nk_vec2 to = nkce_snap(e, nk_vec2(from.x + value.x - e->held_at.x,
            from.y + value.y - e->held_at.y));
        /* a click alone does not move anything to the next step */
        if (mouse.x != e->box_from.x || mouse.y != e->box_from.y)
            changed = nkce_move_chosen(e, curves, nk_vec2(to.x - from.x, to.y - from.y));
    }
    if (!usable || e->held) return changed;

    if (in->mouse.scroll_delta.y != 0 && (!e->fixed_x || shift)) {
        nkce_zoom(e, value, (float)pow(0.9, in->mouse.scroll_delta.y), shift);
        in->mouse.scroll_delta.y = 0; /* used up */
    }
    if (nk_input_is_mouse_pressed(in, NK_BUTTON_MIDDLE)) {
        e->held = NKCE_VIEW;
        e->held_at = value;
    } else if (nk_input_is_mouse_pressed(in, NK_BUTTON_DOUBLE) && hovered->curve < 0) {
        changed = nkce_new_point(e, curves, count, value);
    } else if (nk_input_is_mouse_pressed(in, NK_BUTTON_LEFT)) {
        nkce_press(e, curves, hovered, mouse, value, shift);
    } else if (nk_input_is_mouse_pressed(in, NK_BUTTON_RIGHT)) {
        e->menu_curve = hovered->curve >= 0 ? hovered->curve : nkce_curve_at(curves, count, value);
        if (hovered->curve >= 0 && nkce_find(e, hovered->curve, hovered->point) < 0) {
            e->chosen_count = 0;
            nkce_choose(e, hovered->curve, hovered->point);
        }
    }
    return changed;
}

static nk_bool
nkce_menu(struct nk_context *ctx, struct nk_curve_editor *e, struct nk_rect field,
    struct nk_curve *curves, int count)
{
    static const char *const kinds[] = {"Steps", "Straight", "Smooth"};
    nk_bool changed = nk_false;
    int i;
    if (!nk_contextual_begin(ctx, 0, nk_vec2(150, 200), field)) return nk_false;
    nk_layout_row_dynamic(ctx, ctx->style.font->height + 10, 1);
    if (e->menu_curve >= 0 && e->menu_curve < count) {
        struct nk_curve *curve = &curves[e->menu_curve];
        nk_label_colored(ctx, curve->name, NK_TEXT_LEFT, curve->color);
        for (i = 0; i < 3; ++i)
            if (nk_contextual_item_symbol_label(ctx, (int)curve->kind == i ?
                NK_SYMBOL_CIRCLE_SOLID : NK_SYMBOL_NONE, kinds[i], NK_TEXT_RIGHT)) {
                changed = (int)curve->kind != i;
                curve->kind = (enum nk_curve_kind)i;
            }
    }
    if (e->chosen_count && nk_contextual_item_label(ctx, "Remove points", NK_TEXT_RIGHT))
        changed = nkce_remove_chosen(e, curves);
    if (nk_contextual_item_label(ctx, "Show everything", NK_TEXT_RIGHT))
        nk_curve_editor_fit(e, curves, count);
    nk_contextual_end(ctx);
    return changed;
}

/* ----------------------------------------------------------------- keyboard */

static nk_bool
nkce_keys(struct nk_context *ctx, struct nk_curve_editor *e, const struct nkce_field *f,
    struct nk_curve *curves, int count, nk_bool pressed)
{
    const struct nk_input *in = &ctx->input;
    int x, y;
    const nk_bool on = nk_focus_adjust(ctx, pressed, &x, &y);
    if (nk_widget_has_focus(ctx) && nk_input_is_key_pressed(in, NK_KEY_DEL))
        return nkce_remove_chosen(e, curves);
    if (!on || !count) return nk_false;
    if (!e->chosen_count || (x && nk_input_is_key_down(in, NK_KEY_SHIFT))) {
        nkce_choose_next(e, curves, count, x ? x : 1);
        return nk_false;
    }
    if (!x && !y) return nk_false;
    nkce_remember_places(e, curves);
    return nkce_move_chosen(e, curves, nk_vec2(
        (float)x * (e->step.x > 0 ? e->step.x : 5 / f->scale.x),
        (float)-y * (e->step.y > 0 ? e->step.y : 5 / f->scale.y)));
}

NK_API nk_bool
nk_curve_editor_show(struct nk_context *ctx, struct nk_curve_editor *e,
    struct nk_curve *curves, int count)
{
    struct nk_rect bounds;
    const enum nk_widget_layout_states state = nk_widget(&bounds, ctx);
    const nk_bool pressed = nk_focus_widget(ctx, "curves", bounds, state);
    const nk_bool usable = state == NK_WIDGET_VALID &&
        !(nk_window_get_panel(ctx)->flags & NK_WINDOW_ROM);
    struct nkce_field f;
    struct nkce_choice hovered;
    nk_bool changed;

    if (state == NK_WIDGET_DISABLED) e->held = NKCE_NOTHING;
    nkce_check(e, curves, count);
    f = nkce_field(e, bounds);
    changed = nkce_keys(ctx, e, &f, curves, count, pressed);
    hovered = nkce_point_at(&f, curves, count, usable ? ctx->input.mouse.pos : nk_vec2(-1e6f, 0));
    changed |= nkce_mouse(ctx, e, &f, curves, count, &hovered, usable);
    if (state == NK_WIDGET_INVALID) return changed;
    f = nkce_field(e, bounds);
    nkce_draw(ctx, e, &f, curves, count, &hovered);
    changed |= nkce_menu(ctx, e, bounds, curves, count);
    return changed;
}
