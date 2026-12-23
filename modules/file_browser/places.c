/* The folders at the side: bookmarks, folders of the system, disks and the
 * last ones visited. Bookmarks and visited ones are kept in a file. */
#define NKFB_PLACES_MAX 32
#define NKFB_RECENT_MAX 8

struct nkfb_place {
    char path[NKFB_PATH_SIZE];
    char name[128];
    enum nkfb_icon icon;
};

enum nkfb_place_group {
    NKFB_PLACES_BOOKMARKS, NKFB_PLACES_SYSTEM, NKFB_PLACES_DRIVES,
    NKFB_PLACES_RECENT, NKFB_PLACES_GROUPS
};

struct nkfb_place_list {
    struct nkfb_place items[NKFB_PLACES_MAX];
    int count, closed;
};

struct nkfb_places {
    char home[NKFB_PATH_SIZE];
    struct nkfb_place_list lists[NKFB_PLACES_GROUPS];
};

/* The name is made from the path if there is none. */
static void
nkfb_place_add(struct nkfb_place_list *list, const char *path, const char *name,
    enum nkfb_icon icon)
{
    struct nkfb_place *p;
    if (list->count == NKFB_PLACES_MAX) return;
    p = &list->items[list->count++];
    nkfb_path_folder(p->path, path);
    p->icon = icon;
    if (name) {
        p->name[0] = 0;
        strncat(p->name, name, sizeof(p->name) - 1);
    } else nkfb_path_name(p->name, sizeof(p->name), p->path);
}

static void
nkfb_place_remove(struct nkfb_place_list *list, int index)
{
    --list->count;
    memmove(&list->items[index], &list->items[index + 1],
        (size_t)(list->count - index) * sizeof(struct nkfb_place));
}

static int
nkfb_place_find(const struct nkfb_place_list *list, const char *path)
{
    int i;
    for (i = 0; i < list->count; ++i)
        if (!strcmp(list->items[i].path, path)) return i;
    return -1;
}

static void
nkfb_places_save(const struct nkfb_places *places, const char *file)
{
    static const char *const words[] = {"bookmark ", "recent "};
    static const enum nkfb_place_group groups[] =
        {NKFB_PLACES_BOOKMARKS, NKFB_PLACES_RECENT};
    char *text = (char*)calloc(2 * NKFB_PLACES_MAX, NKFB_PATH_SIZE + 16);
    size_t used = 0;
    int g, i;
    for (g = 0; text && g < 2; ++g) {
        const struct nkfb_place_list *list = &places->lists[groups[g]];
        for (i = 0; i < list->count; ++i)
            used += (size_t)sprintf(text + used, "%s%s\n", words[g],
                list->items[i].path);
    }
    if (text) nk_system_write_file(file, text, used);
    free(text);
}

static void
nkfb_places_load(struct nkfb_places *places, const char *file)
{
    nk_size size = 0;
    char *text = (char*)nk_system_read_file(file, &size);
    char *line = text, *end;
    for (; line && *line; line = end) {
        end = line + strcspn(line, "\r\n");
        while (*end == '\r' || *end == '\n') *end++ = 0;
        if (!strncmp(line, "bookmark ", 9))
            nkfb_place_add(&places->lists[NKFB_PLACES_BOOKMARKS], line + 9, 0,
                NKFB_ICON_FOLDER);
        else if (!strncmp(line, "recent ", 7) &&
            places->lists[NKFB_PLACES_RECENT].count < NKFB_RECENT_MAX)
            nkfb_place_add(&places->lists[NKFB_PLACES_RECENT], line + 7, 0,
                NKFB_ICON_FOLDER);
    }
    nk_system_free(text);
}

/* Puts a folder first among the visited ones. */
static void
nkfb_places_visit(struct nkfb_places *places, const char *path)
{
    struct nkfb_place_list *list = &places->lists[NKFB_PLACES_RECENT];
    struct nkfb_place first;
    const int old = nkfb_place_find(list, path);
    if (old == 0) return;
    if (old > 0) nkfb_place_remove(list, old);
    if (list->count == NKFB_RECENT_MAX) --list->count;
    nkfb_place_add(list, path, 0, NKFB_ICON_FOLDER);
    first = list->items[list->count - 1];
    memmove(&list->items[1], &list->items[0],
        (size_t)(list->count - 1) * sizeof(struct nkfb_place));
    list->items[0] = first;
}

static void
nkfb_places_find_home(char *home)
{
    char path[NKFB_PATH_SIZE] = "";
#ifdef _WIN32
    const wchar_t *from = _wgetenv(L"USERPROFILE");
    size_t used = 0;
    while (from && *from && used + NK_UTF_SIZE < sizeof(path) - 1)
        used += (size_t)nk_utf_encode(*from++, path + used, NK_UTF_SIZE);
    path[used] = 0;
#else
    if (getenv("HOME")) nkfb_path_append(path, getenv("HOME"));
#endif
    nkfb_path_folder(home, path);
}

static void
nkfb_places_add_drives(struct nkfb_place_list *list)
{
    char *drives = nk_system_list_drives();
    const char *path = drives;
    while (path && *path) {
        const char *name = path + strlen(path) + 1;
        nkfb_place_add(list, path, name, NKFB_ICON_DRIVE);
        path = name + strlen(name) + 1;
    }
    nk_system_free(drives);
}

static void
nkfb_places_init(struct nkfb_places *places)
{
    static const struct { const char *folder; enum nkfb_icon icon; } known[] = {
        {"Desktop", NKFB_ICON_DESKTOP}, {"Documents", NKFB_ICON_TEXT},
        {"Downloads", NKFB_ICON_DOWNLOADS}, {"Music", NKFB_ICON_SOUND},
        {"Pictures", NKFB_ICON_PICTURE}, {"Videos", NKFB_ICON_MOVIE},
        {"Movies", NKFB_ICON_MOVIE}};
#if defined(_WIN32)
    const char *fonts = "C:/Windows/Fonts";
#elif defined(__APPLE__)
    const char *fonts = "/Library/Fonts";
#else
    const char *fonts = "/usr/share/fonts";
#endif
    struct nkfb_place_list *system = &places->lists[NKFB_PLACES_SYSTEM];
    struct nk_system_file info;
    size_t i;
    memset(places, 0, sizeof(*places));
    nkfb_places_find_home(places->home);
    nkfb_place_add(system, places->home, "Home", NKFB_ICON_HOME);
    for (i = 0; i < NK_LEN(known); ++i) {
        char path[NKFB_PATH_SIZE] = "";
        nkfb_path_append(path, places->home);
        nkfb_path_append(path, known[i].folder);
        if (nk_system_file_info(path, &info) && info.is_folder)
            nkfb_place_add(system, path, known[i].folder, known[i].icon);
    }
    if (nk_system_file_info(fonts, &info))
        nkfb_place_add(system, fonts, "Fonts", NKFB_ICON_FONT);
    nkfb_places_add_drives(&places->lists[NKFB_PLACES_DRIVES]);
}
