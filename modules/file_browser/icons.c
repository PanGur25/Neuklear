/* The symbols of the file browser: filled shapes with round corners on a sheet
 * of 24 x 24 units, so they stay sharp in any size. Each is drawn in one color
 * and a darker shade of it. */
enum nkfb_icon {
    NKFB_ICON_BACK, NKFB_ICON_FORWARD, NKFB_ICON_UP, NKFB_ICON_REFRESH,
    NKFB_ICON_NEW_FOLDER,
    NKFB_ICON_SEARCH, NKFB_ICON_LIST, NKFB_ICON_TILES, NKFB_ICON_ADD, NKFB_ICON_REMOVE,
    NKFB_ICON_OPENED, NKFB_ICON_CLOSED,
    NKFB_ICON_HOME, NKFB_ICON_DESKTOP, NKFB_ICON_DOWNLOADS, NKFB_ICON_DRIVE,
    NKFB_ICON_FOLDER, NKFB_ICON_FILE, NKFB_ICON_TEXT, NKFB_ICON_SOUND,
    NKFB_ICON_PICTURE, NKFB_ICON_MOVIE,
    NKFB_ICON_FONT, NKFB_ICON_ARCHIVE, NKFB_ICON_PROGRAM
};

#define NKFB_SHAPE_CORNERS 5
#define NKFB_SHAPE_BEND 5 /* points of a round corner */

struct nkfb_sheet {
    struct nk_command_buffer *out;
    float x, y, unit;
};

static struct nk_color
nkfb_icon_shade(struct nk_color c, float part)
{
    c.r = (nk_byte)((float)c.r * part);
    c.g = (nk_byte)((float)c.g * part);
    c.b = (nk_byte)((float)c.b * part);
    return c;
}

/* A convex shape; every corner is rounded, "radius" is where the bend begins. */
static void
nkfb_shape(const struct nkfb_sheet *s, const float *corners, int count, float radius,
    struct nk_color color)
{
    float points[2 * NKFB_SHAPE_CORNERS * NKFB_SHAPE_BEND];
    int c, i, n = 0;
    for (c = 0; c < count; ++c) {
        const float *at = &corners[2 * c];
        const float *next = &corners[2 * ((c + 1) % count)];
        const float *last = &corners[2 * ((c + count - 1) % count)];
        const float to_last = (float)hypot(last[0] - at[0], last[1] - at[1]);
        const float to_next = (float)hypot(next[0] - at[0], next[1] - at[1]);
        const float a = NK_MIN(radius / to_last, 0.5f);
        const float b = NK_MIN(radius / to_next, 0.5f);
        for (i = 0; i < NKFB_SHAPE_BEND; ++i) {
            /* a curve from one side to the other, pulled by the corner */
            const float t = (float)i / (NKFB_SHAPE_BEND - 1);
            const float p = (1 - t) * (1 - t) * a, q = t * t * b;
            points[n++] = s->x + s->unit *
                (at[0] + p * (last[0] - at[0]) + q * (next[0] - at[0]));
            points[n++] = s->y + s->unit *
                (at[1] + p * (last[1] - at[1]) + q * (next[1] - at[1]));
        }
    }
    nk_fill_polygon(s->out, points, n / 2, color);
}

static void
nkfb_shape_box(const struct nkfb_sheet *s, float x, float y, float w, float h,
    float radius, struct nk_color color)
{
    float c[8];
    c[0] = x;     c[1] = y;     c[2] = x + w; c[3] = y;
    c[4] = x + w; c[5] = y + h; c[6] = x;     c[7] = y + h;
    nkfb_shape(s, c, 4, radius, color);
}

static void
nkfb_shape_triangle(const struct nkfb_sheet *s, float x0, float y0, float x1, float y1,
    float x2, float y2, float radius, struct nk_color color)
{
    float c[6];
    c[0] = x0; c[1] = y0; c[2] = x1; c[3] = y1; c[4] = x2; c[5] = y2;
    nkfb_shape(s, c, 3, radius, color);
}

static void
nkfb_shape_dot(const struct nkfb_sheet *s, float x, float y, float radius,
    struct nk_color color)
{
    float points[48];
    int i;
    for (i = 0; i < 24; ++i) {
        const float angle = (float)i * 2 * NK_PI / 24;
        points[2*i] = s->x + s->unit * (x + radius * (float)cos(angle));
        points[2*i+1] = s->y + s->unit * (y + radius * (float)sin(angle));
    }
    nk_fill_polygon(s->out, points, 24, color);
}

/* A bar from point to point. */
static void
nkfb_shape_bar(const struct nkfb_sheet *s, float x0, float y0, float x1, float y1,
    float width, struct nk_color color)
{
    const float length = (float)hypot(x1 - x0, y1 - y0);
    const float x = (x1 - x0) / length * width / 2;
    const float y = (y1 - y0) / length * width / 2;
    float c[8];
    c[0] = x0 - x + y; c[1] = y0 - y - x; c[2] = x1 + x + y; c[3] = y1 + y - x;
    c[4] = x1 + x - y; c[5] = y1 + y + x; c[6] = x0 - x - y; c[7] = y0 - y + x;
    nkfb_shape(s, c, 4, width * 0.4f, color);
}

/* A part of a ring; the angles are in degrees, clockwise from the right. */
static void
nkfb_shape_ring(const struct nkfb_sheet *s, float x, float y, float radius, float width,
    int from, int to, struct nk_color color)
{
    const float in = radius - width / 2, out = radius + width / 2;
    int at;
    for (at = from; at < to; at += 15) {
        /* the pieces overlap a little, so that no seam is seen */
        const float a = (float)at * NK_PI / 180;
        const float b = (float)(at + 17) * NK_PI / 180;
        float p[8];
        p[0] = x + in * (float)cos(a);  p[1] = y + in * (float)sin(a);
        p[2] = x + out * (float)cos(a); p[3] = y + out * (float)sin(a);
        p[4] = x + out * (float)cos(b); p[5] = y + out * (float)sin(b);
        p[6] = x + in * (float)cos(b);  p[7] = y + in * (float)sin(b);
        nkfb_shape(s, p, 4, 0, color);
    }
}

/* A sheet of paper with a folded corner. */
static void
nkfb_shape_paper(const struct nkfb_sheet *s, struct nk_color color)
{
    static const float paper[] = {4,2, 14,2, 20,8, 20,22, 4,22};
    nkfb_shape(s, paper, 5, 2, color);
    nkfb_shape_triangle(s, 14, 2, 20, 8, 14, 8, 0.8f, nkfb_icon_shade(color, 0.6f));
}

static void
nkfb_shape_folder(const struct nkfb_sheet *s, struct nk_color color)
{
    const struct nk_color back = nkfb_icon_shade(color, 0.72f);
    nkfb_shape_box(s, 2, 3.5f, 9.5f, 8, 2, back);
    nkfb_shape_box(s, 2, 6, 20, 12, 2, back);
    nkfb_shape_box(s, 2, 9, 20, 11.5f, 2, color);
}

static void
nkfb_draw_icon(struct nk_command_buffer *out, enum nkfb_icon icon, struct nk_rect r,
    struct nk_color color)
{
    const struct nk_color dark = nkfb_icon_shade(color, 0.35f);
    struct nkfb_sheet sheet;
    const struct nkfb_sheet *s = &sheet;
    int i;
    sheet.out = out;
    sheet.unit = NK_MIN(r.w, r.h) / 24;
    sheet.x = r.x + r.w / 2 - 12 * sheet.unit;
    sheet.y = r.y + r.h / 2 - 12 * sheet.unit;

    switch (icon) {
    case NKFB_ICON_BACK:
        nkfb_shape_triangle(s, 2, 12, 12, 3, 12, 21, 2, color);
        nkfb_shape_box(s, 10, 9, 12, 6, 1.5f, color);
        break;
    case NKFB_ICON_FORWARD:
        nkfb_shape_triangle(s, 22, 12, 12, 21, 12, 3, 2, color);
        nkfb_shape_box(s, 2, 9, 12, 6, 1.5f, color);
        break;
    case NKFB_ICON_UP:
        nkfb_shape_triangle(s, 12, 2, 21, 12, 3, 12, 2, color);
        nkfb_shape_box(s, 9, 10, 6, 12, 1.5f, color);
        break;
    case NKFB_ICON_REFRESH:
        nkfb_shape_ring(s, 12, 12.5f, 7.5f, 3.5f, 20, 305, color);
        nkfb_shape_triangle(s, 13.5f, 9, 22, 1.5f, 22, 11, 1, color);
        break;
    case NKFB_ICON_NEW_FOLDER:
        nkfb_shape_folder(s, color);
        nkfb_shape_bar(s, 12, 11.5f, 12, 18, 2.6f, dark);
        nkfb_shape_bar(s, 8.75f, 14.75f, 15.25f, 14.75f, 2.6f, dark);
        break;
    case NKFB_ICON_SEARCH:
        nkfb_shape_ring(s, 10, 10, 6, 3.2f, 0, 360, color);
        nkfb_shape_bar(s, 15.5f, 15.5f, 20, 20, 4, color);
        break;
    case NKFB_ICON_LIST:
        for (i = 0; i < 3; ++i) {
            const float y = 3.5f + 6.5f * (float)i;
            nkfb_shape_box(s, 2, y, 4, 4, 1.2f, color);
            nkfb_shape_box(s, 8, y, 14, 4, 1.2f, color);
        }
        break;
    case NKFB_ICON_TILES:
        for (i = 0; i < 4; ++i)
            nkfb_shape_box(s, i & 1 ? 13.0f : 3.0f, i & 2 ? 13.0f : 3.0f, 8, 8, 2,
                color);
        break;
    case NKFB_ICON_ADD:
        nkfb_shape_bar(s, 12, 5, 12, 19, 4, color);
        nkfb_shape_bar(s, 5, 12, 19, 12, 4, color);
        break;
    case NKFB_ICON_REMOVE:
        nkfb_shape_bar(s, 6.5f, 6.5f, 17.5f, 17.5f, 4, color);
        nkfb_shape_bar(s, 17.5f, 6.5f, 6.5f, 17.5f, 4, color);
        break;
    case NKFB_ICON_OPENED:
        nkfb_shape_triangle(s, 4, 8, 20, 8, 12, 18, 2, color);
        break;
    case NKFB_ICON_CLOSED:
        nkfb_shape_triangle(s, 8, 4, 18, 12, 8, 20, 2, color);
        break;
    case NKFB_ICON_HOME:
        nkfb_shape_box(s, 4.5f, 9, 15, 12.5f, 2, color);
        nkfb_shape_triangle(s, 12, 1, 24, 12.5f, 0, 12.5f, 1.5f, color);
        nkfb_shape_box(s, 9.5f, 14, 5, 7.5f, 1, dark);
        break;
    case NKFB_ICON_DESKTOP:
        nkfb_shape_box(s, 1.5f, 3, 21, 14.5f, 2.5f, color);
        nkfb_shape_box(s, 4, 5.5f, 16, 9.5f, 1, dark);
        nkfb_shape_box(s, 10, 17, 4, 3, 0, color);
        nkfb_shape_box(s, 6.5f, 19, 11, 2.5f, 1, color);
        break;
    case NKFB_ICON_DOWNLOADS:
        nkfb_shape_box(s, 9.5f, 2, 5, 9, 1.2f, color);
        nkfb_shape_triangle(s, 4.5f, 8.5f, 19.5f, 8.5f, 12, 16.5f, 1.5f, color);
        nkfb_shape_box(s, 2.5f, 18, 19, 4, 1.5f, color);
        break;
    case NKFB_ICON_DRIVE:
        nkfb_shape_box(s, 2, 5, 20, 14, 3, color);
        nkfb_shape_box(s, 5, 13, 8, 2.5f, 1, dark);
        nkfb_shape_dot(s, 17.5f, 14.25f, 1.7f, dark);
        break;
    case NKFB_ICON_FOLDER:
        nkfb_shape_folder(s, color);
        break;
    case NKFB_ICON_FILE:
        nkfb_shape_paper(s, color);
        break;
    case NKFB_ICON_TEXT:
        nkfb_shape_paper(s, color);
        for (i = 0; i < 3; ++i)
            nkfb_shape_box(s, 7, 10.5f + 3.5f * (float)i, i < 2 ? 10.0f : 6.0f, 1.8f,
                0.6f, dark);
        break;
    case NKFB_ICON_SOUND: {
        static const float beam[] = {8,5, 21,2, 21,7, 8,10};
        nkfb_shape(s, beam, 4, 1, color);
        nkfb_shape_box(s, 8, 6, 2.8f, 12, 0, color);
        nkfb_shape_box(s, 18.2f, 4, 2.8f, 12, 0, color);
        nkfb_shape_dot(s, 7, 18, 3.8f, color);
        nkfb_shape_dot(s, 17.2f, 16, 3.8f, color);
    } break;
    case NKFB_ICON_PICTURE:
        nkfb_shape_box(s, 1.5f, 3.5f, 21, 17, 2.5f, color);
        nkfb_shape_triangle(s, 9, 8.5f, 15.5f, 18, 3.5f, 18, 1, dark);
        nkfb_shape_triangle(s, 15.5f, 11.5f, 20.5f, 18, 10.5f, 18, 1, dark);
        nkfb_shape_dot(s, 17, 8, 1.9f, dark);
        break;
    case NKFB_ICON_MOVIE:
        nkfb_shape_box(s, 1.5f, 3.5f, 21, 17, 2.5f, color);
        for (i = 0; i < 6; ++i)
            nkfb_shape_box(s, i & 1 ? 18.6f : 3.2f, 5.7f + 5 * (float)(i / 2),
                2.2f, 2.6f, 0.5f, dark);
        nkfb_shape_triangle(s, 9, 7.5f, 16.5f, 12, 9, 16.5f, 1, dark);
        break;
    case NKFB_ICON_FONT:
        nkfb_shape_box(s, 3, 3, 18, 4.5f, 1, color);
        nkfb_shape_box(s, 3, 3, 3, 7, 1, color);
        nkfb_shape_box(s, 18, 3, 3, 7, 1, color);
        nkfb_shape_box(s, 9.8f, 4, 4.4f, 17, 0.5f, color);
        nkfb_shape_box(s, 7.5f, 18.5f, 9, 3, 1, color);
        break;
    case NKFB_ICON_ARCHIVE:
        nkfb_shape_box(s, 3, 8, 18, 13, 2.5f, nkfb_icon_shade(color, 0.78f));
        nkfb_shape_box(s, 1.5f, 3.5f, 21, 6.5f, 2, color);
        nkfb_shape_box(s, 8.5f, 12.5f, 7, 3, 1.2f, dark);
        break;
    case NKFB_ICON_PROGRAM:
        nkfb_shape_box(s, 1.5f, 3, 21, 18, 2.5f, color);
        nkfb_shape_box(s, 3.5f, 7.5f, 17, 11.5f, 1, dark);
        nkfb_shape_bar(s, 7, 10.5f, 10, 13.2f, 2.2f, color);
        nkfb_shape_bar(s, 10, 13.2f, 7, 16, 2.2f, color);
        nkfb_shape_box(s, 12.5f, 14.8f, 5, 2.2f, 0.6f, color);
        break;
    }
}
