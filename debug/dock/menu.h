/*
 * menu.h - a menu above the docked panels, in a window that is built before the dock.
 * Part of test_dock.c.
 */

static nk_bool menu_open(void) { return menu_items[0].w > 0; }

/* Opens the menu, its bar begins at x. */
static void open_menu(float x)
{
    struct nk_vec2 p;
    menu_x = x;
    rest(3);
    p = middle(menu_button);
    click(p.x, p.y);
    CHECK(menu_open());
}
/* Nothing below has got anything. */
static void check_untouched(const char *before)
{
    int i;
    CHECK(!strcmp(before, layout()));
    CHECK(dock.action == NK_DOCK_IDLE);
    for (i = 0; i < PANELS; ++i) CHECK(!pressed_button[i] && !hovered_button[i]);
    CHECK(slider_value == 50);
}

static void test_menu(void)
{
    /* over the tabs at the left, the splitter, the scene, the floating window */
    static const float places[] = {0, 40, 200, 300, 640};
    char before[4096];
    int turn, place, item, i;
    for (turn = 0; turn < 2; ++turn) {
        open_stage();
        nk_dock_float(&dock, "Colors", nk_rect(620, 5, 300, 300));
        dock_first = turn;
        for (place = 0; place < (int)NK_LEN(places); ++place) {
            for (item = 0; item < MENU_ITEMS; ++item) {
                struct nk_vec2 p;
                /* a click */
                slider_value = 50;
                open_menu(places[place]);
                p = middle(menu_items[item]);
                strcpy(before, layout());
                step(p.x, p.y, nk_false);
                check_untouched(before);
                menu_chosen = -1;
                step(p.x, p.y, nk_true);
                check_untouched(before);
                step(p.x, p.y, nk_true);
                check_untouched(before);
                step(p.x, p.y, nk_false);
                CHECK(menu_chosen == item && !menu_open());
                CHECK(!strcmp(before, layout()) && slider_value == 50);

                /* the button stays down and the mouse goes on */
                open_menu(places[place]);
                p = middle(menu_items[item]);
                step(p.x, p.y, nk_false);
                for (i = 0; i < 6; ++i) {
                    step(p.x + (float)i * 15, p.y + (float)i, nk_true);
                    check_untouched(before);
                }
                step(p.x + 90, p.y, nk_false);
                CHECK(!strcmp(before, layout()) && slider_value == 50);
                rest(2);
            }
        }
        /* everything works again */
        menu_x = -1;
        rest(3);
        scene_presses = 0;
        click(button[SCENE].x + 20, button[SCENE].y + 10);
        CHECK(scene_presses == 1);
        CHECK(shown[FILES]);
        click(middle(tab(OBJECTS)).x, middle(tab(OBJECTS)).y);
        CHECK(shown[OBJECTS] && !shown[FILES]);
        dock_first = nk_false;
        close_stage();
    }
}
