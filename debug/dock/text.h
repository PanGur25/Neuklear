/*
 * text.h - layouts as text, and memory. Part of test_dock.c.
 */

static void test_text(void)
{
    static char text[4096], broken[4096];
    nk_size len, i;
    int k;
    struct nk_rect pin;
    open_stage();
    pin = nk_dock_pin(nk_dock_bar(&ctx.style, group(CONSOLE)));
    click(middle(pin).x, middle(pin).y);
    CHECK(nk_dock_float(&dock, "a \\ b\nc", nk_rect(-5, 7, 100, 100)));
    CHECK(nk_dock_place(&dock, "\xD0\x9E\xD0\xB1\xD1\x94\xD0\xBA\xD1\x82\xD0\xB8",
        "Scene", NK_DOCK_RIGHT, 0.4f));
    len = nk_dock_save(&dock, 0, 0);
    CHECK(nk_dock_save(&dock, text, sizeof(text)) == len && strlen(text) == len);
    CHECK(nk_dock_save(&dock, broken, len) == len && !broken[0]); /* one too few */
    CHECK(nk_dock_save(&dock, broken, len + 1) == len && !strcmp(text, broken));

    /* there and back */
    CHECK(nk_dock_reset(&dock) && strcmp(text, layout()));
    CHECK(nk_dock_load(&dock, text, len) && !strcmp(text, layout()));
    check_tree();
    rest(2);
    CHECK(!strcmp(text, layout()));
    /* line ends of Windows */
    for (i = 0, k = 0; i <= len; ++i) {
        if (text[i] == '\n') broken[k++] = '\r';
        broken[k++] = text[i];
    }
    CHECK(nk_dock_load(&dock, broken, (nk_size)k - 1) && !strcmp(text, layout()));

    /* missing or cut off: the default layout */
    nk_dock_reset(&dock);
    strcpy(broken, layout());
    CHECK(!nk_dock_load(&dock, 0, 0) && !strcmp(broken, layout()));
    for (i = 0; i < len - 1; ++i) {
        char *copy = (char*)malloc(i + 1); /* finds reads behind the end */
        memcpy(copy, text, i);
        CHECK(!nk_dock_load(&dock, copy, i));
        free(copy);
        CHECK(!strcmp(broken, layout()));
    }
    {static const char *bad[] = {
        "neuklear-dock 1\nempty\nfloating 0\nend\n",
        "neuklear-dock 2\ntabs 0 0 open 0\nfloating 0\nend\n",
        "neuklear-dock 2\ntabs 1 1 open 0\npanel 0 0 0 0 A\nfloating 0\nend\n",
        "neuklear-dock 2\ntabs 1 0 open 0\npanel 0 0 0 0 A\nfloating 1\nwindow 0 0 9 9\ntabs 1 0 open 0\npanel 0 0 0 0 A\nend\n",
        "neuklear-dock 2\ncolumns 0\ntabs 1 0 open 0\npanel 0 0 0 0 A\ntabs 1 0 open 0\npanel 0 0 0 0 B\nfloating 0\nend\n",
        "neuklear-dock 2\ntabs 1 0 open 99999999999999999999\npanel 0 0 0 0 A\nfloating 0\nend\n",
        "neuklear-dock 2\nempty\nfloating 1\npanel 0 0 0 0 A\nend\n",
        "neuklear-dock 2\nempty\nfloating 1\nwindow 0 0 9 9\ntabs 1 0 left 90\npanel 0 0 0 0 A\nend\n",
        "neuklear-dock 2\nempty\nfloating 1\nwindow 0 0 9\ntabs 1 0 open 0\npanel 0 0 0 0 A\nend\n",
        "neuklear-dock 2\nempty\nfloating 1\nwindow 0 0 9 9\ntabs 1 0 open 0\npanel 0 0 0 0 \nend\n"};
    for (k = 0; k < (int)NK_LEN(bad); ++k)
        CHECK(!nk_dock_load(&dock, bad[k], strlen(bad[k])));}
    /* a tree that is far too deep */
    {char *deep = (char*)malloc(200000);
    strcpy(deep, "neuklear-dock 2\n");
    for (k = 0, i = strlen(deep); k < 15000; ++k, i += 11) memcpy(deep + i, "columns 50 ", 11);
    CHECK(!nk_dock_load(&dock, deep, i));
    free(deep);}
    /* random damage: refused or sound, never a crash */
    srand(1);
    for (k = 0; k < 20000; ++k) {
        int n = 1 + rand() % 3;
        memcpy(broken, text, len);
        while (n--) broken[(nk_size)rand() % len] = (char)(rand() % 4 ? "0159 \n-"[rand() % 7] : rand());
        nk_dock_load(&dock, broken, len);
        if (k % 50 == 0) {check_tree(); rest(2);}
    }
    /* without a default everything floats */
    nk_dock_free(&dock);
    nk_dock_init_default(&dock);
    CHECK(!nk_dock_load(&dock, "x", 1));
    rest(3);
    CHECK(dock.root == NK_DOCK_NONE && shown[SCENE] && shown[CONSOLE]);
    close_stage();
}
static void test_memory(void)
{
    static char text[4096], other[4096];
    int i;
    open_stage();
    strcpy(text, layout());
    nk_dock_place(&dock, "Scene", "Console", NK_DOCK_CENTER, 0);
    strcpy(other, layout());
    for (i = 0; i < 20; ++i) { /* each allocation of a load fails once */
        nk_bool ok;
        fail_after = i;
        ok = nk_dock_replace_layout(&dock, text, strlen(text));
        fail_after = -1;
        if (ok) break;
        CHECK(!strcmp(other, layout()));
    }
    CHECK(i > 1 && i < 20 && !strcmp(text, layout()));
    fail_after = 0;
    CHECK(!nk_dock_set_default(&dock));
    for (i = 0; i < 12; ++i) {
        char name[16];
        sprintf(name, "New %d", i);
        nk_dock_place(&dock, name, 0, NK_DOCK_LEFT, 0.5f);
        check_tree();
    }
    fail_after = -1;
    rest(2);
    close_stage();
}
