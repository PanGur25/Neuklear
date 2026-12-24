/*
 * sequencer.h - the sequencer. Part of test_editors.c.
 */

static struct nk_sequencer sequencer;
static struct nk_sequence_item kinds[2];
static int sequencer_changes;
static struct nk_rect sequencer_at = {0, 0, 710, 400};
static void build_sequencer(void)
{
    place(sequencer_at.x, sequencer_at.y, sequencer_at.w, sequencer_at.h);
    sequencer_changes |= nk_sequencer_show(&ctx, "sequencer", &sequencer);
    nk_layout_space_end(&ctx);
}
static float left_of_time, pixels;
static float time_x(float frame_number) { return left_of_time + frame_number * pixels; }

static void reset_sequencer(void)
{
    struct nk_curve *curve;
    struct nk_sequence_item *item;
    struct nksq_time t;
    nk_sequence_item_init(&kinds[0], "Camera", 0, 30);
    nk_sequence_item_init(&kinds[1], "Music", 0, 10);
    nk_sequencer_init(&sequencer, 0, 100);
    sequencer.kinds = kinds;
    sequencer.kind_count = 2;
    item = nk_sequencer_add(&sequencer, &kinds[0]);
    item->start = 20;
    item->end = 40;
    curve = nk_sequence_item_curve(item, "X", nk_rgb(255, 0, 0));
    nk_curve_add(curve, nk_vec2(20, 0));
    nk_curve_add(curve, nk_vec2(60, 1));
    nk_curve_editor_fit(&item->editor, item->curves, 1);
    nk_sequencer_add(&sequencer, &kinds[1]);
    build = build_sequencer;
    go(899, 899, 0);
    sequencer_changes = 0;
    /* the group has a border, but no padding */
    left_of_time = sequencer.names_width + ctx.style.window.padding.x +
        ctx.style.window.group_border;
    t = nksq_time(&sequencer, left_of_time, sequencer_at.w - 2 * ctx.style.window.group_border -
        sequencer.names_width - ctx.style.window.scrollbar_size.x);
    pixels = t.scale;
}
#define ROW(n) (ctx.style.window.padding.y + 22 + (float)(n) * 20 + 10)

static void test_items(void)
{
    static struct nk_sequencer s;
    struct nk_sequence_item item;
    int i;
    nk_sequencer_init(&s, 0, 100);
    nk_sequence_item_init(&item, "A", 5, 5);
    CHECK(item.end == 6);
    for (i = 0; i < NK_SEQUENCER_CURVES; ++i)
        CHECK(nk_sequence_item_curve(&item, "c", nk_rgb(0, 0, 0)) != 0);
    CHECK(!nk_sequence_item_curve(&item, "c", nk_rgb(0, 0, 0)));
    for (i = 0; i < NK_SEQUENCER_ITEMS; ++i) CHECK(nk_sequencer_add(&s, &item) != 0);
    CHECK(!nk_sequencer_add(&s, &item) && s.count == NK_SEQUENCER_ITEMS);
    s.selected = 5;
    nk_sequencer_remove(&s, 2);
    CHECK(s.selected == 4 && s.count == NK_SEQUENCER_ITEMS - 1);
    nk_sequencer_insert(&s, 0, &s.items[3]);
    CHECK(s.selected == 5);
    nk_sequencer_remove(&s, 5);
    CHECK(s.selected == -1);
    nk_sequencer_remove(&s, -1);
    nk_sequencer_remove(&s, 1000);
    while (s.count) nk_sequencer_remove(&s, 0);
    nk_sequencer_look_at(&s, 25, 50);
    CHECK(NEAR(s.view.begin, 0.25) && NEAR(s.view.end, 0.5));
}
static void test_sequencer(void)
{
    struct nk_sequence_item *item = &sequencer.items[0];
    const float header = ctx.style.window.padding.y + 10;
    reset_sequencer();

    /* the ruler sets the frame */
    click(time_x(50), header, 0);
    CHECK(sequencer.frame == 50 && sequencer_changes == NK_SEQUENCER_FRAME);
    drag(time_x(50), header, time_x(500), header, LEFT);
    CHECK(sequencer.frame == 100);

    /* the bar: its middle, its ends, and its borders */
    sequencer_changes = 0;
    drag(time_x(30), ROW(0), time_x(40), ROW(0), LEFT);
    CHECK(item->start == 30 && item->end == 50);
    CHECK(sequencer_changes == (NK_SEQUENCER_ITEMS_CHANGED | NK_SEQUENCER_SELECTED));
    CHECK(sequencer.selected == 0);
    drag(time_x(30) + 1, ROW(0), time_x(25) + 1, ROW(0), LEFT);
    CHECK(item->start == 25 && item->end == 50);
    drag(time_x(50) - 1, ROW(0), time_x(10), ROW(0), LEFT);
    CHECK(item->start == 25 && item->end == 26); /* never empty */
    drag(time_x(26) - 1, ROW(0), time_x(60), ROW(0), LEFT);
    drag(time_x(40), ROW(0), time_x(-90), ROW(0), LEFT);
    CHECK(item->start == 0 && item->end == 35);
    CHECK(sequencer.items[1].start == 0 && sequencer.items[1].end == 10);

    /* + and - of a row */
    click(ctx.style.window.padding.x + 200 - 32, ROW(0), 0);
    CHECK(sequencer.count == 3 && sequencer.items[1].end == 35);
    CHECK(!strcmp(sequencer.items[1].name, "Camera") && !strcmp(sequencer.items[2].name, "Music"));
    click(ctx.style.window.padding.x + 200 - 12, ROW(0), 0);
    CHECK(sequencer.count == 2 && !strcmp(sequencer.items[1].name, "Music"));

    /* copy and paste */
    click(ctx.style.window.padding.x + 60, ROW(1), 0);
    CHECK(sequencer.selected == 1);
    click(ctx.style.window.padding.x + 200 - 22 - 96 + 20, header, 0);
    CHECK(sequencer.has_copy);
    click(ctx.style.window.padding.x + 200 - 22 - 48 + 20, header, 0);
    CHECK(sequencer.count == 3 && sequencer.selected == 2);
    CHECK(!strcmp(sequencer.items[2].name, "Music"));

    /* the menu adds at the present frame, but not over the end */
    sequencer.frame = 95;
    click(ctx.style.window.padding.x + 200 - 12, header, 0);
    frame(0);
    click(ctx.style.window.padding.x + 200, header + 30, 0);
    CHECK(sequencer.count == 4 && !strcmp(sequencer.items[3].name, "Camera"));
    CHECK(sequencer.items[3].start == 70 && sequencer.items[3].end == 100);

    /* zoom and move */
    reset_sequencer();
    go(time_x(50), ROW(5), 0);
    frame_with(CTRL, NK_KEY_NONE, 4);
    CHECK(sequencer.view.end - sequencer.view.begin < 0.6f);
    CHECK(NEAR((sequencer.view.begin + sequencer.view.end) / 2, 0.5));
    {
        const float before = sequencer.view.begin;
        drag(time_x(50), ROW(5), time_x(60), ROW(5), MIDDLE);
        CHECK(sequencer.view.begin < before - 0.02f);
    }

    /* open a row: its curve can be changed there */
    reset_sequencer();
    double_click(ctx.style.window.padding.x + 60, ROW(0));
    CHECK(item->open);
    {
        const struct nk_curve_editor *e = &item->editor;
        const float y = ROW(1) - 10 + e->high.y / (e->high.y - e->low.y) * sequencer.curves_height;
        drag(time_x(20), y, time_x(30), y, LEFT);
        CHECK(item->curves[0].points[0].x == 30 && item->curves[0].points[1].x == 60);
        CHECK(item->start == 20);
    }
    click(ctx.style.window.padding.x + 5, ROW(0), 0);
    CHECK(!item->open);
    click(ctx.style.window.padding.x + 8, header, 0);
    CHECK(sequencer.closed);
    frame(0);

    /* nonsense from the program, and places that are too small */
    reset_sequencer();
    sequencer.frame_max = -5;
    sequencer.selected = 99;
    frame(0);
    CHECK(sequencer.frame_max == 1 && sequencer.selected == -1);
    sequencer_at.w = 60;
    frame(0);
    sequencer_at.h = 10;
    frame(0);
    sequencer_at.w = 710;
    sequencer_at.h = 400;
    while (sequencer.count) nk_sequencer_remove(&sequencer, 0);
    frame(0);
}
