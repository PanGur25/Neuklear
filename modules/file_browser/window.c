/* The parts put together, and what the program calls. */

static const char*
nkfb_filter_name(const struct nk_file_kind *kind)
{
    if (!kind) return "All files";
    return kind->filter ? kind->filter : kind->name;
}

/* Navigation, path, search, view and filter. */
static void
nkfb_draw_toolbar(struct nk_context *ctx, struct nk_file_browser *b, float width)
{
    struct nkfb_folder *f = &b->folder;
    const float y = nkfb_look.gap, h = nkfb_look.bar_height, right = width - nkfb_look.gap;
    const float search = width < 900 ? 130.0f : 200.0f;
    const float views = right - 110 - nkfb_look.gap - 60, find = views - nkfb_look.gap - search;
    char parent[NKFB_PATH_SIZE], old_search[sizeof(f->search)];
    float x = nkfb_look.gap;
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
    x += 161 + nkfb_look.gap;

    state = nkfb_draw_field(ctx, nk_rect(x, y, NK_MAX(find - nkfb_look.gap - x, 60), h),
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
    if (nk_combo_begin_label(ctx, nkfb_filter_name(f->filter), nk_vec2(140, 260))) {
        const struct nk_file_kind *kind = 0;
        nk_layout_row_dynamic(ctx, 26, 1);
        for (i = -1; i < 0 || (kind = nkfb_folder_kind(f, i)) != 0; ++i)
            if (nk_combo_item_label(ctx, nkfb_filter_name(kind), NK_TEXT_LEFT)) {
                f->filter = kind;
                nkfb_browser_arrange(b);
            }
        nk_combo_end(ctx);
    }
}

/* Name of the file and the two answers. */
static void
nkfb_draw_footer(struct nk_context *ctx, struct nk_file_browser *b, struct nk_rect place)
{
    const float y = place.y + nkfb_look.gap, x = place.x + place.w;
    const nk_flags state = nkfb_draw_field(ctx, nk_rect(place.x, y,
        place.w - 2 * (120 + nkfb_look.gap), nkfb_look.bar_height), b->name_text, NKFB_PATH_SIZE, -1,
        "File name");
    b->typed |= (state & NK_EDIT_ACTIVE) != 0;
    if (state & NK_EDIT_COMMITTED) nkfb_browser_open_named(b);
    if (nkfb_draw_button(ctx, nk_rect(x - 240 - nkfb_look.gap, y, 120, nkfb_look.bar_height), -1,
        b->saving ? "Save" : "Open",
        b->name_text[0] ? NKFB_BUTTON_CHOSEN : NKFB_BUTTON_OFF, 0))
        nkfb_browser_open_named(b);
    if (nkfb_draw_button(ctx, nk_rect(x - 120, y, 120, nkfb_look.bar_height), -1, "Cancel",
        NKFB_BUTTON_PLAIN, 0) || nk_cancel(ctx)) b->answer = NK_FILE_BROWSER_CANCELLED;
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
        b->message[0] ? nkfb_look.error : nkfb_look.dim);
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
            "Name of the new folder", NK_TEXT_ALIGN_LEFT, nkfb_look.text);
        if (nkfb_draw_field(ctx, nk_rect(0, 28, 314, nkfb_look.bar_height), b->new_name,
            sizeof(b->new_name), -1, "") & NK_EDIT_COMMITTED) answer = 1;
        if (nkfb_draw_button(ctx, nk_rect(98, 68, 104, nkfb_look.bar_height), -1, "Create",
            NKFB_BUTTON_CHOSEN, 0)) answer = 1;
        if (nkfb_draw_button(ctx, nk_rect(210, 68, 104, nkfb_look.bar_height), -1, "Cancel",
            NKFB_BUTTON_PLAIN, 0) || nk_cancel(ctx)) answer = 2;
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
            NK_TEXT_ALIGN_LEFT, nkfb_look.text);
        nkfb_draw_label(ctx, nk_layout_space_rect_to_screen(ctx,
            nk_rect(0, 26, 314, 22)), name, NK_TEXT_ALIGN_LEFT, nkfb_look.dim);
        if (nkfb_draw_button(ctx, nk_rect(98, 68, 104, nkfb_look.bar_height), -1,
            "Replace", NKFB_BUTTON_CHOSEN, 0)) answer = 1;
        if (nkfb_draw_button(ctx, nk_rect(210, 68, 104, nkfb_look.bar_height), -1,
            "Cancel", NKFB_BUTTON_PLAIN, 0) || nk_cancel(ctx)) answer = 2;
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
    nkfb_read_look(ctx); /* before the style is changed below */
    area = nk_window_get_content_region(ctx);
    width = area.w;
    height = area.h;
    top = nkfb_look.bar_height + 2 * nkfb_look.gap;
    body = height - 2 * top;

    before = ctx->style;
    nkfb_apply_look(ctx);
    /* typing in another window is not meant for this one */
    if (nk_window_has_focus(ctx)) nkfb_browser_keys(b, ctx);
    b->typed = 0;

    nk_fill_rect(nk_window_get_canvas(ctx), area, 0, nkfb_look.window);
    nk_layout_space_begin(ctx, NK_STATIC, height, 32);
    nkfb_draw_toolbar(ctx, b, width);
    nkfb_side_draw(ctx, b, nk_rect(nkfb_look.gap, top, b->side_width,
        height - top - nkfb_look.gap));
    nkfb_side_splitter(ctx, b, nk_rect(nkfb_look.gap + b->side_width, top, nkfb_look.gap,
        height - top - nkfb_look.gap), width / 2);
    x = 2 * nkfb_look.gap + b->side_width;
    nkfb_content_draw(ctx, b, nk_rect(x, top, width - x - nkfb_look.gap, body - 24));
    nkfb_draw_status(ctx, b, nk_rect(x + 2, top + body - 24,
        width - x - nkfb_look.gap, 24));
    nkfb_draw_footer(ctx, b, nk_rect(x, top + body - nkfb_look.gap / 2,
        width - x - nkfb_look.gap, top));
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

NK_API void
nk_file_browser_set_kinds(struct nk_file_browser *b, const struct nk_file_kind *kinds,
    int count)
{
    struct nkfb_folder *f;
    int i;
    if (!b) return;
    f = &b->folder;
    f->own_kinds = kinds;
    f->own_kind_count = kinds && count > 0 ? count : 0;
    f->filter = 0; /* it may be one of the old kinds */
    for (i = 0; i < f->count; ++i)
        if (f->all[i].kind) nkfb_entry_find_kind(f, &f->all[i]);
    nkfb_browser_arrange(b);
}

NK_API nk_bool
nk_file_browser_choose_kind(struct nk_file_browser *b, const char *name)
{
    const struct nk_file_kind *kind = 0;
    int i;
    if (!b) return nk_false;
    for (i = 0; name && (kind = nkfb_folder_kind(&b->folder, i)) != 0; ++i)
        if (nkfb_text_is(kind->name, name, strlen(name))) break;
    if (name && !kind) return nk_false;
    b->folder.filter = kind;
    nkfb_browser_arrange(b);
    return nk_true;
}
