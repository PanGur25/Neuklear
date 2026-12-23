/* The parts put together, and what the program calls. */
#define NKFB_GAP 8.0f
#define NKFB_BAR_HEIGHT 28.0f

/* Navigation, path, search, view and filter. */
static void
nkfb_draw_toolbar(struct nk_context *ctx, struct nk_file_browser *b, float width)
{
    struct nkfb_folder *f = &b->folder;
    const float y = NKFB_GAP, h = NKFB_BAR_HEIGHT, right = width - NKFB_GAP;
    const float search = width < 900 ? 130.0f : 200.0f;
    const float views = right - 110 - NKFB_GAP - 60, find = views - NKFB_GAP - search;
    char parent[NKFB_PATH_SIZE], old_search[sizeof(f->search)];
    float x = NKFB_GAP;
    nk_flags state;
    int i;

    if (nkfb_draw_button(ctx, nk_rect(x, y, 30, h), NKFB_ICON_BACK, 0,
        b->now > 0 ? NKFB_BUTTON_PLAIN : NKFB_BUTTON_OFF, "Back")) nkfb_browser_step(b, -1);
    if (nkfb_draw_button(ctx, nk_rect(x + 31, y, 30, h), NKFB_ICON_FORWARD, 0,
        b->now + 1 < b->visited ? NKFB_BUTTON_PLAIN : NKFB_BUTTON_OFF, "Forward"))
        nkfb_browser_step(b, 1);
    if (nkfb_draw_button(ctx, nk_rect(x + 62, y, 30, h), NKFB_ICON_UP, 0,
        nkfb_path_parent(parent, f->path) ? NKFB_BUTTON_PLAIN : NKFB_BUTTON_OFF,
        "Folder around")) nkfb_browser_up(b);
    if (nkfb_draw_button(ctx, nk_rect(x + 93, y, 30, h), NKFB_ICON_REFRESH, 0,
        NKFB_BUTTON_PLAIN, "Read again")) nkfb_browser_show(b, f->path);
    if (nkfb_draw_button(ctx, nk_rect(x + 131, y, 30, h), NKFB_ICON_NEW_FOLDER, 0,
        NKFB_BUTTON_PLAIN, "New folder")) {
        b->naming = 1;
        strcpy(b->new_name, "New folder");
    }
    x += 161 + NKFB_GAP;

    state = nkfb_draw_field(ctx, nk_rect(x, y, NK_MAX(find - NKFB_GAP - x, 60), h),
        b->path_text, NKFB_PATH_SIZE, -1, "");
    b->typed |= (state & NK_EDIT_ACTIVE) != 0;
    if (state & NK_EDIT_COMMITTED) nkfb_browser_go(b, b->path_text);
    else if (!(state & NK_EDIT_ACTIVE)) { /* nothing half typed remains */
        b->path_text[0] = 0;
        nkfb_path_append(b->path_text, f->path);
    }

    strcpy(old_search, f->search);
    state = nkfb_draw_field(ctx, nk_rect(find, y, search, h), f->search,
        sizeof(f->search), NKFB_ICON_SEARCH, "Search");
    b->typed |= (state & NK_EDIT_ACTIVE) != 0;
    if (strcmp(old_search, f->search)) nkfb_browser_arrange(b);

    if (nkfb_draw_button(ctx, nk_rect(views, y, 30, h), NKFB_ICON_LIST, 0,
        b->tiles ? NKFB_BUTTON_PLAIN : NKFB_BUTTON_CHOSEN, "Table")) b->tiles = 0;
    if (nkfb_draw_button(ctx, nk_rect(views + 30, y, 30, h), NKFB_ICON_TILES, 0,
        b->tiles ? NKFB_BUTTON_CHOSEN : NKFB_BUTTON_PLAIN, "Big symbols")) b->tiles = 1;

    nk_layout_space_push(ctx, nk_rect(right - 110, y, 110, h));
    if (nk_combo_begin_label(ctx, nkfb_file_kinds[f->filter].filter,
        nk_vec2(140, 260))) {
        nk_layout_row_dynamic(ctx, 26, 1);
        for (i = 0; i < NKFB_KIND_MAX; ++i)
            if (nkfb_file_kinds[i].filter && nk_combo_item_label(ctx,
                nkfb_file_kinds[i].filter, NK_TEXT_LEFT)) {
                f->filter = (enum nkfb_file_kind)i;
                nkfb_browser_arrange(b);
            }
        nk_combo_end(ctx);
    }
}

/* Name of the file and the two answers. */
static void
nkfb_draw_footer(struct nk_context *ctx, struct nk_file_browser *b, struct nk_rect place)
{
    const float y = place.y + NKFB_GAP, x = place.x + place.w;
    const nk_flags state = nkfb_draw_field(ctx, nk_rect(place.x, y,
        place.w - 2 * (120 + NKFB_GAP), NKFB_BAR_HEIGHT), b->name_text, NKFB_PATH_SIZE, -1,
        "File name");
    b->typed |= (state & NK_EDIT_ACTIVE) != 0;
    if (state & NK_EDIT_COMMITTED) nkfb_browser_open_named(b);
    if (nkfb_draw_button(ctx, nk_rect(x - 240 - NKFB_GAP, y, 120, NKFB_BAR_HEIGHT), -1,
        b->saving ? "Save" : "Open",
        b->name_text[0] ? NKFB_BUTTON_CHOSEN : NKFB_BUTTON_OFF, 0))
        nkfb_browser_open_named(b);
    if (nkfb_draw_button(ctx, nk_rect(x - 120, y, 120, NKFB_BAR_HEIGHT), -1, "Cancel",
        NKFB_BUTTON_PLAIN, 0)) b->answer = NK_FILE_BROWSER_CANCELLED;
}

static void
nkfb_draw_status(struct nk_context *ctx, const struct nk_file_browser *b,
    struct nk_rect place)
{
    char text[64];
    const struct nk_rect r = nk_layout_space_rect_to_screen(ctx, place);
    sprintf(text, "%d of %d items", b->folder.shown_count, b->folder.count);
    if (b->folder.shown_count == b->folder.count)
        sprintf(text, "%d items", b->folder.count);
    nkfb_draw_label(ctx, r, b->message[0] ? b->message : text, NK_TEXT_ALIGN_LEFT,
        b->message[0] ? nkfb_look_error : nkfb_look_dim);
}

/* Asks for the name of a new folder. */
static void
nkfb_draw_naming(struct nk_context *ctx, struct nk_file_browser *b, float width)
{
    int answer = 0;
    if (!b->naming) return;
    if (nk_popup_begin(ctx, NK_POPUP_STATIC, "New folder",
        NK_WINDOW_BORDER | NK_WINDOW_NO_SCROLLBAR,
        nk_rect(width / 2 - 170, 120, 340, 122)))
    {
        nk_layout_space_begin(ctx, NK_STATIC, 100, 5);
        nkfb_draw_label(ctx, nk_layout_space_rect_to_screen(ctx, nk_rect(0,0,300,22)),
            "Name of the new folder", NK_TEXT_ALIGN_LEFT, nkfb_look_text);
        if (nkfb_draw_field(ctx, nk_rect(0, 28, 314, NKFB_BAR_HEIGHT), b->new_name,
            sizeof(b->new_name), -1, "") & NK_EDIT_COMMITTED) answer = 1;
        if (nkfb_draw_button(ctx, nk_rect(98, 68, 104, NKFB_BAR_HEIGHT), -1, "Create",
            NKFB_BUTTON_CHOSEN, 0)) answer = 1;
        if (nkfb_draw_button(ctx, nk_rect(210, 68, 104, NKFB_BAR_HEIGHT), -1, "Cancel",
            NKFB_BUTTON_PLAIN, 0)) answer = 2;
        nk_layout_space_end(ctx);
        if (answer) {
            b->naming = 0;
            nk_popup_close(ctx);
        }
        nk_popup_end(ctx);
    } else b->naming = 0;
    if (answer == 1) nkfb_browser_make_folder(b);
}

/* Asks before an existing file is replaced. */
static void
nkfb_draw_replacing(struct nk_context *ctx, struct nk_file_browser *b, float width)
{
    int answer = 0;
    char name[256];
    if (!b->replacing) return;
    nkfb_path_name(name, sizeof(name), b->result);
    if (nk_popup_begin(ctx, NK_POPUP_STATIC, "Replace file",
        NK_WINDOW_BORDER | NK_WINDOW_NO_SCROLLBAR,
        nk_rect(width / 2 - 170, 120, 340, 122)))
    {
        nk_layout_space_begin(ctx, NK_STATIC, 100, 4);
        nkfb_draw_label(ctx, nk_layout_space_rect_to_screen(ctx,
            nk_rect(0, 0, 314, 22)), "This file exists already:",
            NK_TEXT_ALIGN_LEFT, nkfb_look_text);
        nkfb_draw_label(ctx, nk_layout_space_rect_to_screen(ctx,
            nk_rect(0, 26, 314, 22)), name, NK_TEXT_ALIGN_LEFT, nkfb_look_dim);
        if (nkfb_draw_button(ctx, nk_rect(98, 68, 104, NKFB_BAR_HEIGHT), -1,
            "Replace", NKFB_BUTTON_CHOSEN, 0)) answer = 1;
        if (nkfb_draw_button(ctx, nk_rect(210, 68, 104, NKFB_BAR_HEIGHT), -1,
            "Cancel", NKFB_BUTTON_PLAIN, 0)) answer = 2;
        nk_layout_space_end(ctx);
        if (answer) {
            b->replacing = 0;
            nk_popup_close(ctx);
        }
        nk_popup_end(ctx);
    } else b->replacing = 0;
    if (answer == 1) b->answer = NK_FILE_BROWSER_CHOSEN;
    else if (!b->replacing) b->result[0] = 0;
}

NK_API enum nk_file_browser_answer
nk_file_browser_show(struct nk_context *ctx, struct nk_file_browser *b)
{
    enum nk_file_browser_answer answer;
    struct nk_style before; /* the program gets its own look back */
    struct nk_rect area;
    float width, height, top, body, x;
    if (!ctx || !b) return NK_FILE_BROWSER_BUSY;
    area = nk_window_get_content_region(ctx);
    width = area.w;
    height = area.h;
    top = NKFB_BAR_HEIGHT + 2 * NKFB_GAP;
    body = height - 2 * top;

    before = ctx->style;
    nkfb_look_apply(ctx);
    /* typing in another window is not meant for this one */
    if (nk_window_has_focus(ctx)) nkfb_browser_keys(b, &ctx->input);
    b->typed = 0;

    nk_fill_rect(nk_window_get_canvas(ctx), area, 0, nkfb_look_window);
    nk_layout_space_begin(ctx, NK_STATIC, height, 32);
    nkfb_draw_toolbar(ctx, b, width);
    nkfb_side_draw(ctx, b, nk_rect(NKFB_GAP, top, b->side_width,
        height - top - NKFB_GAP));
    nkfb_side_splitter(ctx, b, nk_rect(NKFB_GAP + b->side_width, top, NKFB_GAP,
        height - top - NKFB_GAP), width / 2);
    x = 2 * NKFB_GAP + b->side_width;
    nkfb_content_draw(ctx, b, nk_rect(x, top, width - x - NKFB_GAP, body - 24));
    nkfb_draw_status(ctx, b, nk_rect(x + 2, top + body - 24,
        width - x - NKFB_GAP, 24));
    nkfb_draw_footer(ctx, b, nk_rect(x, top + body - NKFB_GAP / 2,
        width - x - NKFB_GAP, top));
    nkfb_draw_naming(ctx, b, width);
    nkfb_draw_replacing(ctx, b, width);
    nk_layout_space_end(ctx);

    ctx->style = before;
    b->typing = b->typed;
    answer = b->answer;
    b->answer = NK_FILE_BROWSER_BUSY;
    return answer;
}

NK_API struct nk_file_browser*
nk_file_browser_create(enum nk_file_browser_mode mode, const char *folder,
    const char *places_file)
{
    struct nk_file_browser *b = (struct nk_file_browser*)calloc(1, sizeof(*b));
    if (!b) return 0;
    b->saving = mode == NK_FILE_BROWSER_SAVE;
    b->selected = -1;
    b->side_width = 220;
    nkfb_places_init(&b->places);
    if (places_file) {
        nkfb_path_append(b->places_file, places_file);
        nkfb_places_load(&b->places, b->places_file);
    }
    nkfb_browser_go(b, folder ? folder : b->places.home);
    if (!b->visited) nkfb_browser_go(b, b->places.home);
    if (!b->visited) nkfb_browser_go(b, "/");
    return b;
}

NK_API void
nk_file_browser_free(struct nk_file_browser *b)
{
    if (!b) return;
    if (b->places_file[0]) nkfb_places_save(&b->places, b->places_file);
    nkfb_folder_free(&b->folder);
    free(b);
}

NK_API const char*
nk_file_browser_path(const struct nk_file_browser *b)
{
    return b ? b->result : "";
}

NK_API void
nk_file_browser_set_name(struct nk_file_browser *b, const char *name)
{
    if (!b) return;
    b->name_text[0] = 0;
    if (name) nkfb_path_append(b->name_text, name);
}
