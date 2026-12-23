/*
 * Text editor: a field for a long text, with a choice of font and height above.
 *
 * Define the implementation in one .c file only:
 *
 *     #include "neuklear.h"
 *     #define NK_TEXT_EDITOR_IMPLEMENTATION
 *     #include "nk_text_editor.h"
 *
 *     static const char *fonts[] = {"Built-in", "My font"};
 *     static char text[16 * 1024];
 *     struct nk_text_editor editor;
 *     nk_text_editor_init(&editor, text, sizeof(text));
 *     editor.fonts = fonts;
 *     editor.font_count = 2;
 *
 * Then every frame:
 *
 *     int changed = 0;
 *     if (nk_begin(ctx, "Text", bounds, NK_WINDOW_NO_SCROLLBAR))
 *         changed = nk_text_editor_show(ctx, &editor);
 *     nk_end(ctx);
 *
 * Widgets cannot change a font themselves. So the program does it, after the frame
 * is drawn, and tells how it went:
 *
 *     if (changed) nk_text_editor_font_done(&editor,
 *         load_font(editor.wanted_font, editor.wanted_height));
 *
 * It fills the window or docked panel that is open.
 */
#ifndef NK_TEXT_EDITOR_H_
#define NK_TEXT_EDITOR_H_

#ifdef __cplusplus
extern "C" {
#endif

struct nk_text_editor {
    char *text; /* of the program, ends with 0 */
    int size;   /* of the memory */

    const char *const *fonts; /* names to show */
    int font_count; /* 0: there is no choice, only the text is shown */
    int font, height; /* in use now: index in "fonts", pixels */
    int wanted_font, wanted_height; /* what the user has chosen */
    nk_bool font_failed; /* the last one could not be loaded */
};

NK_API void nk_text_editor_init(struct nk_text_editor*, char *text, int size);

/* Call it between nk_begin() and nk_end(). Returns nk_true when another font or
 * height has been chosen. */
NK_API nk_bool nk_text_editor_show(struct nk_context*, struct nk_text_editor*);

/* The wanted font is in use now, or could not be loaded: then the old one stays. */
NK_API void nk_text_editor_font_done(struct nk_text_editor*, nk_bool loaded);

#ifdef __cplusplus
}
#endif

#endif /* NK_TEXT_EDITOR_H_ */

#if defined(NK_TEXT_EDITOR_IMPLEMENTATION) && !defined(NK_TEXT_EDITOR_IMPLEMENTED_)
#define NK_TEXT_EDITOR_IMPLEMENTED_

NK_API void
nk_text_editor_init(struct nk_text_editor *e, char *text, int size)
{
    e->text = text;
    e->size = size;
    e->fonts = 0;
    e->font_count = 0;
    e->font = e->wanted_font = 0;
    e->height = e->wanted_height = 13;
    e->font_failed = nk_false;
}

NK_API nk_bool
nk_text_editor_show(struct nk_context *ctx, struct nk_text_editor *e)
{
    const int font = e->wanted_font, height = e->wanted_height;
    const float row = ctx->style.font->height + 14;
    const float gap = ctx->style.window.spacing.y;
    float rest = nk_window_get_content_region(ctx).h - 2 * gap;

    if (e->font_count > 0) {
        nk_layout_row_dynamic(ctx, row, 2);
        e->wanted_font = nk_combo(ctx, e->fonts, e->font_count,
            e->wanted_font, (int)row, nk_vec2(nk_widget_width(ctx), 360));
        nk_property_int(ctx, "Height:", 8, &e->wanted_height, 32, 1, 0.2f);
        rest -= row + 2 * gap;
    }
    if (e->font_failed) {
        nk_layout_row_dynamic(ctx, row, 1);
        nk_label(ctx, "This font cannot be loaded, the one before stays.",
            NK_TEXT_LEFT);
        rest -= row + gap;
    }
    nk_layout_row_dynamic(ctx, NK_MAX(rest, 2 * row), 1);
    nk_edit_string_zero_terminated(ctx, NK_EDIT_BOX, e->text, e->size,
        nk_filter_default);
    return e->wanted_font != font || e->wanted_height != height;
}

NK_API void
nk_text_editor_font_done(struct nk_text_editor *e, nk_bool loaded)
{
    e->font_failed = !loaded;
    if (loaded) {
        e->font = e->wanted_font;
        e->height = e->wanted_height;
    } else {
        e->wanted_font = e->font;
        e->wanted_height = e->height;
    }
}
#endif
