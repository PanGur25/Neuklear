/* The state of the file browser and what the user can do with it. */
#define NKFB_HISTORY_MAX 64

struct nk_file_browser {
    struct nkfb_folder folder;
    struct nkfb_places places;

    char history[NKFB_HISTORY_MAX][NKFB_PATH_SIZE];
    int visited, now; /* how many of them, and the one shown */

    char path_text[NKFB_PATH_SIZE], name_text[NKFB_PATH_SIZE], new_name[256];
    char message[NKFB_PATH_SIZE + 64]; /* why something did not work */
    char result[NKFB_PATH_SIZE]; /* the chosen file */

    int selected; /* among the shown ones, or -1 */
    int show_selected; /* scroll to it */
    int tiles, naming; /* big symbols; a new folder is being named */
    int typing, typed; /* a field had the keyboard: in the last frame, in this */
    int columns; /* how many tiles lie side by side */
    int saving; /* the file does not have to exist */
    int replacing; /* asks whether the file "result" shall be replaced */
    enum nk_file_browser_answer answer;
    char places_file[NKFB_PATH_SIZE]; /* "" if there is none */
    float side_width;
};

static void
nkfb_browser_select(struct nk_file_browser *b, int index)
{
    b->selected = index;
    b->message[0] = 0;
    /* a folder does not take the place of the name to save under */
    if (index >= 0 && !(b->saving && b->folder.shown[index]->info.is_folder)) {
        b->name_text[0] = 0;
        nkfb_path_append(b->name_text, b->folder.shown[index]->name);
    }
}

/* Shows a folder without touching the history. */
static int
nkfb_browser_show(struct nk_file_browser *b, const char *path)
{
    if (!nkfb_folder_read(&b->folder, path)) {
        sprintf(b->message, "Cannot open %s", path);
        return 0;
    }
    b->selected = -1;
    b->message[0] = b->path_text[0] = 0;
    if (!b->saving) b->name_text[0] = 0;
    nkfb_path_append(b->path_text, b->folder.path);
    nkfb_places_visit(&b->places, b->folder.path);
    return 1;
}

static void
nkfb_browser_go(struct nk_file_browser *b, const char *path)
{
    char wanted[NKFB_PATH_SIZE]; /* "path" may lie in what is about to change */
    nkfb_path_folder(wanted, path);
    if (b->folder.search[0]) {
        b->folder.search[0] = 0;
        nkfb_folder_arrange(&b->folder);
    }
    if (!nkfb_browser_show(b, wanted)) return;
    if (b->visited && !strcmp(b->history[b->now], b->folder.path)) return;
    if (b->visited) ++b->now;
    if (b->now == NKFB_HISTORY_MAX) {
        memmove(b->history[0], b->history[1], (NKFB_HISTORY_MAX - 1) * NKFB_PATH_SIZE);
        --b->now;
    }
    strcpy(b->history[b->now], b->folder.path);
    b->visited = b->now + 1;
}

static void
nkfb_browser_step(struct nk_file_browser *b, int way)
{
    const int to = b->now + way;
    if (to >= 0 && to < b->visited && nkfb_browser_show(b, b->history[to]))
        b->now = to;
}

static void
nkfb_browser_up(struct nk_file_browser *b)
{
    char parent[NKFB_PATH_SIZE], old[NKFB_PATH_SIZE];
    int i;
    if (!nkfb_path_parent(parent, b->folder.path)) return;
    nkfb_path_name(old, sizeof(old), b->folder.path);
    nkfb_browser_go(b, parent);
    for (i = 0; i < b->folder.shown_count; ++i)
        if (!strcmp(b->folder.shown[i]->name, old)) {
            nkfb_browser_select(b, i);
            b->show_selected = 1;
        }
}

/* Folder or file by the name in the field at the bottom. */
static void
nkfb_browser_open_named(struct nk_file_browser *b)
{
    struct nk_system_file info;
    char path[NKFB_PATH_SIZE] = "", parent[NKFB_PATH_SIZE];
    const char *name = b->name_text;
    const size_t length = strlen(name);
    if (!name[0]) return;
    if (name[0] != '/' && name[0] != '\\' && name[1] != ':')
        nkfb_path_append(path, b->folder.path);
    nkfb_path_append(path, name);
    if (nk_system_file_info(path, &info)) {
        if (info.is_folder) {
            nkfb_browser_go(b, path);
            return;
        }
        strcpy(b->result, path);
        if (b->saving) b->replacing = 1;
        else b->answer = NK_FILE_BROWSER_CHOSEN;
        return;
    }
    if (!b->saving) {
        sprintf(b->message, "There is no %s", path);
        return;
    }
    /* a new file: at least its folder has to be there */
    nkfb_path_folder(parent, path);
    strcpy(path, parent);
    path[strlen(path) - 1] = 0;
    if (name[length - 1] == '/' || name[length - 1] == '\\' ||
        !nkfb_path_parent(parent, path) || !nk_system_file_info(parent, &info) ||
        !info.is_folder) {
        sprintf(b->message, "There is no folder for %s", path);
        return;
    }
    strcpy(b->result, path);
    b->answer = NK_FILE_BROWSER_CHOSEN;
}

/* The entry that is selected, or what the field at the bottom says. */
static void
nkfb_browser_open_selected(struct nk_file_browser *b)
{
    char path[NKFB_PATH_SIZE] = "";
    if (b->selected < 0 || !b->folder.shown[b->selected]->info.is_folder) {
        nkfb_browser_open_named(b);
        return;
    }
    nkfb_path_append(path, b->folder.path);
    nkfb_path_append(path, b->folder.shown[b->selected]->name);
    nkfb_browser_go(b, path);
}

static void
nkfb_browser_make_folder(struct nk_file_browser *b)
{
    char path[NKFB_PATH_SIZE] = "";
    int i;
    nkfb_path_append(path, b->folder.path);
    nkfb_path_append(path, b->new_name);
    if (!b->new_name[0] || strpbrk(b->new_name, "/\\") ||
        !nk_system_make_folder(path)) {
        sprintf(b->message, "Cannot make the folder %s", b->new_name);
        return;
    }
    b->folder.search[0] = 0;
    nkfb_browser_show(b, b->folder.path);
    for (i = 0; i < b->folder.shown_count; ++i)
        if (!strcmp(b->folder.shown[i]->name, b->new_name)) {
            nkfb_browser_select(b, i);
            b->show_selected = 1;
        }
}

/* Sorts, searches or filters anew; the selected entry stays selected. */
static void
nkfb_browser_arrange(struct nk_file_browser *b)
{
    const struct nkfb_entry *old =
        b->selected >= 0 ? b->folder.shown[b->selected] : 0;
    int i;
    nkfb_folder_arrange(&b->folder);
    b->selected = -1;
    for (i = 0; old && i < b->folder.shown_count; ++i)
        if (b->folder.shown[i] == old) b->selected = i;
}

static void
nkfb_browser_keys(struct nk_file_browser *b, const struct nk_context *ctx)
{
    const struct nk_input *in = &ctx->input;
    const int row = b->tiles ? b->columns : 1;
    int to = b->selected;
    if (b->typing || b->naming || b->replacing) return;
    if (nk_focus_is_shown(ctx)) { /* the other keys belong to the element with the frame */
        if (nk_input_is_key_pressed(in, NK_KEY_BACKSPACE)) nkfb_browser_up(b);
        return;
    }
    if (nk_input_is_key_pressed(in, NK_KEY_ENTER)) nkfb_browser_open_selected(b);
    else if (nk_input_is_key_pressed(in, NK_KEY_BACKSPACE)) nkfb_browser_up(b);
    else {
        if (nk_input_is_key_pressed(in, NK_KEY_DOWN)) to += to < 0 ? 1 : row;
        if (nk_input_is_key_pressed(in, NK_KEY_UP)) to -= row;
        if (b->tiles && nk_input_is_key_pressed(in, NK_KEY_RIGHT)) ++to;
        if (b->tiles && nk_input_is_key_pressed(in, NK_KEY_LEFT)) --to;
        if (to != b->selected && to >= 0 && to < b->folder.shown_count) {
            nkfb_browser_select(b, to);
            b->show_selected = 1;
        }
    }
}
