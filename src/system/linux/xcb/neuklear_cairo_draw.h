/*
 * neuklear_cairo_draw.h - carries out the commands of Neuklear with Cairo.
 * neuklear_cairo.h includes this file itself, it is not meant to be included
 * by programs.
 */

/* ----------------------------------------------------------------- shapes */

static void
ca_color(cairo_t *cr, struct nk_color c)
{
    cairo_set_source_rgba(cr, c.r / 255.0, c.g / 255.0, c.b / 255.0,
        c.a / 255.0);
}

/* Prepares lines through whole coordinates. Odd widths go through the middle
 * of pixels and even ones between them, so upright lines stay sharp. */
static double
ca_line_style(cairo_t *cr, struct nk_color c, int thick)
{
    if (thick < 1) thick = 1;
    ca_color(cr, c);
    cairo_set_line_width(cr, thick);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(cr, thick == 1 ? CAIRO_LINE_CAP_SQUARE :
        CAIRO_LINE_CAP_ROUND);
    return (thick & 1) ? 0.5 : 0.0;
}

static void
ca_box_path(cairo_t *cr, double x, double y, double w, double h, double r)
{
    const double quarter = 1.57079632679489661923;
    const double most = (w < h ? w : h) / 2;
    if (r > most) r = most;
    if (r <= 0) {
        cairo_rectangle(cr, x, y, w, h);
        return;
    }
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -quarter, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, quarter);
    cairo_arc(cr, x + r, y + h - r, r, quarter, 2 * quarter);
    cairo_arc(cr, x + r, y + r, r, 2 * quarter, 3 * quarter);
    cairo_close_path(cr);
}

/* The scale is undone before the path is used, so an outline is equally wide
 * everywhere. Needs w > 0 and h > 0. */
static void
ca_ellipse_path(cairo_t *cr, double x, double y, double w, double h)
{
    cairo_matrix_t before;
    cairo_get_matrix(cr, &before);
    cairo_translate(cr, x + w / 2, y + h / 2);
    cairo_scale(cr, w / 2, h / 2);
    cairo_new_sub_path(cr);
    cairo_arc(cr, 0, 0, 1, 0, 6.28318530717958647692);
    cairo_close_path(cr);
    cairo_set_matrix(cr, &before);
}

/* Outlines of boxes and ellipses lie inside of the given area. */
static void
ca_outline(cairo_t *cr, int x, int y, int w, int h, int rounding, int thick,
    int ellipse, struct nk_color c)
{
    const double t = thick < 1 ? 1 : thick;
    if (w <= 0 || h <= 0) return;
    if (t >= w || t >= h) { /* no hole left */
        ca_color(cr, c);
        if (ellipse) ca_ellipse_path(cr, x, y, w, h);
        else ca_box_path(cr, x, y, w, h, rounding);
        cairo_fill(cr);
        return;
    }
    ca_line_style(cr, c, thick);
    if (ellipse) {
        ca_ellipse_path(cr, x + t / 2, y + t / 2, w - t, h - t);
    } else {
        if (rounding <= 0) cairo_set_line_join(cr, CAIRO_LINE_JOIN_MITER);
        ca_box_path(cr, x + t / 2, y + t / 2, w - t, h - t,
            rounding - t / 2);
    }
    cairo_stroke(cr);
}

static int
ca_sector_path(cairo_t *cr, double cx, double cy, double r, const float *a)
{
    const double turn = 6.28318530717958647692;
    const double from = a[0];
    double sweep = (double)a[1] - a[0];
    /* also false for NaN */
    if (!(fabs(from) < 1.0e6 && fabs(sweep) < 2.0e6)) return 0;
    if (sweep > turn) sweep = turn;
    if (sweep < -turn) sweep = -turn;
    cairo_move_to(cr, cx, cy);
    if (sweep >= 0) cairo_arc(cr, cx, cy, r, from, from + sweep);
    else cairo_arc_negative(cr, cx, cy, r, from, from + sweep);
    cairo_close_path(cr);
    return 1;
}

static void
ca_points(cairo_t *cr, const struct nk_vec2 *p, int count, double shift,
    int closed)
{
    int i;
    for (i = 0; i < count; ++i)
        cairo_line_to(cr, p[i].x + shift, p[i].y + shift);
    if (closed && count) cairo_close_path(cr);
}

static void
ca_gradient(cairo_t *cr, const struct nk_command_rect_multi_color *q)
{
    struct nk_color c[4];
    cairo_pattern_t *mesh;
    const double x = q->x, y = q->y, w = q->w, h = q->h;
    unsigned int i;
    if (!q->w || !q->h) return;
    /* clockwise from the upper left, like the path below */
    c[0] = q->left; c[1] = q->top; c[2] = q->right; c[3] = q->bottom;
    mesh = cairo_pattern_create_mesh();
    cairo_mesh_pattern_begin_patch(mesh);
    cairo_mesh_pattern_move_to(mesh, x, y);
    cairo_mesh_pattern_line_to(mesh, x + w, y);
    cairo_mesh_pattern_line_to(mesh, x + w, y + h);
    cairo_mesh_pattern_line_to(mesh, x, y + h);
    for (i = 0; i < 4; ++i)
        cairo_mesh_pattern_set_corner_color_rgba(mesh, i, c[i].r / 255.0,
            c[i].g / 255.0, c[i].b / 255.0, c[i].a / 255.0);
    cairo_mesh_pattern_end_patch(mesh);
    cairo_set_source(cr, mesh);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);
    cairo_pattern_destroy(mesh);
}

/* -------------------------------------------------------- text and images */

static void
ca_text(struct ca_frame *f, const struct nk_command_text *t)
{
    const struct nk_cairo_context *c = f->owner;
    const double scale = t->height / c->nk_font.height;
    char small[256];
    char *clean;
    if (t->length <= 0 || !t->foreground.a || !(scale > 0)) return;
    clean = ca_clean_text(t->string, t->length, small, sizeof(small));
    if (!clean) return;
    ca_color(f->pen, t->foreground);
    cairo_set_scaled_font(f->pen, c->font);
    cairo_translate(f->pen, t->x, t->y);
    if (scale != 1) cairo_scale(f->pen, scale, scale);
    cairo_move_to(f->pen, 0, c->ascent);
    cairo_show_text(f->pen, clean);
    if (clean != small) free(clean);
}

static void
ca_image(cairo_t *cr, const struct nk_command_image *i)
{
    const struct nk_image *img = &i->img;
    const nk_ushort *region = img->region;
    cairo_surface_t *pixels, *part;
    if (!img->handle.ptr || !img->w || !img->h || !region[2] || !region[3] ||
        !i->w || !i->h) return;
    pixels = cairo_image_surface_create_for_data(
        (unsigned char*)img->handle.ptr, CAIRO_FORMAT_ARGB32, img->w, img->h,
        cairo_format_stride_for_width(CAIRO_FORMAT_ARGB32, img->w));
    /* a surface of its own: smoothing must not mix in what is next to it */
    part = cairo_surface_create_for_rectangle(pixels, region[0], region[1],
        region[2], region[3]);
    cairo_rectangle(cr, i->x, i->y, i->w, i->h);
    cairo_clip(cr);
    cairo_translate(cr, i->x, i->y);
    cairo_scale(cr, (double)i->w / region[2], (double)i->h / region[3]);
    cairo_set_source_surface(cr, part, 0, 0);
    cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_PAD);
    cairo_paint_with_alpha(cr, i->col.a / 255.0);
    /* let go of the user's memory before the user gets it back */
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_surface_finish(part);
    cairo_surface_destroy(part);
    cairo_surface_finish(pixels);
    cairo_surface_destroy(pixels);
}

/* --------------------------------------------------------------- commands */

static cairo_t*
ca_new_pen(const struct ca_frame *f)
{
    cairo_t *cr = cairo_create(f->canvas);
    if (f->clipped) {
        cairo_rectangle(cr, f->cx, f->cy, f->cw, f->ch);
        cairo_clip(cr);
    }
    return cr;
}

static void
ca_execute(struct ca_frame *f, const struct nk_command *cmd)
{
    cairo_t *cr = f->pen;
    double shift;
    switch (cmd->type) {
    case NK_COMMAND_LINE: {
        const struct nk_command_line *l = (const struct nk_command_line*)cmd;
        shift = ca_line_style(cr, l->color, l->line_thickness);
        cairo_move_to(cr, l->begin.x + shift, l->begin.y + shift);
        cairo_line_to(cr, l->end.x + shift, l->end.y + shift);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_CURVE: {
        const struct nk_command_curve *q = (const struct nk_command_curve*)cmd;
        shift = ca_line_style(cr, q->color, q->line_thickness);
        cairo_move_to(cr, q->begin.x + shift, q->begin.y + shift);
        cairo_curve_to(cr, q->ctrl[0].x + shift, q->ctrl[0].y + shift,
            q->ctrl[1].x + shift, q->ctrl[1].y + shift,
            q->end.x + shift, q->end.y + shift);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_RECT: {
        const struct nk_command_rect *r = (const struct nk_command_rect*)cmd;
        ca_outline(cr, r->x, r->y, r->w, r->h, r->rounding,
            r->line_thickness, 0, r->color);
    } break;
    case NK_COMMAND_RECT_FILLED: {
        const struct nk_command_rect_filled *r =
            (const struct nk_command_rect_filled*)cmd;
        ca_color(cr, r->color);
        ca_box_path(cr, r->x, r->y, r->w, r->h, r->rounding);
        cairo_fill(cr);
    } break;
    case NK_COMMAND_RECT_MULTI_COLOR:
        ca_gradient(cr, (const struct nk_command_rect_multi_color*)cmd);
        break;
    case NK_COMMAND_CIRCLE: {
        const struct nk_command_circle *c =
            (const struct nk_command_circle*)cmd;
        ca_outline(cr, c->x, c->y, c->w, c->h, 0, c->line_thickness, 1,
            c->color);
    } break;
    case NK_COMMAND_CIRCLE_FILLED: {
        const struct nk_command_circle_filled *c =
            (const struct nk_command_circle_filled*)cmd;
        if (!c->w || !c->h) break;
        ca_color(cr, c->color);
        ca_ellipse_path(cr, c->x, c->y, c->w, c->h);
        cairo_fill(cr);
    } break;
    case NK_COMMAND_ARC: {
        const struct nk_command_arc *a = (const struct nk_command_arc*)cmd;
        shift = ca_line_style(cr, a->color, a->line_thickness);
        if (ca_sector_path(cr, a->cx + shift, a->cy + shift, a->r, a->a))
            cairo_stroke(cr);
    } break;
    case NK_COMMAND_ARC_FILLED: {
        const struct nk_command_arc_filled *a =
            (const struct nk_command_arc_filled*)cmd;
        ca_color(cr, a->color);
        if (ca_sector_path(cr, a->cx, a->cy, a->r, a->a))
            cairo_fill(cr);
    } break;
    case NK_COMMAND_TRIANGLE: {
        const struct nk_command_triangle *t =
            (const struct nk_command_triangle*)cmd;
        shift = ca_line_style(cr, t->color, t->line_thickness);
        ca_points(cr, &t->a, 1, shift, 0);
        ca_points(cr, &t->b, 1, shift, 0);
        ca_points(cr, &t->c, 1, shift, 1);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_TRIANGLE_FILLED: {
        const struct nk_command_triangle_filled *t =
            (const struct nk_command_triangle_filled*)cmd;
        ca_color(cr, t->color);
        ca_points(cr, &t->a, 1, 0, 0);
        ca_points(cr, &t->b, 1, 0, 0);
        ca_points(cr, &t->c, 1, 0, 1);
        cairo_fill(cr);
    } break;
    case NK_COMMAND_POLYGON: {
        const struct nk_command_polygon *p =
            (const struct nk_command_polygon*)cmd;
        shift = ca_line_style(cr, p->color, p->line_thickness);
        ca_points(cr, p->points, p->point_count, shift, 1);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_POLYGON_FILLED: {
        const struct nk_command_polygon_filled *p =
            (const struct nk_command_polygon_filled*)cmd;
        ca_color(cr, p->color);
        cairo_set_fill_rule(cr, CAIRO_FILL_RULE_EVEN_ODD);
        ca_points(cr, p->points, p->point_count, 0, 1);
        cairo_fill(cr);
    } break;
    case NK_COMMAND_POLYLINE: {
        const struct nk_command_polyline *p =
            (const struct nk_command_polyline*)cmd;
        shift = ca_line_style(cr, p->color, p->line_thickness);
        ca_points(cr, p->points, p->point_count, shift, 0);
        cairo_stroke(cr);
    } break;
    case NK_COMMAND_TEXT:
        ca_text(f, (const struct nk_command_text*)cmd);
        break;
    case NK_COMMAND_IMAGE:
        ca_image(cr, (const struct nk_command_image*)cmd);
        break;
    case NK_COMMAND_CUSTOM: {
        const struct nk_command_custom *c =
            (const struct nk_command_custom*)cmd;
        /* a separate pen: nothing the callback does can harm ours */
        cairo_t *own;
        if (!c->callback) break;
        own = ca_new_pen(f);
        c->callback(own, c->x, c->y, c->w, c->h, c->callback_data);
        cairo_destroy(own);
    } break;
    case NK_COMMAND_NOP:
    case NK_COMMAND_SCISSOR: /* see ca_draw() */
    default: break;
    }
}

/* Draws a complete frame. Returns 0 if the surface cannot be used. */
static int
ca_draw(struct nk_cairo_context *c, struct nk_context *nk, cairo_t *screen)
{
    const struct nk_color black = {0, 0, 0, 255};
    const struct nk_command *cmd;
    struct ca_frame f;
    int ok;
    /* off screen first, so that nobody sees a half finished frame */
    f.owner = c;
    f.clipped = 0;
    f.cx = f.cy = f.cw = f.ch = 0;
    f.canvas = cairo_surface_create_similar(c->surface,
        cairo_surface_get_content(c->surface),
        (int)ceil(c->width), (int)ceil(c->height));
    f.pen = cairo_create(f.canvas);
    cairo_set_operator(f.pen, CAIRO_OPERATOR_SOURCE);
    ca_color(f.pen, c->background ? *c->background : black);
    cairo_paint(f.pen);
    cairo_set_operator(f.pen, CAIRO_OPERATOR_OVER);

    nk_foreach(cmd, nk) {
        if (cmd->type == NK_COMMAND_SCISSOR) {
            const struct nk_command_scissor *s =
                (const struct nk_command_scissor*)cmd;
            /* one pixel more for the soft edges of frames */
            f.clipped = 1;
            f.cx = s->x - 1; f.cy = s->y - 1;
            f.cw = s->w + 2; f.ch = s->h + 2;
            cairo_reset_clip(f.pen);
            cairo_rectangle(f.pen, f.cx, f.cy, f.cw, f.ch);
            cairo_clip(f.pen);
        } else {
            cairo_save(f.pen);
            ca_execute(&f, cmd);
            cairo_restore(f.pen);
            cairo_new_path(f.pen);
        }
        if (cairo_status(f.pen) != CAIRO_STATUS_SUCCESS) {
            /* an error never leaves a cairo_t: go on with a new one */
            if (cairo_surface_status(f.canvas) != CAIRO_STATUS_SUCCESS) break;
            cairo_destroy(f.pen);
            f.pen = ca_new_pen(&f);
        }
    }
    cairo_destroy(f.pen);

    cairo_set_operator(screen, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(screen, f.canvas, 0, 0);
    cairo_paint(screen);
    ok = cairo_status(screen) == CAIRO_STATUS_SUCCESS;
    cairo_surface_destroy(f.canvas);
    cairo_surface_flush(c->surface);
    return ok;
}
