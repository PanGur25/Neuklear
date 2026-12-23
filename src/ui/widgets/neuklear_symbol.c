#include "../../neuklear.h"
#include "../../neuklear_internal.h"

/* ===============================================================
 *
 *                              SYMBOL
 *
 * ===============================================================*/
NK_API void
nk_triangle_from_direction(struct nk_vec2 *result, struct nk_rect r,
    float pad_x, float pad_y, enum nk_heading direction)
{
    float w_half, h_half;
    NK_ASSERT(result);

    r.w = NK_MAX(2 * pad_x, r.w);
    r.h = NK_MAX(2 * pad_y, r.h);
    r.w = r.w - 2 * pad_x;
    r.h = r.h - 2 * pad_y;

    r.x = r.x + pad_x;
    r.y = r.y + pad_y;

    w_half = r.w / 2.0f;
    h_half = r.h / 2.0f;

    if (direction == NK_UP) {
        result[0] = nk_vec2(r.x + w_half, r.y);
        result[1] = nk_vec2(r.x + r.w, r.y + r.h);
        result[2] = nk_vec2(r.x, r.y + r.h);
    } else if (direction == NK_RIGHT) {
        result[0] = nk_vec2(r.x, r.y);
        result[1] = nk_vec2(r.x + r.w, r.y + h_half);
        result[2] = nk_vec2(r.x, r.y + r.h);
    } else if (direction == NK_DOWN) {
        result[0] = nk_vec2(r.x, r.y);
        result[1] = nk_vec2(r.x + r.w, r.y);
        result[2] = nk_vec2(r.x + w_half, r.y + r.h);
    } else {
        result[0] = nk_vec2(r.x, r.y + h_half);
        result[1] = nk_vec2(r.x + r.w, r.y);
        result[2] = nk_vec2(r.x + r.w, r.y + r.h);
    }
}
/* The three corners of an arrow that does not get longer than wide. */
NK_INTERN void
nk_symbol_arrow(struct nk_vec2 *points, struct nk_rect content, float inset,
    enum nk_heading heading)
{
    const float size = NK_MIN(content.w, content.h);
    const nk_bool level = heading == NK_LEFT || heading == NK_RIGHT;
    const float w = level ? size * 0.75f : size, h = level ? size : size * 0.75f;
    nk_triangle_from_direction(points, nk_rect(content.x + (content.w - w) / 2,
        content.y + (content.h - h) / 2, w, h), inset, inset, heading);
}
NK_LIB void
nk_draw_symbol(struct nk_command_buffer *out, enum nk_symbol_type type,
    struct nk_rect content, struct nk_color background, struct nk_color foreground,
    float border_width, const struct nk_user_font *font)
{
    /* The marks are drawn in the middle of the box; long boxes do not
     * stretch them. "line" is the thickness of the strokes. */
    const float size = NK_MIN(content.w, content.h);
    const float x = content.x + content.w / 2;
    const float y = content.y + content.h / 2;
    const float line = NK_MAX(border_width, NK_MAX(size / 9, 1.25f));
    NK_UNUSED(font);

    switch (type) {
    case NK_SYMBOL_X: {
        const float s = size * 0.28f;
        nk_soft_line(out, x - s, y - s, x + s, y + s, line, foreground);
        nk_soft_line(out, x + s, y - s, x - s, y + s, line, foreground);
    } break;
    case NK_SYMBOL_UNDERSCORE:
    case NK_SYMBOL_PLUS:
    case NK_SYMBOL_MINUS: {
        const float s = size * 0.32f;
        const float level = type == NK_SYMBOL_UNDERSCORE ? y + s : y;
        nk_soft_line(out, x - s, level, x + s, level, line, foreground);
        if (type == NK_SYMBOL_PLUS)
            nk_soft_line(out, x, y - s, x, y + s, line, foreground);
    } break;
    case NK_SYMBOL_CIRCLE_SOLID:
        nk_fill_circle(out, content, foreground);
        break;
    case NK_SYMBOL_CIRCLE_OUTLINE:
        nk_fill_circle(out, content, foreground);
        nk_fill_circle(out, nk_shrink_rect(content, NK_MAX(border_width, 1)),
            background);
        break;
    case NK_SYMBOL_RECT_SOLID:
        nk_fill_rect(out, content, size / 6, foreground);
        break;
    case NK_SYMBOL_RECT_OUTLINE:
        nk_fill_rect(out, content, size / 6, foreground);
        nk_fill_rect(out, nk_shrink_rect(content, NK_MAX(border_width, 1)),
            size / 8, background);
        break;
    case NK_SYMBOL_TRIANGLE_UP:
    case NK_SYMBOL_TRIANGLE_DOWN:
    case NK_SYMBOL_TRIANGLE_LEFT:
    case NK_SYMBOL_TRIANGLE_RIGHT: {
        const enum nk_heading heading = (type == NK_SYMBOL_TRIANGLE_RIGHT) ? NK_RIGHT :
            (type == NK_SYMBOL_TRIANGLE_LEFT) ? NK_LEFT:
            (type == NK_SYMBOL_TRIANGLE_UP) ? NK_UP: NK_DOWN;
        struct nk_vec2 points[3];
        nk_symbol_arrow(points, content, 0, heading);
        nk_soft_polygon(out, points, 3, size / 5, foreground);
    } break;
    case NK_SYMBOL_TRIANGLE_UP_OUTLINE:
    case NK_SYMBOL_TRIANGLE_DOWN_OUTLINE:
    case NK_SYMBOL_TRIANGLE_LEFT_OUTLINE:
    case NK_SYMBOL_TRIANGLE_RIGHT_OUTLINE: {
        const enum nk_heading heading = (type == NK_SYMBOL_TRIANGLE_RIGHT_OUTLINE) ? NK_RIGHT :
            (type == NK_SYMBOL_TRIANGLE_LEFT_OUTLINE) ? NK_LEFT:
            (type == NK_SYMBOL_TRIANGLE_UP_OUTLINE) ? NK_UP: NK_DOWN;
        struct nk_vec2 points[3];
        int i;
        nk_symbol_arrow(points, content, line / 2, heading);
        for (i = 0; i < 3; ++i) {
            const struct nk_vec2 from = points[i], to = points[(i + 1) % 3];
            nk_soft_line(out, from.x, from.y, to.x, to.y, line, foreground);
        }
    } break;
    case NK_SYMBOL_CHEVRON_UP:
    case NK_SYMBOL_CHEVRON_DOWN: {
        const float wide = size * 0.36f;
        const float deep = size * (type == NK_SYMBOL_CHEVRON_UP ? -0.18f : 0.18f);
        nk_soft_line(out, x - wide, y - deep, x, y + deep, line, foreground);
        nk_soft_line(out, x, y + deep, x + wide, y - deep, line, foreground);
    } break;
    case NK_SYMBOL_CHEVRON_LEFT:
    case NK_SYMBOL_CHEVRON_RIGHT: {
        const float tall = size * 0.36f;
        const float deep = size * (type == NK_SYMBOL_CHEVRON_LEFT ? -0.18f : 0.18f);
        nk_soft_line(out, x - deep, y - tall, x + deep, y, line, foreground);
        nk_soft_line(out, x + deep, y, x - deep, y + tall, line, foreground);
    } break;
    case NK_SYMBOL_HAMBURGER: {
        const float s = size * 0.38f;
        int i;
        for (i = -1; i <= 1; ++i) {
            const float level = y + (float)i * size * 0.3f;
            nk_soft_line(out, x - s, level, x + s, level, line, foreground);
        }
    } break;
    case NK_SYMBOL_NONE:
    case NK_SYMBOL_MAX: break;
    default:
        nk_draw_icon(out, type, content, border_width, foreground);
        break;
    }
}
