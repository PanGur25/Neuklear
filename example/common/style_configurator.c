/* The window "Configurator": the module style_editor with the ready-made themes.
 * It writes no files, styles are kept until the program ends. How to keep them in
 * files shows example/platforms/software/native. */
#define NK_STYLE_EDITOR_IMPLEMENTATION
#include "../../modules/style_editor/nk_style_editor.h"

#define CONFIGURATOR_KEPT 8

struct configurator {
    struct nk_style_editor editor;
    struct nk_style kept[CONFIGURATOR_KEPT];
};

/* The themes come first in the list, then the kept styles. */
static int
configurator_find(const struct nk_style_editor *e, const char *name)
{
    int i;
    for (i = 0; i < e->name_count; ++i)
        if (!strcmp(e->names[i], name)) return i;
    return -1;
}

static void
configurator_load(struct nk_context *ctx, struct configurator *c, const char *name)
{
    struct nk_style_editor *e = &c->editor;
    const int at = configurator_find(e, name);
    if (at < 0) return;
    if (at < NK_THEME_COUNT) nk_style_set_theme(ctx, (enum nk_theme)at);
    else {
        e->style = c->kept[at - NK_THEME_COUNT];
        e->apply = nk_true;
        nk_style_editor_apply(e, ctx);
    }
    nk_style_editor_take(e, ctx);
    strcpy(e->current, e->names[at]);
    e->fixed = at < NK_THEME_COUNT;
    e->message[0] = 0;
}

static void
configurator_keep(struct configurator *c, const char *name)
{
    struct nk_style_editor *e = &c->editor;
    int at = configurator_find(e, name);
    if (at >= 0 && at < NK_THEME_COUNT) {
        strcpy(e->message, "This is the name of a theme: choose another one.");
        return;
    }
    if (at < 0) {
        if (e->name_count == NK_THEME_COUNT + CONFIGURATOR_KEPT) {
            strcpy(e->message, "There is no room for more styles.");
            return;
        }
        at = e->name_count++;
        strcpy(e->names[at], name);
    }
    c->kept[at - NK_THEME_COUNT] = e->style;
    strcpy(e->current, e->names[at]);
    e->fixed = e->changed = nk_false;
    strcpy(e->message, "Kept until the program ends.");
}

static void
configurator_start(struct nk_context *ctx, struct configurator *c)
{
    struct nk_style_editor *e = &c->editor;
    for (e->name_count = 0; e->name_count < NK_THEME_COUNT; ++e->name_count)
        strcpy(e->names[e->name_count],
            nk_style_get_theme_name((enum nk_theme)e->name_count));
    nk_style_editor_take(e, ctx);
    strcpy(e->current, e->names[NK_THEME_DEFAULT]);
    e->fixed = nk_true;
}

static int
style_configurator(struct nk_context *ctx)
{
    static struct configurator c; /* too large for the stack */
    struct nk_style_editor *e = &c.editor;
    enum nk_style_editor_request request = NK_STYLE_EDITOR_NOTHING;
    if (!e->value_count) configurator_start(ctx, &c);
    nk_style_editor_notice(e, ctx);

    if (nk_begin(ctx, "Configurator", nk_rect(10, 10, 400, 600), NK_WINDOW_BORDER|
        NK_WINDOW_SCALABLE|NK_WINDOW_MOVABLE|NK_WINDOW_MINIMIZABLE))
        request = nk_style_editor_show(ctx, e);
    nk_end(ctx);

    if (request == NK_STYLE_EDITOR_LOAD) configurator_load(ctx, &c, e->wanted);
    else if (request == NK_STYLE_EDITOR_SAVE) configurator_keep(&c, e->current);
    else if (request == NK_STYLE_EDITOR_SAVE_AS) configurator_keep(&c, e->wanted);
    nk_style_editor_apply(e, ctx);
    return !nk_window_is_closed(ctx, "Configurator");
}
