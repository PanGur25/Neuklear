/*
 * neuklear_gdip_draw.h - draws the shapes, texts and images. neuklear_gdip.h
 * includes this file itself, it is not meant to be included by programs.
 */

static ARGB convert_color(struct nk_color c)
{
    return (c.a << 24) | (c.r << 16) | (c.g << 8) | c.b;
}

static void
nk_gdip_scissor(float x, float y, float w, float h)
{
    GdipSetClipRectI(gdip.memory, (INT)x, (INT)y, (INT)(w + 1), (INT)(h + 1), CombineModeReplace);
}

static void
nk_gdip_stroke_line(float x0, float y0, float x1,
    float y1, unsigned int line_thickness, struct nk_color col)
{
    GdipSetPenWidth(gdip.pen, (REAL)line_thickness);
    GdipSetPenColor(gdip.pen, convert_color(col));
    GdipDrawLine(gdip.memory, gdip.pen, x0, y0, x1, y1);
}

static void
nk_gdip_stroke_rect(short x, short y, unsigned short w,
    unsigned short h, unsigned short r, unsigned short line_thickness, struct nk_color col)
{
    GdipSetPenWidth(gdip.pen, (REAL)line_thickness);
    GdipSetPenColor(gdip.pen, convert_color(col));
    if (r == 0) {
        GdipDrawRectangleI(gdip.memory, gdip.pen, x, y, w, h);
    } else {
        INT d = 2 * r;
        GdipDrawArcI(gdip.memory, gdip.pen, x, y, d, d, 180, 90);
        GdipDrawLineI(gdip.memory, gdip.pen, x + r, y, x + w - r, y);
        GdipDrawArcI(gdip.memory, gdip.pen, x + w - d, y, d, d, 270, 90);
        GdipDrawLineI(gdip.memory, gdip.pen, x + w, y + r, x + w, y + h - r);
        GdipDrawArcI(gdip.memory, gdip.pen, x + w - d, y + h - d, d, d, 0, 90);
        GdipDrawLineI(gdip.memory, gdip.pen, x, y + r, x, y + h - r);
        GdipDrawArcI(gdip.memory, gdip.pen, x, y + h - d, d, d, 90, 90);
        GdipDrawLineI(gdip.memory, gdip.pen, x + r, y + h, x + w - r, y + h);
    }
}

static void
nk_gdip_fill_rect(short x, short y, unsigned short w,
    unsigned short h, unsigned short r, struct nk_color col)
{
    GdipSetSolidFillColor(gdip.brush, convert_color(col));
    if (r == 0) {
        GdipFillRectangleI(gdip.memory, gdip.brush, x, y, w, h);
    } else {
        INT d = 2 * r;
        GdipFillRectangleI(gdip.memory, gdip.brush, x + r, y, w - d, h);
        GdipFillRectangleI(gdip.memory, gdip.brush, x, y + r, r, h - d);
        GdipFillRectangleI(gdip.memory, gdip.brush, x + w - r, y + r, r, h - d);
        GdipFillPieI(gdip.memory, gdip.brush, x, y, d, d, 180, 90);
        GdipFillPieI(gdip.memory, gdip.brush, x + w - d, y, d, d, 270, 90);
        GdipFillPieI(gdip.memory, gdip.brush, x + w - d, y + h - d, d, d, 0, 90);
        GdipFillPieI(gdip.memory, gdip.brush, x, y + h - d, d, d, 90, 90);
    }
}

static BOOL
SetPoint(POINT *p, LONG x, LONG y)
{
    if (!p)
        return FALSE;
    p->x = x;
    p->y = y;
    return TRUE;
}

static void
nk_gdip_fill_triangle(float x0, float y0, float x1,
    float y1, float x2, float y2, struct nk_color col)
{
    PointF points[3];

    points[0].X = x0 - 0.5f; points[0].Y = y0 - 0.5f;
    points[1].X = x1 - 0.5f; points[1].Y = y1 - 0.5f;
    points[2].X = x2 - 0.5f; points[2].Y = y2 - 0.5f;

    GdipSetSolidFillColor(gdip.brush, convert_color(col));
    GdipFillPolygon(gdip.memory, gdip.brush, points, 3, FillModeAlternate);
}

static void
nk_gdip_stroke_triangle(float x0, float y0, float x1,
    float y1, float x2, float y2, unsigned short line_thickness, struct nk_color col)
{
    PointF points[4];

    points[0].X = x0; points[0].Y = y0;
    points[1].X = x1; points[1].Y = y1;
    points[2].X = x2; points[2].Y = y2;
    points[3].X = x0; points[3].Y = y0;

    GdipSetPenWidth(gdip.pen, (REAL)line_thickness);
    GdipSetPenColor(gdip.pen, convert_color(col));
    GdipDrawPolygon(gdip.memory, gdip.pen, points, 4);
}

static void
nk_gdip_fill_polygon(const struct nk_vec2 *pnts, int count, struct nk_color col)
{
    int i = 0;
    #define MAX_POINTS 64
    PointF points[MAX_POINTS];
    GdipSetSolidFillColor(gdip.brush, convert_color(col));
    for (i = 0; i < count && i < MAX_POINTS; ++i) {
        /* GDI+ counts from pixel centres, a filled shape from corners */
        points[i].X = pnts[i].x - 0.5f;
        points[i].Y = pnts[i].y - 0.5f;
    }
    GdipFillPolygon(gdip.memory, gdip.brush, points, i, FillModeAlternate);
    #undef MAX_POINTS
}

static void
nk_gdip_stroke_polygon(const struct nk_vec2 *pnts, int count,
    unsigned short line_thickness, struct nk_color col)
{
    GdipSetPenWidth(gdip.pen, (REAL)line_thickness);
    GdipSetPenColor(gdip.pen, convert_color(col));
    if (count > 0) {
        int i;
        for (i = 1; i < count; ++i)
            GdipDrawLine(gdip.memory, gdip.pen, pnts[i-1].x, pnts[i-1].y, pnts[i].x, pnts[i].y);
        GdipDrawLine(gdip.memory, gdip.pen, pnts[count-1].x, pnts[count-1].y, pnts[0].x, pnts[0].y);
    }
}

static void
nk_gdip_stroke_polyline(const struct nk_vec2 *pnts,
    int count, unsigned short line_thickness, struct nk_color col)
{
    GdipSetPenWidth(gdip.pen, (REAL)line_thickness);
    GdipSetPenColor(gdip.pen, convert_color(col));
    if (count > 0) {
        int i;
        for (i = 1; i < count; ++i)
            GdipDrawLine(gdip.memory, gdip.pen, pnts[i-1].x, pnts[i-1].y, pnts[i].x, pnts[i].y);
    }
}

static void
nk_gdip_fill_circle(short x, short y, unsigned short w,
    unsigned short h, struct nk_color col)
{
    GdipSetSolidFillColor(gdip.brush, convert_color(col));
    GdipFillEllipseI(gdip.memory, gdip.brush, x, y, w, h);
}

static void
nk_gdip_stroke_circle(short x, short y, unsigned short w,
    unsigned short h, unsigned short line_thickness, struct nk_color col)
{
    GdipSetPenWidth(gdip.pen, (REAL)line_thickness);
    GdipSetPenColor(gdip.pen, convert_color(col));
    GdipDrawEllipseI(gdip.memory, gdip.pen, x, y, w, h);
}

static void
nk_gdip_stroke_curve(struct nk_vec2 p1,
    struct nk_vec2 p2, struct nk_vec2 p3, struct nk_vec2 p4,
    unsigned short line_thickness, struct nk_color col)
{
    GdipSetPenWidth(gdip.pen, (REAL)line_thickness);
    GdipSetPenColor(gdip.pen, convert_color(col));
    GdipDrawBezier(gdip.memory, gdip.pen, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, p4.x, p4.y);
}

static void
nk_gdip_fill_arc(short cx, short cy, unsigned short r, float amin, float adelta, struct nk_color col)
{
    GdipSetSolidFillColor(gdip.brush, convert_color(col));
    GdipFillPieI(gdip.memory, gdip.brush, cx - r, cy - r, r * 2, r * 2, (REAL)(amin * (180/M_PI)), (REAL)(adelta * (180/M_PI)));
}

static void
nk_gdip_stroke_arc(short cx, short cy, unsigned short r, float amin, float adelta, unsigned short line_thickness, struct nk_color col)
{
    GdipSetPenWidth(gdip.pen, (REAL)line_thickness);
    GdipSetPenColor(gdip.pen, convert_color(col));
    GdipDrawPieI(gdip.memory, gdip.pen, cx - r, cy - r, r * 2, r * 2, (REAL)(amin * (180/M_PI)), (REAL)(adelta * (180/M_PI)));
}

static void
nk_gdip_draw_text(short x, short y, unsigned short w, unsigned short h,
    const char *text, int len, GdipFont *font, struct nk_color cbg, struct nk_color cfg)
{
    int wsize;
    WCHAR* wstr;
    RectF layout;

    layout.X = x;
    layout.Y = y;
    layout.Width = w;
    layout.Height = h;

    if(!text || !font || !len) return;

    wsize = MultiByteToWideChar(CP_UTF8, 0, text, len, NULL, 0);
    wstr = (WCHAR*)_alloca(wsize * sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, text, len, wstr, wsize);

    GdipSetSolidFillColor(gdip.brush, convert_color(cfg));
    GdipDrawString(gdip.memory, wstr, wsize, font->handle, &layout, gdip.format, gdip.brush);
}

static void
nk_gdip_draw_turned_text(const struct nk_command_text *t)
{
    const int up = t->turn == NK_TEXT_UPWARD;
    GdipTranslateWorldTransform(gdip.memory, (REAL)(up ? t->x : t->x + t->w),
        (REAL)(up ? t->y + t->h : t->y), 0);
    GdipRotateWorldTransform(gdip.memory, up ? -90.0f : 90.0f, 0);
    nk_gdip_draw_text(0, 0, t->h, t->w, t->string, t->length,
        (GdipFont*)t->font->userdata.ptr, t->background, t->foreground);
    GdipResetWorldTransform(gdip.memory);
}

static void
nk_gdip_rect_multi_color(const struct nk_command_rect_multi_color *q)
{
    GpRect clip;
    GpBitmap *bitmap;
    nk_uint *pixels;
    RECT seen, all;
    int w, h;

    if (GdipGetVisibleClipBoundsI(gdip.memory, &clip)) return;
    SetRect(&seen, clip.X, clip.Y, clip.X + clip.Width, clip.Y + clip.Height);
    SetRect(&all, q->x, q->y, q->x + q->w, q->y + q->h);
    if (!IntersectRect(&seen, &seen, &all)) return;
    w = seen.right - seen.left;
    h = seen.bottom - seen.top;

    pixels = (nk_uint*)malloc((size_t)w * h * sizeof(nk_uint));
    if (!pixels) return;
    nk_gradient_fill(q, seen.left, seen.top, w, h, pixels);
    if (!GdipCreateBitmapFromScan0(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)pixels, &bitmap)) {
        GdipDrawImageRectI(gdip.memory, bitmap, seen.left, seen.top, w, h);
        GdipDisposeImage(bitmap);
    }
    free(pixels); /* the picture has used them until now */
}

static void
nk_gdip_draw_image(short x, short y, unsigned short w, unsigned short h,
    struct nk_image img, struct nk_color col)
{
    GpImage *image = img.handle.ptr;
    GdipDrawImageRectI(gdip.memory, image, x, y, w, h);
}

static void
nk_gdip_clear(struct nk_color col)
{
    GdipGraphicsClear(gdip.memory, convert_color(col));
}

static void
nk_gdip_blit(GpGraphics *graphics)
{
    GdipDrawImageI(graphics, gdip.bitmap, 0, 0);
}
