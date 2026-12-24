/*
 * neuklear_system_fonts.h - reads the fonts of a window from files.
 * neuklear_system.h includes this file itself, it is not meant to be included by
 * programs. The letters are made in neuklear_software.h.
 */

/* The entry without a path; *file has what nk_system_free() releases. */
static int
nkp_read_font(const struct nk_system_font *from, struct nk_software_font *to,
    void **file)
{
    to->ttf = from->ttf;
    to->size = from->size;
    to->height = from->height;
    to->range = from->range;
    to->joins = from->joins;
    to->down = from->down;
    if (from->ttf || !from->path) return 1;
    *file = nk_system_read_file(from->path, &to->size);
    to->ttf = *file;
    return *file != 0;
}

NK_API int
nk_system_set_fonts(struct nk_system *p, const struct nk_system_font *fonts,
    int count)
{
    struct nk_software_font *list;
    void **files;
    int ok, i;
    if (!p || !fonts || count < 1) return 0;
    list = (struct nk_software_font*)calloc((size_t)count, sizeof(*list));
    files = (void**)calloc((size_t)count, sizeof(*files));
    ok = list && files;
    for (i = 0; ok && i < count; ++i)
        ok = nkp_read_font(&fonts[i], &list[i], &files[i]);
    if (ok) ok = p->renderer->call->set_fonts(p->renderer, p->gui, list, count);
    for (i = 0; files && i < count; ++i) nk_system_free(files[i]);
    free(files);
    free(list);
    return ok;
}

NK_API int
nk_system_set_font(struct nk_system *p, const char *path, float height)
{
    struct nk_system_font font;
    memset(&font, 0, sizeof(font));
    font.path = path;
    font.height = height;
    return nk_system_set_fonts(p, &font, 1);
}

NK_API const struct nk_user_font*
nk_system_get_font(const struct nk_system *p, int place)
{
    return p ? nk_software_get_font(p->gui, place) : 0;
}
