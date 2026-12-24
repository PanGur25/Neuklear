/*
 * random.h - somebody drags wildly for a long time. Part of test_dock.c.
 */

static nk_bool own_windows_wanted;
/* Somebody drags wildly for a long time. */
static void test_random(void)
{
    int i;
    float x = 500, y = 350;
    nk_bool down = nk_false;
    open_stage();
    own_windows = own_windows_wanted;
    srand(7);
    for (i = 0; i < 60000; ++i) {
        switch (rand() % 12) {
        case 0: down = !down; break;
        case 1: { /* go where something happens */
            const int p = rand() % dock.panel_count;
            struct nk_rect r = dock.panels[p].tab;
            const struct nk_window *win = nk_window_find(&ctx, dock.panels[p].name);
            if (dock.panels[p].node == NK_DOCK_NONE) break;
            if (rand() % 4 == 0 && win) {r = win->bounds; r.h = 25;}
            else if (rand() % 3 == 0) r = nk_dock_pin(nk_dock_bar(&ctx.style, &dock.nodes[dock.panels[p].node]));
            x = middle(r).x; y = middle(r).y;
        } break;
        case 2: {
            const int g = nk_dock_group_at(&dock, nk_vec2(x, y));
            const struct nk_rect r = rand() % 2 && g != NK_DOCK_NONE ?
                nk_dock_cross_guide(&dock, &ctx.style, g, (enum nk_dock_side)(rand() % 5)) :
                nk_dock_edge_guide(&dock, &ctx.style, (enum nk_dock_side)(rand() % 4));
            x = middle(r).x; y = middle(r).y;
        } break;
        case 3: x = (float)(rand() % 1200 - 100); y = (float)(rand() % 900 - 100); break;
        case 4: if (rand() % 20 == 0) built[rand() % PANELS] ^= 1; break;
        case 5: if (rand() % 20 == 0) {area_w = (float)(rand() % 1400); area_h = (float)(rand() % 1000);} break;
        case 6: if (rand() % 100 == 0) extra_window = !extra_window; break;
        default: x += (float)(rand() % 21 - 10); y += (float)(rand() % 21 - 10);
        }
        step(x, y, down);
        if (i % 20 == 0) check_tree();
        if (i % 500 == 0) {
            static char text[4096];
            strcpy(text, layout());
            CHECK(nk_dock_load(&dock, text, strlen(text)) && !strcmp(text, layout()));
        }
    }
    close_stage();
}
