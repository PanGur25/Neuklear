/*
 * neuklear_system_cocoa_border.h - a window whose size is changed at its border, the
 * part without Cocoa. neuklear_system_cocoa.h includes this file itself.
 *
 * Cocoa would do that in a loop of its own that ends with the button; until then the
 * program draws nothing. So the border follows the mouse here, a step in every frame.
 *
 * All places are those of Cocoa: y goes upwards.
 */
enum nkp_edge {
    NKP_EDGE_LEFT = 1, NKP_EDGE_RIGHT = 2, NKP_EDGE_BOTTOM = 4, NKP_EDGE_TOP = 8
};

struct nkp_border {
    int edges; /* that are held, 0: none */
    struct nk_rect frame; /* of the window, when it was taken */
    struct nk_vec2 mouse; /* on the screen, at the same time */
};

/* The edges under the mouse; its place is counted from the lower left corner. */
static int
nkp_edges_at(struct nk_vec2 mouse, float width, float height)
{
    const float edge = 3, corner = 12; /* pixels inside of the window */
    const float left = mouse.x, right = width - mouse.x;
    const float bottom = mouse.y, top = height - mouse.y;
    float reach_x = edge, reach_y = edge;
    int edges = 0;
    if (NK_MIN(left, right) >= edge && NK_MIN(bottom, top) >= edge) return 0;
    /* near a corner both of its edges are meant */
    if (NK_MIN(left, right) < edge) reach_y = corner;
    if (NK_MIN(bottom, top) < edge) reach_x = corner;
    if (left < reach_x) edges |= NKP_EDGE_LEFT;
    else if (right < reach_x) edges |= NKP_EDGE_RIGHT;
    if (bottom < reach_y) edges |= NKP_EDGE_BOTTOM;
    else if (top < reach_y) edges |= NKP_EDGE_TOP;
    return edges;
}

/* The frame that belongs to this place of the mouse. The other edges stay. */
static struct nk_rect
nkp_border_frame(const struct nkp_border *b, struct nk_vec2 mouse, struct nk_vec2 least)
{
    const float x = mouse.x - b->mouse.x, y = mouse.y - b->mouse.y;
    struct nk_rect r = b->frame;
    if (b->edges & NKP_EDGE_LEFT) r.w -= x;
    if (b->edges & NKP_EDGE_RIGHT) r.w += x;
    if (b->edges & NKP_EDGE_BOTTOM) r.h -= y;
    if (b->edges & NKP_EDGE_TOP) r.h += y;
    r.w = NK_MAX(r.w, least.x);
    r.h = NK_MAX(r.h, least.y);
    if (b->edges & NKP_EDGE_LEFT) r.x = b->frame.x + b->frame.w - r.w;
    if (b->edges & NKP_EDGE_BOTTOM) r.y = b->frame.y + b->frame.h - r.h;
    return r;
}
