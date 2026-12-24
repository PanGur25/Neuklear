/* The style as a text. Everything that is changed becomes a line of the sheet; what
 * the text means is worked out by a context of its own, so that the interface keeps
 * its look until nk_style_editor_apply(). */

static void*
nkse_alloc(nk_handle unused, void *old, nk_size size)
{
    (void)unused; (void)old;
    return malloc(size);
}
static void
nkse_free(nk_handle unused, void *p)
{
    (void)unused;
    free(p);
}
static nk_bool
nkse_prepare(struct nk_style_editor *e, const struct nk_context *ctx)
{
    struct nk_allocator memory;
    int i;
    if (e->entries) return nk_true;
    while (nk_style_get_entry(e->entry_count, &e->entry)) e->entry_count++;
    e->entries = (struct nk_style_entry*)malloc((size_t)e->entry_count * sizeof(*e->entries));
    if (!e->entries) return nk_false;
    for (i = 0; i < e->entry_count; ++i) nk_style_get_entry(i, &e->entries[i]);
    memory.userdata = nk_handle_ptr(0);
    memory.alloc = nkse_alloc;
    memory.free = nkse_free;
    nk_str_init(&e->text, &memory, 1024);
    nk_init(&e->reader, &memory, ctx->style.font);
    for (e->value_count = 0; e->value_count < NK_STYLE_EDITOR_VALUES &&
        nk_style_get_value(&e->style, e->value_count, &e->values[e->value_count]);)
        e->value_count++;
    return nk_true;
}
NK_API void
nk_style_editor_free(struct nk_style_editor *e)
{
    if (!e->entries) return;
    nk_free(&e->reader);
    nk_str_free(&e->text);
    free(e->entries);
    free(e->own_values);
    memset(e, 0, sizeof(*e));
}

/* ------------------------------------------------------------------- values */

static nk_bool
nkse_same_value(const struct nk_style_value *a, const struct nk_style_value *b)
{
    const struct nk_color *color = nk_style_value_color(a), *other = nk_style_value_color(b);
    if (color || other) return color && other && !memcmp(color, other, sizeof(*color));
    if (a->type == NK_STYLE_VALUE_NUMBER || a->type == NK_STYLE_VALUE_FACTOR)
        return !memcmp(a->data, b->data, sizeof(float));
    if (a->type == NK_STYLE_VALUE_PAIR) return !memcmp(a->data, b->data, sizeof(struct nk_vec2));
    return a->type == NK_STYLE_VALUE_ITEM || nk_style_get_choice(a) == nk_style_get_choice(b);
}
static void
nkse_copy_value(const struct nk_style_value *to, const struct nk_style_value *from)
{
    if (to->type == NK_STYLE_VALUE_COLOR) memcpy(to->data, from->data, sizeof(struct nk_color));
    else if (to->type == NK_STYLE_VALUE_ITEM)
        memcpy(to->data, from->data, sizeof(struct nk_style_item));
    else if (to->type == NK_STYLE_VALUE_NUMBER || to->type == NK_STYLE_VALUE_FACTOR)
        memcpy(to->data, from->data, sizeof(float));
    else if (to->type == NK_STYLE_VALUE_PAIR)
        memcpy(to->data, from->data, sizeof(struct nk_vec2));
    else nk_style_set_choice(to, nk_style_get_choice(from));
}
/* All members; font and cursors stay as they are. */
static void
nkse_copy_style(struct nk_style *to, struct nk_style *from)
{
    struct nk_style_value a, b;
    int i;
    for (i = 0; nk_style_get_value(to, i, &a) && nk_style_get_value(from, i, &b); ++i)
        nkse_copy_value(&a, &b);
}
static nk_bool
nkse_is_image(const struct nk_style_value *value)
{
    return value->type == NK_STYLE_VALUE_ITEM && !nk_style_value_color(value);
}
/* A number as it stands in a sheet, whatever the language of the system is. */
static void
nkse_number_text(char *text, float number)
{
    char *comma;
    sprintf(text, "%.4g", number);
    comma = strchr(text, ',');
    if (comma) *comma = '.';
}
static void
nkse_color_text(char *text, struct nk_color c)
{
    if (!c.r && !c.g && !c.b && !c.a) strcpy(text, "transparent");
    else if (c.a == 255) sprintf(text, "#%02x%02x%02x", c.r, c.g, c.b);
    else sprintf(text, "#%02x%02x%02x%02x", c.r, c.g, c.b, c.a);
}
static void
nkse_value_text(char *text, const struct nk_style_value *value)
{
    const struct nk_color *color = nk_style_value_color(value);
    const char *choice;
    text[0] = 0;
    if (color) nkse_color_text(text, *color);
    else if (value->type == NK_STYLE_VALUE_NUMBER || value->type == NK_STYLE_VALUE_FACTOR)
        nkse_number_text(text, *(const float*)value->data);
    else if (value->type == NK_STYLE_VALUE_PAIR) {
        const struct nk_vec2 *pair = (const struct nk_vec2*)value->data;
        nkse_number_text(text, pair->x);
        if (pair->x == pair->y) return;
        strcat(text, " ");
        nkse_number_text(text + strlen(text), pair->y);
    } else if (value->type != NK_STYLE_VALUE_ITEM) {
        choice = nk_style_choice_name(value->type, nk_style_get_choice(value));
        if (choice) strcpy(text, choice);
    }
}

/* ----------------------------------------------------------- values of programs */

/* The present values of a program, as nk_style_own() fills them in. */
static char*
nkse_own_values(struct nk_style_editor *e, const struct nk_style_own *own)
{
    const struct nk_style_own_value *value;
    size_t size = 0;
    for (value = own->values; value->name; ++value)
        size = NK_MAX(size, value->offset + sizeof(struct nk_vec2) + sizeof(int));
    if (size > e->own_size) {
        char *more = (char*)realloc(e->own_values, size);
        if (!more) return 0;
        e->own_values = more;
        e->own_size = size;
    }
    if (size) nk_style_own(&e->reader, own, e->own_values);
    return e->own_values;
}
/* What is known in the interface is known to the reader too. */
static void
nkse_know_programs(struct nk_style_editor *e, const struct nk_context *ctx)
{
    const struct nk_style_own *own;
    int i;
    for (i = 0; (own = nk_style_get_own(ctx, i)) != 0; ++i) nkse_own_values(e, own);
}

/* -------------------------------------------------------------------- the text */

static const char*
nkse_text(const struct nk_style_editor *e, nk_size *len)
{
    const char *text = nk_str_get_const(&e->text);
    *len = (nk_size)nk_str_len_char(&e->text);
    return text ? text : "";
}
static void
nkse_set_text(struct nk_style_editor *e, const char *text, nk_size len)
{
    nk_str_clear(&e->text);
    nk_str_append_text_char(&e->text, text, (int)len);
}
/* The value of a line as a text of its own; "" and false if there is no line. */
static nk_bool
nkse_get(const struct nk_style_editor *e, const char *name, char *value)
{
    nk_size size;
    const char *text = nkse_text(e, &size), *found;
    int len = 0;
    const nk_bool is_there = nk_style_sheet_get(text, size, name, &found, &len);
    if (!is_there) len = 0;
    if (len >= NK_STYLE_EDITOR_VALUE) len = NK_STYLE_EDITOR_VALUE - 1;
    if (len) memcpy(value, found, (size_t)len);
    value[len] = 0;
    return is_there;
}
static void
nkse_say(struct nk_style_editor *e, const struct nk_style_report *report)
{
    if (!report->line) e->message[0] = 0;
    else if (report->file[0])
        sprintf(e->message, "%.40s, line %d: %.90s", report->file, report->line, report->message);
    else sprintf(e->message, "Line %d: %.120s", report->line, report->message);
}
/* Works out the look of the text. Images cannot be written there, so they stay as
 * long as the text says nothing new about their place. */
static nk_bool
nkse_read(struct nk_style_editor *e, nk_bool keep_images)
{
    struct nk_style_report report;
    struct nk_style_value now, old;
    nk_size len;
    const char *text = nkse_text(e, &len);
    int i;
    if (!nk_style_load_sheet(&e->reader, text, len, &e->bases, &report)) {
        nkse_say(e, &report);
        return nk_false;
    }
    for (i = 0; i < e->value_count; ++i) {
        nk_style_get_value(&e->reader.style, i, &now);
        nk_style_get_value(&e->shown, i, &old);
        if (!nkse_is_image(&e->values[i]) ||
            (!keep_images && !nkse_same_value(&now, &old))) nkse_copy_value(&e->values[i], &now);
        nkse_copy_value(&old, &now);
    }
    e->color_count = nk_style_sheet_colors(text, len, &e->bases, e->colors,
        NK_STYLE_EDITOR_COLORS);
    e->color_count = NK_MIN(e->color_count, NK_STYLE_EDITOR_COLORS);
    return nk_true;
}
/* Writes the text anew from the style of a context, on the same base as before. */
static void
nkse_write_anew(struct nk_style_editor *e, struct nk_context *from)
{
    char base[NK_STYLE_EDITOR_VALUE];
    const char *name = e->current[0] ? e->current : "Style";
    nk_size size;
    char *text;
    nkse_get(e, "base", base);
    size = nk_style_save_sheet(from, name, base, &e->bases, 0, 0);
    if (!size) base[0] = 0; /* it is gone */
    if (!size) size = nk_style_save_sheet(from, name, base, &e->bases, 0, 0);
    text = (char*)malloc(size + 1);
    if (!text) return;
    nk_style_save_sheet(from, name, base, &e->bases, text, size + 1);
    nkse_set_text(e, text, size);
    free(text);
}
/* Changes one line; a value of 0 takes it away. A text that would be wrong is not
 * kept, the reason stands in "message". */
static nk_bool
nkse_set(struct nk_style_editor *e, const char *name, const char *value)
{
    nk_size len;
    const char *text = nkse_text(e, &len);
    char *before = (char*)malloc(len + 1);
    nk_bool ok;
    if (!before) return nk_false;
    memcpy(before, text, len);
    e->message[0] = 0;
    ok = nk_style_sheet_set(&e->text, name, value) && nkse_read(e, nk_false);
    if (!ok) {
        nkse_set_text(e, before, len);
        if (!e->message[0]) strcpy(e->message, "This cannot be written in a style.");
    } else {
        e->changed = e->apply = nk_true;
        strcpy(e->touched, value ? name : "");
    }
    free(before);
    return ok;
}
static nk_bool
nkse_is_own(const char *name)
{
    return !strncmp(name, "program ", 8) || !strncmp(name, "module ", 7);
}
/* A line that says the same as the base is not needed, unless somebody has given it
 * a name of a color or a comment. Waits until the mouse is up: a line that comes
 * back later would stand in another place. */
static void
nkse_tidy(struct nk_style_editor *e)
{
    struct nk_style before;
    struct nk_style_value was;
    char name[NK_STYLE_NAME_SIZE];
    const char *text, *value, *at;
    char *copy;
    nk_size size;
    int len, i;
    strcpy(name, e->touched);
    e->touched[0] = 0;
    text = nkse_text(e, &size);
    if (!name[0] || !strchr(name, '.') || nkse_is_own(name) || !strncmp(name, "colors.", 7) ||
        !nk_style_sheet_get(text, size, name, &value, &len) || strstr(name, ".like")) return;
    for (at = value; at < text + size && *at != '\n'; ++at) {
        if (at + 1 < text + size && at[0] == '/' && at[1] == '/') return;
        if (at < value + len && *at == '(') return;
    }
    for (i = 0; i < e->color_count; ++i)
        if ((int)strlen(e->colors[i].name) == len && !strncmp(e->colors[i].name, value, (size_t)len))
            return;
    copy = (char*)malloc(size + 1);
    if (!copy) return;
    memcpy(copy, text, size);
    before = e->style;
    if (nk_style_sheet_set(&e->text, name, 0) && nkse_read(e, nk_false)) {
        for (i = 0; i < e->value_count; ++i) {
            nk_style_get_value(&before, i, &was);
            if (!nkse_same_value(&was, &e->values[i])) break;
        }
    } else i = 0;
    if (i < e->value_count) {
        nkse_set_text(e, copy, size);
        nkse_read(e, nk_false);
    }
    free(copy);
}

/* ------------------------------------------- changes that came past the text */

/* The name that stands for one member only. */
static const struct nk_style_entry*
nkse_find_entry(struct nk_style_editor *e, const struct nk_style_value *wanted)
{
    const struct nk_style_entry *found = 0;
    struct nk_style_value value;
    int i, k;
    for (i = 0; i < e->entry_count; ++i) {
        const struct nk_style_entry *entry = &e->entries[i];
        if (entry->is_part || (found && entry->count >= found->count)) continue;
        for (k = 0; k < entry->count; ++k)
            if (nk_style_entry_value(&e->style, entry->name, k, &value) &&
                value.data == wanted->data) found = entry;
    }
    return found;
}
/* A program may change "style" itself: these members get their lines. */
static void
nkse_sync(struct nk_style_editor *e)
{
    enum {MOST = 24};
    struct nk_style_value shown;
    struct nk_style wanted;
    int i, count = 0;
    int differ[MOST];
    for (i = 0; i < e->value_count; ++i) {
        nk_style_get_value(&e->shown, i, &shown);
        if (nkse_is_image(&e->values[i]) || nkse_same_value(&shown, &e->values[i])) continue;
        if (count < MOST) differ[count] = i;
        ++count;
    }
    if (!count) return;
    wanted = e->style;
    for (i = 0; i < count && count <= MOST; ++i) {
        const struct nk_style_entry *entry = nkse_find_entry(e, &e->values[differ[i]]);
        char text[NK_STYLE_EDITOR_VALUE];
        struct nk_style_value value;
        int k;
        if (!entry) continue;
        text[0] = 0;
        for (k = 0; k < entry->count; ++k) { /* a border has two */
            nk_style_entry_value(&wanted, entry->name, k, &value);
            if (text[0]) strcat(text, " ");
            nkse_value_text(text + strlen(text), &value);
        }
        nk_style_sheet_set(&e->text, entry->name, text);
    }
    if (count <= MOST && nkse_read(e, nk_false)) {
        for (i = 0; i < e->value_count; ++i) {
            struct nk_style_value value;
            nk_style_get_value(&wanted, i, &value);
            if (!nkse_same_value(&value, &e->values[i])) break;
        }
        if (i == e->value_count) return;
    }
    nkse_copy_style(&e->reader.style, &wanted);
    nkse_write_anew(e, &e->reader);
    nkse_read(e, nk_false);
}

/* ------------------------------------------------------- the interface and it */

NK_API void
nk_style_editor_take(struct nk_style_editor *e, const struct nk_context *ctx)
{
    if (!nkse_prepare(e, ctx)) return;
    e->style = ctx->style;
    e->changed = e->apply = nk_false;
    e->touched[0] = 0;
    nkse_know_programs(e, ctx);
    /* the values of programs are in the context as well; it is not changed */
    nkse_write_anew(e, (struct nk_context*)ctx);
    nkse_read(e, nk_true);
}
NK_API nk_bool
nk_style_editor_load(struct nk_style_editor *e, struct nk_context *ctx,
    const char *text, nk_size len, const char *name)
{
    struct nk_style_report report;
    nk_size size;
    char *sheet = 0;
    if (!nkse_prepare(e, ctx)) return nk_false;
    if (!nk_style_load_sheet(ctx, text, len, &e->bases, &report)) {
        nkse_say(e, &report);
        return nk_false;
    }
    size = nk_style_convert(text, len, name, 0, 0, 0, 0);
    if (size) { /* a text of nk_style_save() */
        sheet = (char*)malloc(size + 1);
        if (!sheet) return nk_false;
        nk_style_convert(text, len, name, 0, 0, sheet, size + 1);
        text = sheet;
        len = size;
    } else if (len >= 3 && !memcmp(text, "\xEF\xBB\xBF", 3)) {
        text += 3;
        len -= 3;
    }
    nkse_set_text(e, text, len);
    free(sheet);
    e->style = ctx->style;
    e->changed = e->apply = nk_false;
    e->touched[0] = 0;
    nkse_know_programs(e, ctx);
    nkse_read(e, nk_false);
    nkse_say(e, &report);
    return nk_true;
}
NK_API const char*
nk_style_editor_text(struct nk_style_editor *e, nk_size *len)
{
    *len = 0;
    if (!e->entries) return "";
    nkse_sync(e);
    nkse_tidy(e);
    return nkse_text(e, len);
}
NK_API nk_bool
nk_style_editor_rename(struct nk_style_editor *e, const char *name)
{
    char quoted[NK_STYLE_EDITOR_NAME + 3];
    if (!e->entries) return nk_false;
    sprintf(quoted, "\"%.*s\"", NK_STYLE_EDITOR_NAME, name);
    return nk_style_sheet_set(&e->text, "style", quoted);
}
/* Somebody else has changed the style, such as the list of themes in
 * overview(): take that over instead of undoing it with the next change. */
NK_API void
nk_style_editor_notice(struct nk_style_editor *e, struct nk_context *ctx)
{
    struct nk_style_value now;
    int i;
    for (i = 0; i < e->value_count; ++i) {
        nk_style_get_value(&ctx->style, i, &now);
        if (!nkse_same_value(&now, &e->values[i])) break;
    }
    if (i == e->value_count) return;
    nk_style_editor_take(e, ctx);
    e->changed = nk_true;
}
/* Gives the changes to the interface. Font and cursors stay as they are. */
NK_API void
nk_style_editor_apply(struct nk_style_editor *e, struct nk_context *ctx)
{
    nk_size len;
    const char *text;
    if (!e->apply || !e->entries) return;
    e->apply = nk_false;
    nkse_sync(e);
    text = nkse_text(e, &len);
    nk_style_load_sheet(ctx, text, len, &e->bases, 0); /* also values of programs */
    nkse_copy_style(&ctx->style, &e->style);
}
