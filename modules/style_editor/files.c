/* Reads and writes the styles of the style editor. */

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
nksf_list(struct nk_style_editor *e, const struct nk_style_files *files)
{
    char *folder = nk_system_beside(files->folder);
    char *names = folder ? nk_system_list_files(folder, ".txt") : 0;
    const char *file;
    e->name_count = 0;
    strcpy(e->names[e->name_count++], NK_STYLE_FILES_CLASSIC);
    for (file = names; file && *file; file += strlen(file) + 1) {
        char name[NK_STYLE_EDITOR_NAME];
        const size_t len = strlen(file) - strlen(".txt");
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
    nk_system_free(folder);
}

/* The whole path of a style, for nk_system_free(); 0 if there is no memory. */
static char*
nksf_path(const struct nk_style_files *files, const char *name)
{
    char *path = 0;
    char *file = (char*)malloc(strlen(files->folder) + strlen(name) + sizeof("/.txt"));
    if (file) {
        sprintf(file, "%s/%s.txt", files->folder, name);
        path = nk_system_beside(file);
    }
    free(file);
    return path;
}

static nk_bool
nksf_write(const struct nk_style_files *files, const struct nk_style *style,
    const char *name)
{
    char *path = nksf_path(files, name);
    char *folder = nk_system_beside(files->folder);
    struct nk_system_file info;
    const nk_size size = nk_style_save(style, 0, 0);
    char *text = (char*)malloc(size + 1);
    nk_bool ok = nk_false;
    if (folder && !nk_system_file_info(folder, &info)) nk_system_make_folder(folder);
    nk_system_free(folder);
    if (path && text) {
        nk_style_save(style, text, size + 1);
        ok = nk_system_write_file(path, text, size) != 0;
    }
    free(text);
    nk_system_free(path);
    return ok;
}

/* Writes the file of the classic style if there is none. The interface has that
 * style afterwards. */
static void
nksf_restore_classic(struct nk_context *ctx, const struct nk_style_files *files)
{
    char *path = nksf_path(files, NK_STYLE_FILES_CLASSIC);
    struct nk_system_file info;
    if (path && !nk_system_file_info(path, &info)) {
        nk_style_default(ctx);
        nksf_write(files, &ctx->style, NK_STYLE_FILES_CLASSIC);
    }
    nk_system_free(path);
}

/* A damaged file of the classic style is left alone, somebody may want to repair
 * it; the built-in look takes its place. */
static nk_bool
nksf_load(struct nk_context *ctx, struct nk_style_editor *e,
    const struct nk_style_files *files, const char *name)
{
    char *path = nksf_path(files, name);
    nk_size size = 0;
    char *text;
    const nk_bool classic = !strcmp(name, NK_STYLE_FILES_CLASSIC);
    nk_bool ok;
    if (classic) nksf_restore_classic(ctx, files);
    text = path ? (char*)nk_system_read_file(path, &size) : 0;
    nk_system_free(path);
    ok = text && nk_style_load(ctx, text, size);
    nk_system_free(text);
    e->message[0] = 0;
    if (!ok) sprintf(e->message, "\"%s\" cannot be read.", name);
    if (!ok && !classic) return nk_false;
    if (!ok) nk_style_default(ctx);
    if (name != e->current) strcpy(e->current, name);
    e->fixed = files->fixed && !nk_stricmp(name, files->fixed);
    nk_style_editor_take(e, ctx);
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
    nksf_restore_classic(ctx, files);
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
    if (!nksf_write(files, &e->style, name)) {
        sprintf(e->message, "\"%s\" cannot be written.", name);
        return nk_false;
    }
    if (name != e->current) strcpy(e->current, name);
    e->changed = e->fixed = nk_false;
    sprintf(e->message, "Saved as %.60s/%s.txt", files->folder, name);
    return nk_true;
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
        else if (nksf_save(e, files, e->wanted)) {
            e->typed[0] = 0;
            nksf_list(e, files);
            nksf_remember(e, files);
        }
        break;
    case NK_STYLE_EDITOR_NOTHING:
    default: break;
    }
}
