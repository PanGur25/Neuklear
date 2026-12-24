/*
 * neuklear_software_commands.h - carries out the commands of Neuklear.
 * neuklear_software.h includes this file itself, it is not meant to be
 * included by programs.
 */

static void
rfb_path_command(const struct rfb_canvas *cv, const struct nk_vec2 *points,
    int count, struct nk_color color, int thick, int closed)
{
    const struct rfb_ink ink = rfb_ink(cv, color);
    struct rfb_path p;
    p.whole = points; p.fine = 0; p.count = count;
    if (thick < 0) rfb_path_fill(cv, &p, &ink);
    else rfb_path_stroke(cv, &p, &ink, thick, closed);
}

static void
rfb_execute(struct rfb_canvas *cv, const struct nk_command *cmd)
{
    switch (cmd->type) {
    case NK_COMMAND_SCISSOR: {
        const struct nk_command_scissor *s =
            (const struct nk_command_scissor*)cmd;
        cv->clip = rfb_common(rfb_whole(cv),
            rfb_box(s->x, s->y, s->x + s->w, s->y + s->h));
    } break;
    case NK_COMMAND_LINE:
        rfb_line(cv, (const struct nk_command_line*)cmd);
        break;
    case NK_COMMAND_CURVE:
        rfb_curve(cv, (const struct nk_command_curve*)cmd);
        break;
    case NK_COMMAND_RECT: {
        const struct nk_command_rect *r = (const struct nk_command_rect*)cmd;
        const struct rfb_ink ink = rfb_ink(cv, r->color);
        const struct rfb_shape s =
            rfb_rounded(r->x, r->y, r->w, r->h, r->rounding);
        rfb_shape_ring(cv, &s, &ink, rfb_max(r->line_thickness, 1));
    } break;
    case NK_COMMAND_RECT_FILLED: {
        const struct nk_command_rect_filled *r =
            (const struct nk_command_rect_filled*)cmd;
        const struct rfb_ink ink = rfb_ink(cv, r->color);
        const struct rfb_shape s =
            rfb_rounded(r->x, r->y, r->w, r->h, r->rounding);
        rfb_shape_fill(cv, &s, &ink);
    } break;
    case NK_COMMAND_RECT_MULTI_COLOR:
        rfb_gradient(cv, (const struct nk_command_rect_multi_color*)cmd);
        break;
    case NK_COMMAND_CIRCLE: {
        const struct nk_command_circle *c =
            (const struct nk_command_circle*)cmd;
        const struct rfb_ink ink = rfb_ink(cv, c->color);
        const struct rfb_shape s = rfb_ellipse(c->x, c->y, c->w, c->h);
        rfb_shape_ring(cv, &s, &ink, rfb_max(c->line_thickness, 1));
    } break;
    case NK_COMMAND_CIRCLE_FILLED: {
        const struct nk_command_circle_filled *c =
            (const struct nk_command_circle_filled*)cmd;
        const struct rfb_ink ink = rfb_ink(cv, c->color);
        const struct rfb_shape s = rfb_ellipse(c->x, c->y, c->w, c->h);
        rfb_shape_fill(cv, &s, &ink);
    } break;
    case NK_COMMAND_ARC: {
        const struct nk_command_arc *a = (const struct nk_command_arc*)cmd;
        rfb_sector(cv, a->cx, a->cy, a->r, a->a, a->color,
            a->line_thickness);
    } break;
    case NK_COMMAND_ARC_FILLED: {
        const struct nk_command_arc_filled *a =
            (const struct nk_command_arc_filled*)cmd;
        rfb_sector(cv, a->cx, a->cy, a->r, a->a, a->color, -1);
    } break;
    case NK_COMMAND_TRIANGLE: {
        const struct nk_command_triangle *t =
            (const struct nk_command_triangle*)cmd;
        struct nk_vec2 v[3];
        v[0] = t->a; v[1] = t->b; v[2] = t->c;
        rfb_path_command(cv, v, 3, t->color, t->line_thickness, 1);
    } break;
    case NK_COMMAND_TRIANGLE_FILLED: {
        const struct nk_command_triangle_filled *t =
            (const struct nk_command_triangle_filled*)cmd;
        struct nk_vec2 v[3];
        v[0] = t->a; v[1] = t->b; v[2] = t->c;
        rfb_path_command(cv, v, 3, t->color, -1, 1);
    } break;
    case NK_COMMAND_POLYGON: {
        const struct nk_command_polygon *p =
            (const struct nk_command_polygon*)cmd;
        rfb_path_command(cv, p->points, p->point_count, p->color,
            p->line_thickness, 1);
    } break;
    case NK_COMMAND_POLYGON_FILLED: {
        const struct nk_command_polygon_filled *p =
            (const struct nk_command_polygon_filled*)cmd;
        rfb_path_command(cv, p->points, p->point_count, p->color, -1, 1);
    } break;
    case NK_COMMAND_POLYLINE: {
        const struct nk_command_polyline *p =
            (const struct nk_command_polyline*)cmd;
        rfb_path_command(cv, p->points, p->point_count, p->color,
            p->line_thickness, 0);
    } break;
    case NK_COMMAND_TEXT:
        rfb_text(cv, (const struct nk_command_text*)cmd);
        break;
    case NK_COMMAND_IMAGE:
        rfb_image(cv, (const struct nk_command_image*)cmd);
        break;
    case NK_COMMAND_NOP:
    case NK_COMMAND_CUSTOM: /* there is no canvas to hand to the callback */
    default:
        break;
    }
}
