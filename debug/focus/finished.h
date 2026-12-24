/*
 * finished.h - the end of a change, see nk_widget_edit_finished. Part of test_focus.c.
 */

enum value { SLIDER, KNOB, PROGRESS, NUMBER, REAL, COLOR, CHECK, RADIO, SELECT, LIST,
    FIRST, SECOND, LONG, AGAIN, VALUES };
static int ends[VALUES], changes[VALUES], holds[VALUES], buttons_ends;
static float whole_per_pixel = 1;
static struct nk_rect places[VALUES], beside_place;
static float dragged_value, again_value, real_value;
static int knob_value, whole_value, list_value;
static nk_size progress_value;
static struct nk_colorf color_value;
static nk_bool check_value, radio_value, select_value, values_hidden, leave_fields;
static char first_text[32], second_text[32], long_text[64];
static nk_flags second_flags;

static void
ask_end(enum value which)
{
    if (nk_widget_edit_finished(ctx)) ++ends[which];
    if (nk_item_is_changed(ctx)) ++changes[which];
    if (nk_item_is_pressed(ctx, NK_BUTTON_LEFT)) ++holds[which];
}

#define PLACE(which) places[which] = nk_widget_bounds(ctx)
static void
values(void)
{
    static const char *const names[] = {"One", "Two", "Three"};
    if (nk_begin(ctx, "Values", nk_rect(0, 0, 300, 800), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        if (leave_fields) nk_edit_unfocus(ctx);
        leave_fields = nk_false;
        if (!values_hidden) {
            PLACE(SLIDER); nk_slider_float(ctx, 0, &dragged_value, 100, 1); ask_end(SLIDER);
        } else nk_spacing(ctx, 1); /* nothing else comes under the mouse */
        PLACE(KNOB); nk_knob_int(ctx, 0, &knob_value, 100, 1, NK_DOWN, 60); ask_end(KNOB);
        PLACE(PROGRESS); nk_progress(ctx, &progress_value, 100, 1); ask_end(PROGRESS);
        PLACE(NUMBER); nk_property_int(ctx, "Number", 0, &whole_value, 100, 1, whole_per_pixel);
        ask_end(NUMBER);
        PLACE(REAL); nk_property_float(ctx, "Real", 0, &real_value, 100, 1, 1);
        ask_end(REAL);
        PLACE(CHECK); nk_checkbox_label(ctx, "Check", &check_value); ask_end(CHECK);
        PLACE(RADIO); if (nk_option_label(ctx, "Radio", radio_value)) radio_value = nk_true;
        ask_end(RADIO);
        PLACE(SELECT); nk_selectable_label(ctx, "Select", NK_TEXT_LEFT, &select_value);
        ask_end(SELECT);
        PLACE(LIST); nk_combobox(ctx, names, 3, &list_value, 20, nk_vec2(200, 200));
        ask_end(LIST);
        PLACE(FIRST);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, first_text, 32, 0);
        ask_end(FIRST);
        PLACE(SECOND);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD | second_flags, second_text, 32, 0);
        ask_end(SECOND);
        nk_button_label(ctx, "Button");
        if (nk_widget_edit_finished(ctx)) ++buttons_ends;
        /* the same number as the first slider, only its place differs */
        if (!values_hidden) {
            PLACE(AGAIN); ctx->item_address = &dragged_value;
            nk_slider_float(ctx, 0, &again_value, 100, 1); ask_end(AGAIN);
        }
        nk_layout_row_dynamic(ctx, 60, 1);
        PLACE(LONG);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_BOX, long_text, 64, 0); ask_end(LONG);
        nk_layout_row_dynamic(ctx, 120, 1);
        PLACE(COLOR); nk_color_pick(ctx, &color_value, NK_RGBA); ask_end(COLOR);
    }
    nk_end(ctx);
    if (nk_begin(ctx, "Beside", nk_rect(400, 0, 100, 100), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        beside_place = nk_widget_bounds(ctx);
        nk_button_label(ctx, "Other");
        if (nk_widget_edit_finished(ctx)) ++buttons_ends;
    }
    nk_end(ctx);
}

/* So many ends since the last question, and only of this one. */
static nk_bool
ended(enum value which, int count)
{
    int i, others_ended = buttons_ends;
    const nk_bool right = ends[which] == count;
    for (i = 0; i < VALUES; ++i) if (i != (int)which) others_ended += ends[i];
    if (!right || others_ended)
        printf("  value %d: %d ends, others %d\n", (int)which, ends[which], others_ended);
    memset(ends, 0, sizeof(ends));
    buttons_ends = 0;
    return right && !others_ended;
}

static void
mouse(float x, float y, nk_bool down)
{
    nk_input_begin(ctx);
    nk_input_motion(ctx, (int)x, (int)y);
    nk_input_button(ctx, NK_BUTTON_LEFT, (int)x, (int)y, down);
    nk_input_end(ctx);
    frame();
}

static void
start_values(void)
{
    dragged_value = again_value = real_value = 20;
    knob_value = whole_value = 20;
    progress_value = 20;
    color_value.r = 0.2f; color_value.g = 0.5f; color_value.b = 0.8f; color_value.a = 1;
    check_value = radio_value = select_value = nk_false;
    list_value = 0;
    second_flags = 0;
    strcpy(first_text, "a"); strcpy(second_text, "b"); strcpy(long_text, "c");
    memset(ends, 0, sizeof(ends));
    buttons_ends = 0;
    start(values);
    frame();
    memset(changes, 0, sizeof(changes));
    CHECK(ended(SLIDER, 0));
}

/* What is finished at once. */
static void
test_finished_values(void)
{
    int i;
    printf("the end of a change\n");
    start_values();
    click(places[CHECK]); CHECK(check_value && ended(CHECK, 1));
    click(places[RADIO]); CHECK(radio_value && ended(RADIO, 1));
    click(places[RADIO]); CHECK(radio_value && ended(RADIO, 0)); /* is on already */
    click(places[SELECT]); CHECK(select_value && ended(SELECT, 1));
    click(places[LIST]); CHECK(ended(LIST, 0));
    { struct nk_rect row = places[LIST];
    row.y += 25 + 4 + 24; /* the second one */
    click(row); }
    CHECK(list_value == 1 && ended(LIST, 1));
    /* what the program changes, also what an element puts right by itself */
    dragged_value = 500; progress_value = 500; knob_value = -7; real_value = 12;
    strcpy(first_text, "other");
    frame(); frame();
    CHECK(dragged_value == 100 && progress_value == 100 && ended(SLIDER, 0));
    nk_free(ctx);

    start_values();
    press(NK_KEY_TAB, nk_false);
    for (i = 1; i <= 3; ++i) {
        press(NK_KEY_RIGHT, nk_false);
        CHECK(dragged_value == 20 + (float)i && ended(SLIDER, 1));
    }
    press(NK_KEY_TAB, nk_false); press(NK_KEY_RIGHT, nk_false);
    CHECK(knob_value == 21 && ended(KNOB, 1));
    press(NK_KEY_TAB, nk_false); press(NK_KEY_RIGHT, nk_false);
    CHECK(progress_value == 25 && ended(PROGRESS, 1));
    /* Tab starts typing the number, Escape ends that */
    press(NK_KEY_TAB, nk_false); press(NK_KEY_TEXT_RESET_MODE, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    CHECK(whole_value == 21 && ended(NUMBER, 1));
    press(NK_KEY_TAB, nk_false); press(NK_KEY_TEXT_RESET_MODE, nk_false);
    press(NK_KEY_RIGHT, nk_false);
    CHECK(real_value == 21 && ended(REAL, 1));
    press(NK_KEY_TAB, nk_false); press(NK_KEY_ENTER, nk_false);
    CHECK(check_value && ended(CHECK, 1));
    nk_free(ctx);
}

/* Goes over a value with the mouse: nothing until the button is up. */
static void
drag_over(enum value which, float from, float to)
{
    const struct nk_rect at = places[which];
    const float y = at.y + at.h * 0.5f;
    int i;
    mouse(at.x + at.w * from, y, nk_false);
    mouse(at.x + at.w * from, y, nk_true);
    for (i = 1; i <= 5; ++i)
        mouse(at.x + at.w * (from + (to - from) * (float)i / 5), y, nk_true);
    memset(holds, 0, sizeof(holds));
    frame();
    CHECK(ended(which, 0));
    for (i = 0; i < VALUES; ++i) CHECK(holds[i] == (i == (int)which));
    mouse(at.x + at.w * to, y, nk_false);
    CHECK(ended(which, 1));
    frame(); frame();
    CHECK(ended(which, 0));
}

static void
test_finished_drag(void)
{
    const struct nk_colorf old_color = {0.2f, 0.5f, 0.8f, 1};
    struct nk_rect at;
    struct nk_vec2 padding;
    int i;
    start_values();
    drag_over(SLIDER, 0.21f, 0.6f); CHECK(dragged_value > 50);
    drag_over(AGAIN, 0.21f, 0.6f); CHECK(again_value > 50);
    drag_over(SLIDER, 0.6f, 0.3f); CHECK(dragged_value < 40);
    drag_over(KNOB, 0.48f, 0.55f); CHECK(knob_value != 20);
    drag_over(PROGRESS, 0.2f, 0.6f); CHECK(progress_value > 50);
    drag_over(NUMBER, 0.4f, 0.6f); CHECK(whole_value > 20);
    drag_over(REAL, 0.4f, 0.6f); CHECK(real_value > 20);
    drag_over(COLOR, 0.2f, 0.4f); CHECK(color_value.r != old_color.r);
    drag_over(SLIDER, 0.3f, 1.5f); /* the mouse goes far beyond */
    CHECK(dragged_value == 100);
    /* also if the slider goes up to the edge of its place */
    padding = ctx->style.slider.padding;
    ctx->style.slider.padding = nk_vec2(0, 0);
    drag_over(SLIDER, 0.99f, 0.5f); drag_over(SLIDER, 0.5f, 1.5f);
    { const float y = places[SLIDER].y + 12, x = places[SLIDER].x + places[SLIDER].w - 2;
    mouse(x, y, nk_true); mouse(x - 80, y, nk_true); mouse(x + 80, y, nk_true);
    mouse(x - 40, y, nk_true); CHECK(ended(SLIDER, 0));
    mouse(x - 40, y, nk_false); CHECK(ended(SLIDER, 1)); }
    drag_over(SLIDER, 0.86f, 1.5f);
    ctx->style.slider.padding = padding;

    /* a press without a change is none */
    at = places[SLIDER];
    mouse(at.x + at.w * 0.99f, at.y + 12, nk_false);
    mouse(at.x + at.w * 0.99f, at.y + 12, nk_true);
    mouse(at.x + at.w * 0.99f, at.y + 12, nk_false);
    CHECK(ended(SLIDER, 0));

    /* the button of a number, at once and while it is held */
    at = places[NUMBER];
    i = whole_value;
    mouse(at.x + at.w - 12, at.y + 12, nk_true);
    CHECK(ended(NUMBER, 0));
    mouse(at.x + at.w - 12, at.y + 12, nk_false);
    CHECK(whole_value == i + 1 && ended(NUMBER, 1));

    /* an element that goes away cannot tell; it does not tell later either */
    at = places[SLIDER];
    mouse(at.x + at.w * 0.98f, at.y + 12, nk_true);
    mouse(at.x + at.w * 0.5f, at.y + 12, nk_true);
    values_hidden = nk_true;
    frame();
    mouse(at.x + at.w * 0.5f, at.y + 12, nk_false);
    values_hidden = nk_false;
    frame(); frame();
    CHECK(dragged_value < 90 && ended(SLIDER, 0));
    nk_free(ctx);
}

/* The same way in small steps and at once; the mouse returns between the frames as
 * a window that holds it does. */
static int
drag_whole(int steps, float step)
{
    const struct nk_rect at = places[NUMBER];
    const float x = at.x + at.w * 0.4f, y = at.y + 12;
    int i;
    whole_value = 20;
    mouse(x, y, nk_false);
    mouse(x, y, nk_true);
    for (i = 0; i < steps; ++i) {
        nk_input_begin(ctx);
        nk_input_motion(ctx, (int)(x + step), (int)y);
        ctx->input.mouse.pos = ctx->input.mouse.prev;
        nk_input_end(ctx);
        frame();
    }
    mouse(x, y, nk_false);
    memset(ends, 0, sizeof(ends));
    return whole_value - 20;
}

static void
test_slow_drag(void)
{
    printf("a slow drag of a whole number\n");
    start_values();
    whole_per_pixel = 0.25f;
    CHECK(drag_whole(1, 60) == 15);
    CHECK(drag_whole(60, 1) == 15);
    CHECK(drag_whole(60, -1) == -15);
    CHECK(drag_whole(3, 1) == 0); /* what is left does not stay for the next drag */
    CHECK(drag_whole(3, 1) == 0);
    CHECK(drag_whole(4, 1) == 1);
    whole_per_pixel = 1;
    nk_free(ctx);
}

/* The number itself is at the right, a click there starts typing. */
static void
click_number(enum value which)
{
    struct nk_rect at = places[which];
    at.x += at.w - 40;
    at.w = 20;
    click(at);
}

static void
test_finished_text(void)
{
    start_values();
    /* nothing typed, nothing finished */
    click(places[SECOND]); click(places[FIRST]);
    CHECK(ended(FIRST, 0));

    /* another field takes over, once below and once above */
    type("12"); type("3"); CHECK(ended(FIRST, 0));
    click(places[SECOND]);
    CHECK(!strcmp(first_text, "a123") && ended(FIRST, 1));
    type("45"); CHECK(ended(SECOND, 0));
    click(places[FIRST]); CHECK(!strcmp(second_text, "b45") && ended(SECOND, 1));

    /* Enter; what comes then is another step */
    type("6"); press(NK_KEY_ENTER, nk_false); CHECK(ended(FIRST, 1));
    press(NK_KEY_ENTER, nk_false); CHECK(ended(FIRST, 0));
    type("7"); CHECK(ended(FIRST, 0));
    press(NK_KEY_BACKSPACE, nk_false); CHECK(ended(FIRST, 0));
    press(NK_KEY_TAB, nk_false); CHECK(ended(FIRST, 1));
    type("x"); press(NK_KEY_TEXT_RESET_MODE, nk_false);
    CHECK(!strcmp(second_text, "x") && ended(SECOND, 1));
    second_flags = NK_EDIT_SIG_ENTER;
    click(places[SECOND]); type("y"); press(NK_KEY_ENTER, nk_false);
    CHECK(ended(SECOND, 1));

    /* a new line is not the end */
    click(places[LONG]); type("d"); press(NK_KEY_ENTER, nk_false); type("e");
    CHECK(ended(LONG, 0));
    click(beside_place); CHECK(!strcmp(long_text, "cd\ne") && ended(LONG, 1));
    frame(); CHECK(ended(LONG, 0));

    /* the program ends it */
    click(places[FIRST]); type("8"); leave_fields = nk_true;
    frame(); frame(); CHECK(ended(FIRST, 1));
    /* the program changes the text while it is in use */
    click(places[FIRST]); strcpy(first_text, "new"); frame();
    click(places[SECOND]); CHECK(ended(FIRST, 0));

    /* a number typed in: with Enter, with a click elsewhere, the same once more */
    click_number(NUMBER); type("5"); CHECK(ended(NUMBER, 0));
    press(NK_KEY_ENTER, nk_false); CHECK(whole_value != 20 && ended(NUMBER, 1));
    click_number(NUMBER); type("6"); click_number(REAL);
    CHECK(ended(NUMBER, 1));
    type("7"); click_number(NUMBER); CHECK(ended(REAL, 1));
    press(NK_KEY_ENTER, nk_false); CHECK(ended(NUMBER, 0));
    nk_free(ctx);
}

/* A field that is typed into and scrolled away, and a slider in a popup. */
static nk_bool far_down, in_popup;

static void
scrolled(void)
{
    if (nk_begin(ctx, "Scrolled", nk_rect(0, 0, 200, 100), 0)) {
        nk_layout_row_dynamic(ctx, 25, 1);
        places[FIRST] = nk_widget_bounds(ctx);
        nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD, first_text, 32, 0);
        ask_end(FIRST);
        if (far_down) nk_window_set_scroll(ctx, 0, 100);
        nk_layout_row_dynamic(ctx, 300, 1);
        nk_label(ctx, "long", NK_TEXT_LEFT);
        if (in_popup && nk_popup_begin(ctx, NK_POPUP_STATIC, "Popup", 0,
            nk_rect(0, 0, 150, 60))) {
            nk_layout_row_dynamic(ctx, 25, 1);
            places[SLIDER] = nk_widget_bounds(ctx);
            nk_slider_float(ctx, 0, &dragged_value, 100, 1);
            ask_end(SLIDER);
            nk_popup_end(ctx);
        }
    }
    nk_end(ctx);
}

static void
test_finished_places(void)
{
    strcpy(first_text, "a");
    dragged_value = 20;
    start(scrolled);
    click(places[FIRST]);
    type("b");
    far_down = nk_true;
    frame(); frame();
    CHECK(places[FIRST].y < -25 && ended(FIRST, 0));
    nk_input_begin(ctx);
    nk_input_key(ctx, NK_KEY_TAB, 1);
    nk_input_end(ctx);
    frame(); frame();
    CHECK(!strcmp(first_text, "ab") && ended(FIRST, 1));

    in_popup = nk_true;
    frame(); frame();
    drag_over(SLIDER, 0.21f, 0.6f);
    nk_free(ctx);
}
