/* Reads and writes the styles of the style editor. */
#define NKSF_SHEET ".nks"
#define NKSF_OLD ".txt" /* from nk_style_save() */
#define NKSF_BASES 8

/* Styles that others stand on. */
static struct nksf_bases {
    const struct nk_style_files *files;
    char names[NKSF_BASES][NK_STYLE_EDITOR_NAME];
    char *texts[NKSF_BASES];
    nk_size sizes[NKSF_BASES];
    int count;
} nksf_bases;

static nk_bool
nksf_is_known(const struct nk_style_editor *e, const char *name)
{
    int i;
    for (i = 0; i < e->name_count; ++i)
        if (!nk_stricmp(e->names[i], name)) return nk_true;
    return nk_false;
}

/* The classic one, then the others from A to Z. */
static void
nksf_add_names(struct nk_style_editor *e, const char *folder, const char *ending)
{
    char *names = nk_system_list_files(folder, ending);
    const char *file;
    for (file = names; file && *file; file += strlen(file) + 1) {
        char name[NK_STYLE_EDITOR_NAME];
        const size_t len = strlen(file) - strlen(ending);
        int at;
        if (len >= sizeof(name) || e->name_count >= NK_STYLE_EDITOR_STYLES) continue;
        memcpy(name, file, len);
        name[len] = 0;
        if (nksf_is_known(e, name)) continue;
        for (at = e->name_count++; at > 1 && strcmp(e->names[at - 1], name) > 0; --at)
            strcpy(e->names[at], e->names[at - 1]);
        strcpy(e->names[at], name);
    }
    nk_system_free(names);
}
static void
nksf_list(struct nk_style_editor *e, const struct nk_style_files *files)
{
    char *folder = nk_system_beside(files->folder);
    e->name_count = 0;
    strcpy(e->names[e->name_count++], NK_STYLE_FILES_CLASSIC);
    if (folder) {
        nksf_add_names(e, folder, NKSF_SHEET);
        nksf_add_names(e, folder, NKSF_OLD);
    }
    nk_system_free(folder);
}

/* ------------------------------------------------------------ reading, writing */

/* The whole path of a style, for nk_system_free(); 0 if there is no memory. */
static char*
nksf_path(const struct nk_style_files *files, const char *name, const char *ending)
{
    char *path = 0;
    char *file = (char*)malloc(strlen(files->folder) + strlen(name) + strlen(ending) + 2);
    if (file) {
        sprintf(file, "%s/%s%s", files->folder, name, ending);
        path = nk_system_beside(file);
    }
    free(file);
    return path;
}
/* The text of a style, for nk_system_free(). A sheet comes before an old file of the
 * same name: that is what it has been turned into. */
static char*
nksf_read(const struct nk_style_files *files, const char *name, nk_size *size)
{
    static const char *const endings[] = {NKSF_SHEET, NKSF_OLD};
    char *text = 0;
    int i;
    for (i = 0; i < 2 && !text; ++i) {
        char *path = nksf_path(files, name, endings[i]);
        struct nk_system_file info;
        if (path && nk_system_file_info(path, &info))
            text = (char*)nk_system_read_file(path, size);
        nk_system_free(path);
    }
    return text;
}
static nk_bool
nksf_write(const struct nk_style_files *files, const char *name, const char *text,
    nk_size size)
{
    char *path = nksf_path(files, name, NKSF_SHEET);
    char *folder = nk_system_beside(files->folder);
    struct nk_system_file info;
    nk_bool ok;
    if (folder && !nk_system_file_info(folder, &info)) nk_system_make_folder(folder);
    nk_system_free(folder);
    ok = path && nk_system_write_file(path, text, size) != 0;
    nk_system_free(path);
    return ok;
}

/* ----------------------------------------------------------------------- bases */

/* A name in a sheet must not lead out of the folder. */
static nk_bool nksf_is_good_name(const char *name);

/* The files may have changed. */
static void
nksf_forget_bases(const struct nk_style_files *files)
{
    while (nksf_bases.count) nk_system_free(nksf_bases.texts[--nksf_bases.count]);
    nksf_bases.files = files;
}
/* The editor asks with every change, so what was read once stays in memory. */
static const char*
nksf_find_base(nk_handle userdata, const char *name, nk_size *len)
{
    struct nksf_bases *all = &nksf_bases;
    int i;
    if (all->files != userdata.ptr) /* another editor was at work */
        nksf_forget_bases((const struct nk_style_files*)userdata.ptr);
    for (i = 0; i < all->count; ++i) if (!strcmp(all->names[i], name)) break;
    if (i == all->count) {
        if (i == NKSF_BASES || strlen(name) >= NK_STYLE_EDITOR_NAME ||
            !nksf_is_good_name(name)) return 0;
        all->texts[i] = nksf_read(all->files, name, &all->sizes[i]);
        if (!all->texts[i]) return 0;
        strcpy(all->names[i], name);
        all->count++;
    }
    *len = all->sizes[i];
    return all->texts[i];
}
static void
nksf_use_bases(struct nk_style_editor *e, const struct nk_style_files *files)
{
    nksf_forget_bases(files);
    e->bases.userdata = nk_handle_ptr((void*)files);
    e->bases.find = nksf_find_base;
}

/* ---------------------------------------------------------------------- styles */

/* Writes the file of the classic style if there is none. */
static void
nksf_restore_classic(const struct nk_style_files *files)
{
    nk_size size = 0;
    char *text = nksf_read(files, NK_STYLE_FILES_CLASSIC, &size);
    if (!text) {
        size = nk_style_classic_sheet(0, 0);
        text = (char*)malloc(size + 1);
        if (text) {
            nk_style_classic_sheet(text, size + 1);
            nksf_write(files, NK_STYLE_FILES_CLASSIC, text, size);
        }
        free(text);
    } else nk_system_free(text);
}

/* A damaged file of the classic style is left alone, somebody may want to repair
 * it; the built-in look takes its place. */
static nk_bool
nksf_load(struct nk_context *ctx, struct nk_style_editor *e,
    const struct nk_style_files *files, const char *name)
{
    const nk_bool classic = !strcmp(name, NK_STYLE_FILES_CLASSIC);
    nk_size size = 0;
    char *text;
    char why[sizeof(e->message)];
    nk_bool ok;
    if (classic) nksf_restore_classic(files);
    nksf_use_bases(e, files);
    text = nksf_read(files, name, &size);
    e->message[0] = 0;
    ok = text && nk_style_editor_load(e, ctx, text, size, name);
    nk_system_free(text);
    if (!ok) {
        strcpy(why, e->message);
        sprintf(e->message, "\"%.40s\" cannot be read. %.90s", name, why);
    }
    if (!ok && !classic) return nk_false;
    if (name != e->current) strcpy(e->current, name);
    e->fixed = files->fixed && !nk_stricmp(name, files->fixed);
    if (!ok) {
        nk_style_default(ctx);
        nk_style_editor_take(e, ctx);
    }
    return nk_true;
}

static void
nksf_remember(const struct nk_style_editor *e, const struct nk_style_files *files)
{
    char *path = files->choice_file ? nk_system_beside(files->choice_file) : 0;
    if (path) nk_system_write_file(path, e->current, strlen(e->current));
    nk_system_free(path);
}

/* The style of the last time, or the classic one. */
NK_API void
nk_style_files_start(struct nk_context *ctx, struct nk_style_editor *e,
    const struct nk_style_files *files)
{
    nk_size size = 0;
    char *path = files->choice_file ? nk_system_beside(files->choice_file) : 0;
    char *name = path ? (char*)nk_system_read_file(path, &size) : 0;
    char wanted[NK_STYLE_EDITOR_NAME] = "";
    if (name && size < sizeof(wanted)) {
        memcpy(wanted, name, size);
        wanted[size] = 0;
    }
    nk_system_free(name);
    nk_system_free(path);
    nksf_restore_classic(files);
    nksf_use_bases(e, files);
    nksf_list(e, files);
    if (!nksf_is_known(e, wanted) || !nksf_load(ctx, e, files, wanted))
        nksf_load(ctx, e, files, NK_STYLE_FILES_CLASSIC);
}

/* A name has to be one that a file can have. */
static nk_bool
nksf_is_good_name(const char *name)
{
    const size_t len = strlen(name);
    if (!len || name[0] == ' ' || name[0] == '.' ||
        name[len - 1] == ' ' || name[len - 1] == '.') return nk_false;
    for (; *name; ++name)
        if ((unsigned char)*name < 32 || strchr("/\\:*?\"<>|", *name)) return nk_false;
    return nk_true;
}

static nk_bool
nksf_save(struct nk_style_editor *e, const struct nk_style_files *files,
    const char *name)
{
    nk_size size;
    const char *text = nk_style_editor_text(e, &size);
    if (!nksf_write(files, name, text, size)) {
        sprintf(e->message, "\"%s\" cannot be written.", name);
        return nk_false;
    }
    if (name != e->current) strcpy(e->current, name);
    e->changed = e->fixed = nk_false;
    sprintf(e->message, "Saved as %.60s/%s" NKSF_SHEET, files->folder, name);
    nksf_use_bases(e, files);
    return nk_true;
}

NK_API void
nk_style_files_end(struct nk_style_editor *e)
{
    nksf_forget_bases(0);
    nk_style_editor_free(e);
}
NK_API void
nk_style_files_update(struct nk_context *ctx, struct nk_style_editor *e,
    const struct nk_style_files *files, enum nk_style_editor_request request)
{
    nk_style_editor_apply(e, ctx);
    nk_style_editor_notice(e, ctx);
    switch (request) {
    case NK_STYLE_EDITOR_LOAD:
        if (nksf_load(ctx, e, files, e->wanted)) nksf_remember(e, files);
        break;
    case NK_STYLE_EDITOR_SAVE:
        nksf_save(e, files, e->current);
        break;
    case NK_STYLE_EDITOR_SAVE_AS:
        if (!nksf_is_good_name(e->wanted))
            strcpy(e->message, "A file cannot have this name.");
        else if (nksf_is_known(e, e->wanted))
            strcpy(e->message, "There is a style of this name already.");
        else if (nk_style_editor_rename(e, e->wanted) && nksf_save(e, files, e->wanted)) {
            e->typed[0] = 0;
            nksf_list(e, files);
            nksf_remember(e, files);
        }
        break;
    case NK_STYLE_EDITOR_NOTHING:
    default: break;
    }
}
