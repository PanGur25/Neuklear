/*
 * vector.h - the vector editor. Part of test_editors.c.
 */

static struct nk_vector_editor vector_editor;
static int vector_commits;
static void build_vector(void)
{
    place(100, 100, 600, 400);
    nk_vector_editor_canvas(&ctx, &vector_editor);
    nk_layout_space_end(&ctx);
    vector_commits += vector_editor.committed != 0;
}
static float vector_x, vector_y; /* of the corner */
static void vector_click(float x, float y, int more) { click(vector_x + x, vector_y + y, more); }
static void vector_drag(float x, float y, float to_x, float to_y)
{ drag(vector_x + x, vector_y + y, vector_x + to_x, vector_y + to_y, LEFT); }

static void reset_vector(void)
{
    nk_vector_editor_init(&vector_editor);
    build = build_vector;
    go(899, 899, 0);
    vector_x = 100 + ctx.style.window.padding.x;
    vector_y = 100 + ctx.style.window.padding.y;
    vector_commits = 0;
}
static void test_path(void)
{
    static struct nk_vector_path path;
    struct nk_vec2 points[64];
    CHECK(nk_vector_path_pieces(&path) == 0 && nk_vector_path_flatten(&path, 8, points, 64) == 0);
    path.count = 3;
    path.anchors[0].at = nk_vec2(0, 0);
    path.anchors[1].at = nk_vec2(30, 0);
    path.anchors[2].at = nk_vec2(30, 30);
    CHECK(nk_vector_path_pieces(&path) == 2);
    CHECK(nk_vector_path_flatten(&path, 8, points, 64) == 3);
    path.closed = nk_true;
    CHECK(nk_vector_path_pieces(&path) == 3);
    CHECK(nk_vector_path_flatten(&path, 8, points, 64) == 4 && points[3].x == 0);
    path.anchors[0].out = nk_vec2(0, -30);
    path.anchors[1].in = nk_vec2(0, -30);
    CHECK(NEAR(nk_vector_path_point(&path, 0, 0.5f).x, 15));
    CHECK(NEAR(nk_vector_path_point(&path, 0, 0.5f).y, -22.5));
    CHECK(nk_vector_path_flatten(&path, 8, points, 64) == 11);
    CHECK(nk_vector_path_flatten(&path, 8, points, 5) == 5);
}
static void test_vector(void)
{
    struct nk_vector_editor *e = &vector_editor;
    int i;
    reset_vector();
    e->tool = NK_VECTOR_PEN;
    vector_click(50, 50, 0);
    CHECK(e->path.count == 1 && NEAR(e->path.anchors[0].at.x, 50) && vector_commits == 1);
    vector_drag(150, 50, 180, 90); /* pulls the handles out */
    CHECK(e->path.count == 2 && vector_commits == 2);
    CHECK(NEAR(e->path.anchors[1].out.x, 30) && NEAR(e->path.anchors[1].in.y, -40));
    go(vector_x + 150, vector_y + 200, 0);
    frame(LEFT);
    go(vector_x + 190, vector_y + 203, LEFT | SHIFT); /* nearly to the right: exactly */
    frame(SHIFT);
    CHECK(e->path.count == 3 && NEAR(e->path.anchors[2].out.y, 0));
    CHECK(e->path.anchors[2].out.x > 39);
    vector_click(50, 50, 0);
    CHECK(e->path.closed && e->path.count == 3 && e->last == NK_VECTOR_CLOSE);
    vector_click(400, 300, 0); /* it is closed: nothing more */
    CHECK(e->path.count == 3);
    CHECK(nk_vector_editor_undo_steps(e) == 4);
    nk_vector_editor_undo(e);
    CHECK(!e->path.closed && e->path.count == 3);
    nk_vector_editor_undo(e);
    nk_vector_editor_undo(e);
    CHECK(e->path.count == 1);
    nk_vector_editor_redo(e);
    CHECK(e->path.count == 2);

    /* a new step after undoing: the others are gone */
    nk_vector_editor_clear(e);
    nk_vector_editor_redo(e);
    CHECK(e->path.count == 0);

    /* select, move, handles */
    reset_vector();
    nk_vector_editor_seed(e);
    vector_drag(230, 170, 250, 190);
    CHECK(NEAR(e->path.anchors[0].at.x, 250) && NEAR(e->path.anchors[1].at.x, 322));
    CHECK(e->path.anchors[0].selected && e->last == NK_VECTOR_MOVE_ANCHOR);
    vector_drag(200, 100, 340, 210); /* a box */
    CHECK(e->path.anchors[0].selected && e->path.anchors[1].selected);
    CHECK(!e->path.anchors[2].selected);
    vector_drag(250, 190, 260, 190);
    CHECK(NEAR(e->path.anchors[0].at.x, 260) && NEAR(e->path.anchors[1].at.x, 332));
    vector_click(322 + 10, 170, SHIFT);
    CHECK(e->path.anchors[0].selected && !e->path.anchors[1].selected);
    i = nk_vector_editor_undo_steps(e);
    vector_click(332, 170, 0); /* a click alone is no step */
    CHECK(nk_vector_editor_undo_steps(e) == i && e->path.anchors[1].selected);
    vector_drag(332 + 31, 170 + 46, 332 + 60, 170);
    CHECK(NEAR(e->path.anchors[1].out.x, 60) && NEAR(e->path.anchors[1].out.y, 0));
    CHECK(NEAR(e->path.anchors[1].in.x, -35)); /* a corner */
    nk_vector_editor_set_kind(e, NK_VECTOR_ALIGNED);
    CHECK(NEAR(e->path.anchors[1].in.y, 0) && NEAR(e->path.anchors[1].in.x, -57.8));
    nk_vector_editor_set_kind(e, NK_VECTOR_MIRRORED);
    vector_drag(332 + 60, 170, 332, 170 + 50);
    CHECK(NEAR(e->path.anchors[1].in.y, -50) && NEAR(e->path.anchors[1].in.x, 0));
    nk_vector_editor_delete_handles(e);
    CHECK(e->path.anchors[1].in.y == 0 && e->path.anchors[0].out.y != 0);
    nk_vector_editor_add_handles(e);
    CHECK(e->path.anchors[1].out.x > 0);
    press_key(NK_KEY_DEL);
    CHECK(e->path.count == 2);
    press_key(NK_KEY_TEXT_UNDO);
    CHECK(e->path.count == 3);
    press_key(NK_KEY_TEXT_REDO);
    CHECK(e->path.count == 2);

    /* the view */
    reset_vector();
    nk_vector_editor_seed(e);
    go(vector_x + 230, vector_y + 170, 0);
    frame_with(0, NK_KEY_NONE, 5);
    CHECK(e->zoom > 1.5f && NEAR(e->scrolling.x + 230 / e->zoom, 230));
    {
        const struct nk_vec2 before = e->scrolling;
        const float zoom = e->zoom;
        drag(vector_x + 10, vector_y + 10, vector_x + 40, vector_y + 30, MIDDLE);
        CHECK(NEAR(e->scrolling.x, before.x - 30 / zoom));
        CHECK(NEAR(e->scrolling.y, before.y - 20 / zoom));
    }
    frame_with(0, NK_KEY_NONE, 100);
    CHECK(e->zoom == e->zoom_max);

    /* snapping, and only the keyboard */
    reset_vector();
    nk_vector_editor_seed(e);
    e->snap = nk_true;
    vector_drag(230, 170, 247, 183);
    CHECK(NEAR(e->path.anchors[0].at.x, 240) && NEAR(e->path.anchors[0].at.y, 180));
    e->snap = nk_false;
    nkve_select_only(e, -1);
    focus_first();
    press_key(NK_KEY_ENTER);
    press_key(NK_KEY_RIGHT);
    CHECK(e->path.anchors[0].selected && e->wants_keyboard);
    frame_with(SHIFT, NK_KEY_RIGHT, 0);
    CHECK(e->path.anchors[1].selected && !e->path.anchors[0].selected);
    press_key(NK_KEY_DOWN);
    CHECK(NEAR(e->path.anchors[1].at.y, 171));

    /* more steps than there is room for, more anchors than there is room for */
    reset_vector();
    e->tool = NK_VECTOR_PEN;
    for (i = 0; i < NK_VECTOR_ANCHORS + 5; ++i)
        vector_click((float)(20 + i % 20 * 25), (float)(20 + i / 20 * 25), 0);
    CHECK(e->path.count == NK_VECTOR_ANCHORS);
    CHECK(nk_vector_editor_undo_steps(e) == NK_VECTOR_UNDO);
    for (i = 0; i < NK_VECTOR_UNDO + 5; ++i) nk_vector_editor_undo(e);
    CHECK(e->path.count == NK_VECTOR_ANCHORS - NK_VECTOR_UNDO);
    for (i = 0; i < NK_VECTOR_UNDO + 5; ++i) nk_vector_editor_redo(e);
    CHECK(e->path.count == NK_VECTOR_ANCHORS);
}
static void build_vector_tools(void)
{
    nk_vector_editor_tools(&ctx, &vector_editor);
    nk_layout_row_dynamic(&ctx, 300, 1);
    nk_vector_editor_canvas(&ctx, &vector_editor);
    nk_vector_editor_status(&ctx, &vector_editor);
    vector_commits += vector_editor.committed != 0;
}
static void test_vector_tools(void)
{
    reset_vector();
    build = build_vector_tools;
    click(800, 15, 0); /* Seed */
    CHECK(vector_editor.path.count == 3 && vector_commits == 1);
    CHECK(!vector_editor.changed); /* only in one frame */
    click(620, 15, 0); /* Clear */
    CHECK(vector_editor.path.count == 0 && vector_commits == 2);
    click(200, 15, 0);
    CHECK(vector_editor.tool == NK_VECTOR_PEN);
    click(200, 42, 0);
    CHECK(vector_editor.kind == NK_VECTOR_ALIGNED);
}
