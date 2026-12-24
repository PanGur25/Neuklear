/*
 * stage.h - files in memory, one frame, the mouse and the keys. Part of
 * test_modules.c.
 */

/* ------------------------------------------------------------ files in memory */

struct thing {
    char path[128];
    char *text; /* 0 for a folder */
    nk_size size;
};
static struct thing things[128];
static int thing_count;

static struct thing *thing_find(const char *path)
{
    char clean[128];
    size_t length = strlen(path);
    int i;
    if (length >= sizeof(clean)) return 0;
    strcpy(clean, path);
    if (length > 1 && clean[length - 1] == '/') clean[length - 1] = 0;
    for (i = 0; i < thing_count; ++i)
        if (!strcmp(things[i].path, clean)) return &things[i];
    return 0;
}
NK_API int nk_system_write_file(const char *path, const void *data, nk_size size)
{
    struct thing *t = thing_find(path);
    if (!t) { t = &things[thing_count++]; strcpy(t->path, path); }
    free(t->text);
    t->text = (char*)malloc(size + 1);
    memcpy(t->text, data, size);
    t->text[size] = 0;
    t->size = size;
    return 1;
}
NK_API void *nk_system_read_file(const char *path, nk_size *size)
{
    const struct thing *t = thing_find(path);
    char *copy;
    if (!t || !t->text) return 0;
    copy = (char*)malloc(t->size + 1);
    memcpy(copy, t->text, t->size + 1);
    if (size) *size = t->size;
    return copy;
}
NK_API void nk_system_free(void *p) { free(p); }
NK_API char *nk_system_beside(const char *name)
{
    char *path = (char*)malloc(strlen(name) + 6);
    sprintf(path, "/app/%s", name);
    return path;
}
NK_API int nk_system_make_folder(const char *path)
{
    if (thing_find(path)) return 0;
    strcpy(things[thing_count++].path, path);
    return 1;
}
NK_API int nk_system_file_info(const char *path, struct nk_system_file *info)
{
    const struct thing *t = thing_find(path);
    memset(info, 0, sizeof(*info));
    if (!t) return 0;
    info->is_folder = !t->text;
    info->size = (double)t->size;
    return 1;
}
static char *list(const char *folder, const char *ending, int folders)
{
    char *names = (char*)calloc(1, 4096), *to = names;
    size_t length = strlen(folder);
    int i;
    if (!thing_find(folder)) { free(names); return 0; }
    if (folder[length - 1] == '/') --length;
    for (i = 0; i < thing_count; ++i) {
        const char *name = things[i].path + length + 1;
        if (strlen(things[i].path) <= length + 1 ||
            strncmp(things[i].path, folder, length) || things[i].path[length] != '/' ||
            strchr(name, '/') || (!things[i].text) != folders) continue;
        if (ending && (strlen(name) <= strlen(ending) ||
            strcmp(name + strlen(name) - strlen(ending), ending))) continue;
        strcpy(to, name);
        to += strlen(name) + 1;
    }
    return names;
}
NK_API char *nk_system_list_files(const char *folder, const char *ending)
{ return list(folder, ending, 0); }
NK_API char *nk_system_list_folders(const char *folder) { return list(folder, 0, 1); }
NK_API char *nk_system_list_drives(void) { return (char*)calloc(1, 2); }

/* ------------------------------------------------------------------- one frame */

static struct nk_context ctx;
static struct nk_user_font font;
static float width(nk_handle handle, float height, const char *s, int len)
{
    NK_UNUSED(handle); NK_UNUSED(height); NK_UNUSED(s);
    return (float)len * 7;
}
static void input(int x, int y, int down, enum nk_keys key)
{
    static nk_bool was[NK_KEY_MAX];
    nk_input_begin(&ctx);
    nk_input_motion(&ctx, x, y);
    nk_input_button(&ctx, NK_BUTTON_LEFT, x, y, down);
    if (key != NK_KEY_NONE) nk_input_key(&ctx, key, was[key] = !was[key]);
    nk_input_end(&ctx);
}
