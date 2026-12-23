#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                              ICONS
 *
 * Small pictures made of soft vector shapes: round ends, round corners, any
 * size. Everything is a filled convex polygon with fractions of a pixel, so
 * that every backend with smooth edges draws them smoothly.
 * ===============================================================*/
#define NK_ICON_CAP 6    /**< steps of a round line end */
#define NK_ICON_BEND 4   /**< steps of a round corner */
#define NK_ICON_CORNERS 8

/* A line with round ends. */
NK_LIB void
nk_soft_line(struct nk_command_buffer *out, float x0, float y0,
    float x1, float y1, float width, struct nk_color color)
{
    /* half a circle in steps of 30 degrees */
    NK_STORAGE const float turn[NK_ICON_CAP + 1][2] = {{1,0}, {0.866f,0.5f},
        {0.5f,0.866f}, {0,1}, {-0.5f,0.866f}, {-0.866f,0.5f}, {-1,0}};
    float points[4 * (NK_ICON_CAP + 1)];
    float dx = x1 - x0, dy = y1 - y0;
    const float squared = dx * dx + dy * dy;
    int end, i, n = 0;
    if (squared > 0) { /* along the line, as long as half its width */
        const float scale = width / 2 * NK_INV_SQRT(squared);
        dx *= scale; dy *= scale;
    } else dx = width / 2;
    for (end = 0; end < 2; ++end) {
        for (i = 0; i <= NK_ICON_CAP; ++i) {
            points[n++] = (end ? x1 : x0) - dy * turn[i][0] - dx * turn[i][1];
            points[n++] = (end ? y1 : y0) + dx * turn[i][0] - dy * turn[i][1];
        }
        dx = -dx; dy = -dy;
    }
    nk_fill_polygon(out, points, n / 2, color);
}
/* A convex polygon with round corners; the points go clockwise. */
NK_LIB void
nk_soft_polygon(struct nk_command_buffer *out, const struct nk_vec2 *corners,
    int count, float radius, struct nk_color color)
{
    float points[2 * NK_ICON_CORNERS * (NK_ICON_BEND + 1)];
    int c, i, n = 0;
    NK_ASSERT(count >= 3 && count <= NK_ICON_CORNERS);
    for (c = 0; c < count; ++c) {
        const struct nk_vec2 at = corners[c];
        struct nk_vec2 side[2];
        for (i = 0; i < 2; ++i) { /* where the bend begins and ends */
            const struct nk_vec2 other = corners[(c + (i ? 1 : count - 1)) % count];
            const struct nk_vec2 way = nk_vec2_sub(other, at);
            const float squared = way.x * way.x + way.y * way.y;
            const float part = squared > 0 ?
                NK_MIN(radius * NK_INV_SQRT(squared), 0.5f) : 0;
            side[i] = nk_vec2(at.x + way.x * part, at.y + way.y * part);
        }
        for (i = 0; i <= NK_ICON_BEND; ++i) {
            const float t = (float)i / NK_ICON_BEND, s = 1 - t;
            points[n++] = s*s*side[0].x + 2*s*t*at.x + t*t*side[1].x;
            points[n++] = s*s*side[0].y + 2*s*t*at.y + t*t*side[1].y;
        }
    }
    nk_fill_polygon(out, points, n / 2, color);
}
NK_LIB void
nk_soft_rect(struct nk_command_buffer *out, struct nk_rect r, float radius,
    struct nk_color color)
{
    struct nk_vec2 corners[4];
    corners[0] = nk_vec2(r.x, r.y);
    corners[1] = nk_vec2(r.x + r.w, r.y);
    corners[2] = nk_vec2(r.x + r.w, r.y + r.h);
    corners[3] = nk_vec2(r.x, r.y + r.h);
    nk_soft_polygon(out, corners, 4, radius, color);
}

/* The icons are drawn on a sheet of 24 x 24 units in the middle of a box. */
struct nk_icon_sheet {
    struct nk_command_buffer *out;
    struct nk_color color;
    float x, y, unit, width;
};

NK_INTERN void
nk_icon_line(const struct nk_icon_sheet *s, float x0, float y0, float x1, float y1)
{
    nk_soft_line(s->out, s->x + x0 * s->unit, s->y + y0 * s->unit,
        s->x + x1 * s->unit, s->y + y1 * s->unit, s->width, s->color);
}
/* Lines from point to point, x and y in turn. */
NK_INTERN void
nk_icon_path(const struct nk_icon_sheet *s, const float *points, int count)
{
    int i;
    for (i = 1; i < count; ++i)
        nk_icon_line(s, points[2*i-2], points[2*i-1], points[2*i], points[2*i+1]);
}
NK_INTERN void
nk_icon_box(const struct nk_icon_sheet *s, float x, float y, float w, float h,
    float radius)
{
    nk_soft_rect(s->out, nk_rect(s->x + x * s->unit, s->y + y * s->unit,
        w * s->unit, h * s->unit), radius * s->unit, s->color);
}
/* A sheet of paper with a folded corner. */
NK_INTERN void
nk_icon_paper(const struct nk_icon_sheet *s)
{
    NK_STORAGE const float edge[] = {
        14,3, 7,3, 5,5, 5,19, 7,21, 17,21, 19,19, 19,8, 14,3, 14,8, 19,8};
    nk_icon_path(s, edge, 11);
}
/* The outline of a box with slightly cut corners. */
NK_INTERN void
nk_icon_frame(const struct nk_icon_sheet *s, float x0, float y0, float x1, float y1)
{
    const float c = 1.5f;
    float edge[18];
    edge[0] = x0 + c; edge[1] = y0;       edge[2] = x1 - c;  edge[3] = y0;
    edge[4] = x1;     edge[5] = y0 + c;   edge[6] = x1;      edge[7] = y1 - c;
    edge[8] = x1 - c; edge[9] = y1;       edge[10] = x0 + c; edge[11] = y1;
    edge[12] = x0;    edge[13] = y1 - c;  edge[14] = x0;     edge[15] = y0 + c;
    edge[16] = x0 + c; edge[17] = y0;
    nk_icon_path(s, edge, 9);
}
/* Draws the icons among the symbols; false if "type" is none of them. */
NK_LIB nk_bool
nk_draw_icon(struct nk_command_buffer *out, enum nk_symbol_type type,
    struct nk_rect r, float line_width, struct nk_color color)
{
    struct nk_icon_sheet s;
    s.out = out;
    s.color = color;
    s.unit = NK_MIN(r.w, r.h) / 24;
    s.x = r.x + r.w / 2 - 12 * s.unit;
    s.y = r.y + r.h / 2 - 12 * s.unit;
    s.width = NK_MAX(line_width, NK_MAX(2 * s.unit, 1.25f));

    switch (type) {
    case NK_SYMBOL_CHECK: {
        NK_STORAGE const float mark[] = {5,12.5f, 10,17.5f, 19.5f,7};
        s.width = NK_MAX(s.width, 3 * s.unit);
        nk_icon_path(&s, mark, 3);
    } break;
    case NK_SYMBOL_PIN:
        nk_icon_box(&s, 8, 3, 8, 10, 1.5f);
        nk_icon_line(&s, 6, 14, 18, 14);
        nk_icon_line(&s, 12, 14, 12, 21);
        break;
    case NK_SYMBOL_PIN_LYING:
        nk_icon_box(&s, 11, 8, 10, 8, 1.5f);
        nk_icon_line(&s, 10, 6, 10, 18);
        nk_icon_line(&s, 10, 12, 3, 12);
        break;
    case NK_SYMBOL_FOLDER:
        nk_icon_box(&s, 2.5f, 4.5f, 9, 8, 2);
        nk_icon_box(&s, 2.5f, 7, 19, 12.5f, 2.5f);
        break;
    case NK_SYMBOL_FILE:
        nk_icon_paper(&s);
        break;
    case NK_SYMBOL_FILE_TEXT:
        nk_icon_paper(&s);
        nk_icon_line(&s, 9, 13, 15, 13);
        nk_icon_line(&s, 9, 17, 15, 17);
        break;
    case NK_SYMBOL_FILE_FONT: {
        NK_STORAGE const float letter[] = {8.5f,18, 12,9.5f, 15.5f,18};
        nk_icon_paper(&s);
        nk_icon_path(&s, letter, 3);
        nk_icon_line(&s, 10, 15.5f, 14, 15.5f);
    } break;
    case NK_SYMBOL_HOME: {
        NK_STORAGE const float roof[] = {3,11.5f, 12,3.5f, 21,11.5f};
        NK_STORAGE const float walls[] = {5.5f,10, 5.5f,20, 18.5f,20, 18.5f,10};
        nk_icon_path(&s, roof, 3);
        nk_icon_path(&s, walls, 4);
        nk_icon_box(&s, 10, 13.5f, 4, 6.5f, 1);
    } break;
    case NK_SYMBOL_DESKTOP:
        nk_icon_frame(&s, 3, 4, 21, 16);
        nk_icon_line(&s, 12, 16, 12, 20);
        nk_icon_line(&s, 8, 20, 16, 20);
        break;
    case NK_SYMBOL_COMPUTER:
        nk_icon_frame(&s, 6, 3, 18, 21);
        nk_icon_line(&s, 9.5f, 7, 14.5f, 7);
        nk_icon_line(&s, 9.5f, 10.5f, 14.5f, 10.5f);
        nk_icon_box(&s, 10.5f, 15, 3, 3, 1.5f);
        break;
    case NK_SYMBOL_IMAGE: {
        NK_STORAGE const float hills[] = {4,17, 9,12, 13,16, 16,13.5f, 20,17};
        nk_icon_frame(&s, 3, 4, 21, 20);
        nk_icon_path(&s, hills, 5);
        nk_icon_box(&s, 14, 7, 3.5f, 3.5f, 1.75f);
    } break;
    case NK_SYMBOL_MUSIC: {
        NK_STORAGE const float stem[] = {9,17, 9,5.5f, 19,3.5f, 19,15};
        nk_icon_path(&s, stem, 4);
        nk_icon_box(&s, 3.5f, 14.5f, 6.5f, 5.5f, 2.75f);
        nk_icon_box(&s, 13.5f, 12.5f, 6.5f, 5.5f, 2.75f);
    } break;
    case NK_SYMBOL_MOVIE: {
        struct nk_vec2 play[3];
        nk_icon_frame(&s, 3, 4, 21, 20);
        play[0] = nk_vec2(s.x + 9.5f * s.unit, s.y + 8 * s.unit);
        play[1] = nk_vec2(s.x + 16 * s.unit, s.y + 12 * s.unit);
        play[2] = nk_vec2(s.x + 9.5f * s.unit, s.y + 16 * s.unit);
        nk_soft_polygon(out, play, 3, s.unit, color);
    } break;
    default: return nk_false;
    }
    return nk_true;
}
