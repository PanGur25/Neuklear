/*
 * stage.h - one frame, the mouse and the keys. Part of test_editors.c.
 */

static struct nk_context ctx;
static struct nk_user_font font;
static float width(nk_handle handle, float height, const char *s, int len)
{ NK_UNUSED(handle); NK_UNUSED(s); return (float)len * (height > 13 ? 9.0f : 7.0f); }

enum { LEFT = 1, RIGHT = 2, MIDDLE = 4, SHIFT = 8, CTRL = 16, DOUBLE = 32 };

/* Fills the window; everything lies in it without any space around. */
static void (*build)(void);
static struct nk_vec2 pointer;
static struct nk_style style_before;

static void frame_with(int held, enum nk_keys key, float wheel)
{
    const int x = (int)pointer.x, y = (int)pointer.y;
    nk_input_begin(&ctx);
    nk_input_motion(&ctx, x, y);
    nk_input_button(&ctx, NK_BUTTON_LEFT, x, y, (held & LEFT) != 0);
    nk_input_button(&ctx, NK_BUTTON_RIGHT, x, y, (held & RIGHT) != 0);
    nk_input_button(&ctx, NK_BUTTON_MIDDLE, x, y, (held & MIDDLE) != 0);
    nk_input_button(&ctx, NK_BUTTON_DOUBLE, x, y, (held & DOUBLE) != 0);
    nk_input_key(&ctx, NK_KEY_SHIFT, (held & SHIFT) != 0);
    nk_input_key(&ctx, NK_KEY_CTRL, (held & CTRL) != 0);
    if (key) nk_input_key(&ctx, key, 1);
    if (wheel != 0) nk_input_scroll(&ctx, nk_vec2(0, wheel));
    nk_input_end(&ctx);
    if (nk_begin(&ctx, "W", nk_rect(0, 0, 900, 900), NK_WINDOW_NO_SCROLLBAR)) {
        style_before = ctx.style;
        build();
        CHECK(!memcmp(&style_before, &ctx.style, sizeof(style_before)));
    }
    nk_end(&ctx);
    nk_clear(&ctx);
    if (key) {
        nk_input_begin(&ctx);
        nk_input_key(&ctx, key, 0);
        nk_input_end(&ctx);
    }
}
static void frame(int held) { frame_with(held, NK_KEY_NONE, 0); }
static void press_key(enum nk_keys key) { frame_with(0, key, 0); }
static void go(float x, float y, int held)
{
    pointer = nk_vec2(x, y);
    frame(held);
}
static void click(float x, float y, int more)
{
    go(x, y, more);
    frame(LEFT | more);
    frame(more);
}
static void double_click(float x, float y)
{
    click(x, y, 0);
    frame(LEFT | DOUBLE);
    frame(0);
}
static void drag(float x, float y, float to_x, float to_y, int button)
{
    go(x, y, 0);
    frame(button);
    go((x + to_x) / 2, (y + to_y) / 2, button);
    go(to_x, to_y, button);
    frame(0);
}
/* The first element of the window gets the focus. */
static void focus_first(void)
{
    go(899, 899, 0);
    ctx.active->focus.item.id = 0;
    memset(&ctx.active->focus.bounds, 0, sizeof(ctx.active->focus.bounds));
    press_key(NK_KEY_TAB);
    frame(0);
}
static void place(float x, float y, float w, float h)
{
    nk_layout_space_begin(&ctx, NK_STATIC, 890, 1);
    nk_layout_space_push(&ctx, nk_rect(x, y, w, h));
}
