/*
 * last_item.h - questions to the last element: nk_item_is_hovered, nk_item_is_pressed
 * and nk_item_is_changed, and nk_hold_mouse, which goes with them. Part of test_focus.c.
 */

enum item { BEFORE, PICTURE, OFF, INSIDE, GROUP, CHOICE, AFTER, UPPER, ITEMS };
static struct { nk_bool hovered, pressed, right; } items[ITEMS];
static struct nk_rect item_places[ITEMS];
static nk_bool upper_shown, choice_open, hold_wanted;
static int item_choice, before_clicks;

static void
ask_item(enum item which)
{
    items[which].hovered = nk_item_is_hovered(ctx);
    items[which].pressed = nk_item_is_pressed(ctx, NK_BUTTON_LEFT);
    items[which].right = nk_item_is_pressed(ctx, NK_BUTTON_RIGHT);
}

#define ITEM(which) item_places[which] = nk_widget_bounds(ctx)
static void
last_items(void)
{
    struct nk_rect own;
    memset(items, 0, sizeof(items));
    choice_open = nk_false;
    if (nk_begin(ctx, "Items", nk_rect(0, 0, 300, 600), 0)) {
        CHECK(!nk_item_is_hovered(ctx) && !nk_item_is_pressed(ctx, NK_BUTTON_LEFT));
        nk_layout_row_dynamic(ctx, 30, 1);
        ITEM(BEFORE); if (nk_button_label(ctx, "Before")) ++before_clicks; ask_item(BEFORE);
        ITEM(PICTURE); nk_widget(&own, ctx); ask_item(PICTURE); /* an own element */
        if (items[PICTURE].right && hold_wanted) nk_hold_mouse(ctx);
        nk_widget_disable_begin(ctx);
        ITEM(OFF); nk_button_label(ctx, "Off");
        nk_widget_disable_end(ctx);
        ask_item(OFF);
        nk_layout_row_dynamic(ctx, 100, 1);
        ITEM(GROUP);
        if (nk_group_begin(ctx, "Group", 0)) {
            nk_layout_row_dynamic(ctx, 300, 1); /* goes on below the group */
            ITEM(INSIDE); nk_button_label(ctx, "Inside"); ask_item(INSIDE);
            nk_group_end(ctx);
        }
        ask_item(GROUP);
        nk_layout_row_dynamic(ctx, 30, 1);
        ITEM(CHOICE);
        if (nk_combo_begin_label(ctx, "Choose", nk_vec2(200, 200))) {
            choice_open = nk_true;
            nk_layout_row_dynamic(ctx, 30, 1);
            if (nk_combo_item_label(ctx, "One", NK_TEXT_LEFT)) ++item_choice;
            nk_combo_end(ctx);
        }
        ask_item(CHOICE);
        ITEM(AFTER); nk_label(ctx, "After", NK_TEXT_LEFT); ask_item(AFTER);
    }
    nk_end(ctx);
    if (!upper_shown) return;
    if (nk_begin(ctx, "Upper", nk_rect(0, 0, 200, 100), 0)) {
        nk_layout_row_dynamic(ctx, 60, 1);
        ITEM(UPPER); nk_button_label(ctx, "Upper"); ask_item(UPPER);
    }
    nk_end(ctx);
}

static void
over(enum item which, nk_bool down)
{
    const struct nk_rect r = item_places[which];
    mouse(r.x + r.w * 0.5f, r.y + 10, down);
}

/* Which ones have the mouse, one bit for each. */
static int
hovered_items(void)
{
    int i, all = 0;
    for (i = 0; i < ITEMS; ++i) if (items[i].hovered) all |= 1 << i;
    return all;
}
static int
pressed_items(void)
{
    int i, all = 0;
    for (i = 0; i < ITEMS; ++i) if (items[i].pressed) all |= 1 << i;
    return all;
}

static void
test_last_item(void)
{
    struct nk_rect r;
    printf("questions to the last element\n");
    upper_shown = hold_wanted = nk_false;
    start(last_items);
    frame();
    over(BEFORE, nk_false); CHECK(hovered_items() == 1 << BEFORE && !pressed_items());
    over(PICTURE, nk_false); CHECK(hovered_items() == 1 << PICTURE);
    over(OFF, nk_false); CHECK(!hovered_items());
    over(INSIDE, nk_false); CHECK(hovered_items() == (1 << INSIDE | 1 << GROUP));
    over(CHOICE, nk_false); CHECK(hovered_items() == 1 << CHOICE);
    over(AFTER, nk_false); CHECK(hovered_items() == 1 << AFTER);
    /* pressed there, then the mouse goes away */
    over(PICTURE, nk_true); CHECK(pressed_items() == 1 << PICTURE);
    over(BEFORE, nk_true); CHECK(pressed_items() == 1 << PICTURE && !items[PICTURE].hovered);
    mouse(900, 900, nk_true); CHECK(pressed_items() == 1 << PICTURE && !hovered_items());
    mouse(900, 900, nk_false); CHECK(!pressed_items());
    over(PICTURE, nk_false); CHECK(!pressed_items());

    /* an open list has the mouse, whatever is built before or after it */
    over(CHOICE, nk_true); over(CHOICE, nk_false);
    CHECK(choice_open);
    over(PICTURE, nk_false); CHECK(choice_open && !hovered_items());
    over(AFTER, nk_false); CHECK(choice_open && !hovered_items());
    /* the click that closes it is for nobody else */
    over(PICTURE, nk_true); CHECK(!choice_open && !hovered_items() && !pressed_items());
    over(PICTURE, nk_true); CHECK(!hovered_items() && !pressed_items());
    over(PICTURE, nk_false); over(PICTURE, nk_false);
    CHECK(hovered_items() == 1 << PICTURE);
    /* the same for a choice in it, which lies over the element after it */
    over(CHOICE, nk_true); over(CHOICE, nk_false);
    CHECK(choice_open);
    r = item_places[CHOICE];
    mouse(r.x + 50, r.y + 50, nk_false); CHECK(!hovered_items());
    mouse(r.x + 50, r.y + 50, nk_true); CHECK(!hovered_items() && !pressed_items());
    mouse(r.x + 50, r.y + 50, nk_false); CHECK(!pressed_items());
    CHECK(item_choice == 1);
    mouse(r.x + 50, r.y + 50, nk_false);
    CHECK(!choice_open && hovered_items() == 1 << AFTER);

    /* another window above it */
    upper_shown = nk_true;
    frame();
    over(UPPER, nk_false); frame();
    CHECK(hovered_items() == 1 << UPPER);
    over(UPPER, nk_true); CHECK(pressed_items() == 1 << UPPER);
    over(UPPER, nk_false);
    upper_shown = nk_false;
    nk_free(ctx);
}

/* The right button on the picture, as for a camera. */
static void
right(float x, float y, nk_bool down)
{
    nk_input_begin(ctx);
    nk_input_motion(ctx, (int)x, (int)y);
    if (ctx->input.mouse.grabbed) ctx->input.mouse.pos = ctx->input.mouse.prev;
    nk_input_button(ctx, NK_BUTTON_RIGHT, (int)ctx->input.mouse.pos.x,
        (int)ctx->input.mouse.pos.y, down);
    if (ctx->input.mouse.ungrab) CHECK(!ctx->input.mouse.grabbed);
    nk_input_end(ctx);
    frame();
}

static void
test_hold_mouse(void)
{
    const struct nk_mouse *m;
    float x, y;
    int i;
    printf("the mouse is held\n");
    hold_wanted = nk_true;
    start(last_items);
    frame();
    m = &ctx->input.mouse;
    x = (float)(int)(item_places[PICTURE].x + 50);
    y = (float)(int)(item_places[PICTURE].y + 10);
    right(x, y, nk_false); CHECK(!m->grabbed);
    right(x, y, nk_true); CHECK(m->grabbed && items[PICTURE].right);
    for (i = 0; i < 100; ++i) { /* far more than the window is wide */
        right(x + 10, y - 2, nk_true);
        CHECK(m->grabbed && m->delta.x == 10 && m->delta.y == -2);
        CHECK(m->pos.x == x && m->pos.y == y);
    }
    right(x, y, nk_false); /* the last frame does not ask for it */
    CHECK(!m->grabbed && m->pos.x == x && m->pos.y == y);
    right(x + 5, y, nk_false); CHECK(!m->grabbed && !m->ungrab && m->pos.x == x + 5);
    hold_wanted = nk_false;
    nk_free(ctx);
}

/* In every frame with a new value, not by the program. */
static void
test_changed(void)
{
    const struct nk_rect *at = &places[SLIDER];
    int i;
    printf("the last value was changed\n");
    start_values();
    CHECK(!changes[SLIDER]);
    mouse(at->x + at->w * 0.21f, at->y + 12, nk_false);
    mouse(at->x + at->w * 0.21f, at->y + 12, nk_true);
    memset(changes, 0, sizeof(changes));
    for (i = 1; i <= 5; ++i) {
        mouse(at->x + at->w * (0.21f + 0.1f * (float)i), at->y + 12, nk_true);
        CHECK(changes[SLIDER] == i);
    }
    mouse(at->x + at->w * 0.71f, at->y + 12, nk_true); /* it does not move */
    CHECK(changes[SLIDER] == 5);
    mouse(at->x + at->w * 0.71f, at->y + 12, nk_false);
    CHECK(changes[SLIDER] == 5);
    dragged_value = 3;
    frame();
    CHECK(changes[SLIDER] == 5);
    click(places[CHECK]); CHECK(changes[CHECK] == 1);
    click(places[FIRST]); CHECK(changes[FIRST] == 0);
    type("b"); CHECK(changes[FIRST] == 1);
    type("c"); CHECK(changes[FIRST] == 2);
    memset(ends, 0, sizeof(ends));
    for (i = 0; i < VALUES; ++i)
        CHECK(!changes[i] || i == SLIDER || i == CHECK || i == FIRST);
    nk_free(ctx);
}
