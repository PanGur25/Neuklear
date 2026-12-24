/* The content of one folder: reading, sorting, searching and filtering. */
#define NKFB_PATH_SIZE 1024

struct nkfb_entry {
    const char *name; /* lies in the list of the system */
    const struct nk_file_kind *kind; /* 0 for a folder */
    int kind_place; /* for sorting: the place among all kinds */
    struct nk_system_file info;
};

enum nkfb_folder_order {
    NKFB_ORDER_NAME, NKFB_ORDER_DATE, NKFB_ORDER_KIND, NKFB_ORDER_SIZE
};

struct nkfb_folder {
    char path[NKFB_PATH_SIZE]; /* ends with a slash */
    char *folder_names, *file_names;
    struct nkfb_entry *all;
    int count;
    const struct nkfb_entry **shown; /* what search and filter leave, sorted */
    int shown_count;

    char search[64];
    const struct nk_file_kind *own_kinds; /* of the program, before the standard ones */
    int own_kind_count;
    const struct nk_file_kind *filter; /* 0 lets everything through */
    enum nkfb_folder_order order;
    int backwards;
};

/* Appends what fits. */
static void
nkfb_path_append(char *path, const char *name)
{
    const size_t used = strlen(path);
    size_t length = strlen(name);
    if (length > NKFB_PATH_SIZE - 1 - used) length = NKFB_PATH_SIZE - 1 - used;
    memcpy(path + used, name, length);
    path[used + length] = 0;
}

/* Makes "to" a folder: slashes in one direction, one at the end. */
static void
nkfb_path_folder(char *to, const char *from)
{
    char *c;
    to[0] = 0;
    nkfb_path_append(to, from);
    for (c = to; *c; ++c) if (*c == '\\') *c = '/';
    if (c == to || c[-1] != '/') nkfb_path_append(to, "/");
}

/* The folder around, 0 if there is none. */
static int
nkfb_path_parent(char *to, const char *path)
{
    size_t length = strlen(path);
    if (length) --length;
    while (length && path[length-1] != '/') --length;
    memcpy(to, path, length);
    to[length] = 0;
    return length > 0;
}

/* The last part of a path, without the slash at the end. */
static void
nkfb_path_name(char *to, size_t size, const char *path)
{
    size_t end = strlen(path), start;
    if (end > 1 && path[end-1] == '/') --end;
    start = end;
    while (start && path[start-1] != '/') --start;
    if (end - start >= size) end = start + size - 1;
    memcpy(to, path + start, end - start);
    to[end - start] = 0;
}

/* Digits of a number, without the zeros it begins with. */
static size_t
nkfb_number_length(const char **text)
{
    while ((*text)[0] == '0' && (*text)[1] >= '0' && (*text)[1] <= '9') ++*text;
    return strspn(*text, "0123456789");
}

/* Numbers in a name are compared as numbers: "file 2" is before "file 10". */
static int
nkfb_names_compare(const char *a, const char *b)
{
    nk_rune x, y;
    do {
        const size_t digits = nkfb_number_length(&a), others = nkfb_number_length(&b);
        if (digits && others) {
            const int way = digits != others ? (digits < others ? -1 : 1) :
                strncmp(a, b, digits);
            if (way) return way;
            a += digits;
            b += others;
        }
        nkfb_letter_next(&a, &x);
        nkfb_letter_next(&b, &y);
    } while (x && x == y);
    return x < y ? -1 : x > y;
}

static int
nkfb_name_contains(const char *name, const char *part)
{
    for (;; ++name) {
        const char *n = name, *p = part;
        nk_rune x, y;
        while (nkfb_letter_next(&p, &y))
            if (!nkfb_letter_next(&n, &x) || x != y) break;
        if (!y) return 1;
        if (!*name) return 0;
        while ((name[1] & 0xC0) == 0x80) ++name;
    }
}

static void
nkfb_entry_date_text(char *to, const struct nkfb_entry *e)
{
    static const char *const months[] = {"Jan", "Feb", "Mar", "Apr", "May",
        "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const struct nk_system_file *i = &e->info;
    to[0] = 0;
    if (i->month >= 1 && i->month <= 12)
        sprintf(to, "%02d %s %d %02d:%02d", i->day, months[i->month - 1],
            i->year, i->hour, i->minute);
}

static void
nkfb_entry_size_text(char *to, const struct nkfb_entry *e)
{
    static const char *const units[] = {"KB", "MB", "GB", "TB"};
    double size = e->info.size / 1024;
    int unit = 0;
    if (!e->kind) { to[0] = 0; return; }
    if (e->info.size < 1024) { sprintf(to, "%d B", (int)e->info.size); return; }
    while (size >= 1024 && unit < 3) { size /= 1024; ++unit; }
    sprintf(to, size < 100 ? "%.1f %s" : "%.0f %s", size, units[unit]);
}

/* qsort() hands nothing over, so the order lies here meanwhile. */
static const struct nkfb_folder *nkfb_folder_sorted;

static int
nkfb_entries_compare(const void *left, const void *right)
{
    const struct nkfb_entry *a = *(const struct nkfb_entry *const*)left;
    const struct nkfb_entry *b = *(const struct nkfb_entry *const*)right;
    const struct nk_system_file *x = &a->info, *y = &b->info;
    double way = 0;
    int result;
    if (x->is_folder != y->is_folder) return y->is_folder - x->is_folder;
    switch (nkfb_folder_sorted->order) {
    case NKFB_ORDER_NAME: break;
    case NKFB_ORDER_DATE:
        way = ((x->year - y->year) * 12.0 + x->month - y->month) * 31 * 1440 +
            (x->day - y->day) * 1440.0 + (x->hour - y->hour) * 60 +
            x->minute - y->minute;
        break;
    case NKFB_ORDER_KIND:
        way = a->kind_place - b->kind_place;
        if (way == 0)
            way = nkfb_names_compare(nkfb_name_ending(a->name), nkfb_name_ending(b->name));
        break;
    case NKFB_ORDER_SIZE: way = x->size - y->size; break;
    }
    result = way < 0 ? -1 : way > 0;
    if (nkfb_folder_sorted->order == NKFB_ORDER_NAME)
        result = nkfb_names_compare(a->name, b->name);
    if (nkfb_folder_sorted->backwards) result = -result;
    /* equal ones always go by name */
    return result ? result : nkfb_names_compare(a->name, b->name);
}

/* Call it after search, filter or order have changed. */
static void
nkfb_folder_arrange(struct nkfb_folder *f)
{
    int i;
    f->shown_count = 0;
    for (i = 0; i < f->count; ++i) {
        const struct nkfb_entry *e = &f->all[i];
        if (f->filter && e->kind && !nk_file_kind_fits(f->filter, e->name)) continue;
        if (f->search[0] && !nkfb_name_contains(e->name, f->search)) continue;
        f->shown[f->shown_count++] = e;
    }
    nkfb_folder_sorted = f;
    if (f->shown_count)
        qsort((void*)f->shown, (size_t)f->shown_count, sizeof(*f->shown),
            nkfb_entries_compare);
}

/* All kinds in the order of the list: those of the program, then the standard ones that
 * have endings. 0 behind the last. */
static const struct nk_file_kind*
nkfb_folder_kind(const struct nkfb_folder *f, int index)
{
    return index < f->own_kind_count ? &f->own_kinds[index] :
        nk_file_kind_standard(index - f->own_kind_count + 1);
}

static void
nkfb_entry_find_kind(const struct nkfb_folder *f, struct nkfb_entry *e)
{
    const struct nk_file_kind *kind;
    e->kind = nk_file_kind_find(e->name, f->own_kinds, f->own_kind_count);
    /* folders come first, then files without a kind */
    for (e->kind_place = 0; (kind = nkfb_folder_kind(f, e->kind_place)) != 0;
        ++e->kind_place) if (kind == e->kind) return;
    e->kind_place = -1;
}

static int
nkfb_names_count(const char *names)
{
    int count = 0;
    for (; *names; names += strlen(names) + 1) ++count;
    return count;
}

static void
nkfb_folder_add(struct nkfb_folder *f, const char *names, int is_folder)
{
    for (; *names; names += strlen(names) + 1) {
        struct nkfb_entry *e = &f->all[f->count];
        char path[NKFB_PATH_SIZE];
        path[0] = 0;
        nkfb_path_append(path, f->path);
        nkfb_path_append(path, names);
        nk_system_file_info(path, &e->info);
        if (e->info.is_hidden) continue;
        e->info.is_folder = is_folder;
        e->name = names;
        if (!is_folder) nkfb_entry_find_kind(f, e);
        ++f->count;
    }
}

static void
nkfb_folder_free(struct nkfb_folder *f)
{
    nk_system_free(f->folder_names);
    nk_system_free(f->file_names);
    free(f->all);
    free((void*)f->shown);
    f->folder_names = f->file_names = 0;
    f->all = 0;
    f->shown = 0;
    f->count = f->shown_count = 0;
}

/* Reads another folder, or the same one again. Returns 0 and keeps the old
 * content if that is not possible. */
static int
nkfb_folder_read(struct nkfb_folder *f, const char *path)
{
    struct nkfb_folder next = *f;
    size_t room;
    nkfb_path_folder(next.path, path);
    next.count = next.shown_count = 0;
    next.folder_names = nk_system_list_folders(next.path);
    next.file_names = nk_system_list_files(next.path, 0);
    if (!next.folder_names || !next.file_names) {
        nk_system_free(next.folder_names);
        nk_system_free(next.file_names);
        return 0;
    }
    room = (size_t)(nkfb_names_count(next.folder_names) +
        nkfb_names_count(next.file_names)) + 1;
    next.all = (struct nkfb_entry*)calloc(room, sizeof(*next.all));
    next.shown = (const struct nkfb_entry**)calloc(room, sizeof(*next.shown));
    if (!next.all || !next.shown) {
        nkfb_folder_free(&next);
        return 0;
    }
    nkfb_folder_add(&next, next.folder_names, 1);
    nkfb_folder_add(&next, next.file_names, 0);
    nkfb_folder_free(f);
    *f = next;
    nkfb_folder_arrange(f);
    return 1;
}
