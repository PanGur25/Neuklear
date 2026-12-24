/* The same gradients for GDI, GDI+ and Xlib: drawn into 200 x 200 pixels, checked
 * pixel by pixel. The test gives pixel(): the colour at a place as 0xRRGGBB. */

static unsigned long pixel(void *target, int x, int y);

static int
gradient_near(void *target, int x, int y, int r, int g, int b)
{
    const unsigned long c = pixel(target, x, y);
    const int dr = (int)(c >> 16 & 0xff) - r;
    const int dg = (int)(c >> 8 & 0xff) - g;
    const int db = (int)(c & 0xff) - b;
    const int ok = dr*dr <= 36 && dg*dg <= 36 && db*db <= 36;
    if (!ok) printf("  at %d,%d: %06lx, wanted %02x%02x%02x\n", x, y, c, r, g, b);
    return ok;
}

static void
gradient_draw(struct nk_context *ctx)
{
    const struct nk_color red = {255, 0, 0, 255}, green = {0, 255, 0, 255};
    const struct nk_color blue = {0, 0, 255, 255}, white = {255, 255, 255, 255};
    const struct nk_color black = {0, 0, 0, 255}, clear = {0, 0, 0, 0};
    const struct nk_rect all = {0, 0, 200, 200};
    ctx->style.window.fixed_background = nk_style_item_color(black);
    if (nk_begin(ctx, "gradients", all, NK_WINDOW_NO_SCROLLBAR)) {
        struct nk_command_buffer *out = nk_window_get_canvas(ctx);
        nk_push_scissor(out, all);
        /* the corners go round */
        nk_fill_rect_multi_color(out, nk_rect(10, 10, 80, 80), red, green, blue, white);
        /* something below is seen through it */
        nk_fill_rect(out, nk_rect(110, 10, 80, 80), 0, white);
        nk_fill_rect_multi_color(out, nk_rect(110, 10, 80, 80), clear, clear, black, black);
        /* over the edge of the picture */
        nk_fill_rect_multi_color(out, nk_rect(150, 150, 100, 100), green, green, green, green);
        nk_fill_rect_multi_color(out, nk_rect(-50, 95, 60, 10), blue, blue, blue, blue);
        nk_push_scissor(out, nk_rect(10, 110, 40, 80));
        nk_fill_rect_multi_color(out, nk_rect(10, 110, 130, 80), white, white, white, white);
    }
    nk_end(ctx);
}

static void
gradient_check(void *target)
{
    CHECK(gradient_near(target, 10, 10, 255, 0, 0));
    CHECK(gradient_near(target, 89, 10, 0, 255, 0));
    CHECK(gradient_near(target, 89, 89, 0, 0, 255));
    CHECK(gradient_near(target, 10, 89, 255, 255, 255));
    CHECK(gradient_near(target, 50, 50, 127, 127, 127));
    CHECK(gradient_near(target, 150, 11, 252, 252, 252)); /* GDI+ smooths the edge */
    CHECK(gradient_near(target, 150, 50, 126, 126, 126));
    CHECK(gradient_near(target, 150, 89, 0, 0, 0));
    CHECK(gradient_near(target, 199, 199, 0, 255, 0));
    CHECK(gradient_near(target, 0, 100, 0, 0, 255));
    CHECK(gradient_near(target, 30, 150, 255, 255, 255));
    CHECK(gradient_near(target, 100, 150, 0, 0, 0)); /* cut off */
}

/* The colour picker is made of such gradients, one over the other. */
static struct nk_rect picker_bounds;
static void
picker_draw(struct nk_context *ctx)
{
    struct nk_colorf red = {1, 0, 0, 1};
    if (nk_begin(ctx, "picker", nk_rect(0, 0, 200, 200), NK_WINDOW_NO_SCROLLBAR)) {
        nk_layout_row_dynamic(ctx, 150, 1);
        picker_bounds = nk_widget_bounds(ctx);
        nk_color_pick(ctx, &red, NK_RGB);
    }
    nk_end(ctx);
}
static void
picker_check(void *target)
{
    const int left = (int)picker_bounds.x + 8;
    const int top = (int)picker_bounds.y + 8;
    const int low = (int)(picker_bounds.y + picker_bounds.h) - 12;
    const unsigned long light = pixel(target, left, top);
    const unsigned long full = pixel(target, left + 100, top);
    const unsigned long dark = pixel(target, left, low);
    CHECK((light >> 16) > 220 && (light & 0xff) > 200);
    CHECK((full >> 16) > 220 && (full & 0xff) < 100);
    CHECK((dark >> 16) < 40 && (dark & 0xff) < 40);
}
