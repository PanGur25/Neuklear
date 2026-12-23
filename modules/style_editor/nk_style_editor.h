/*
 * Style editor: shows and changes everything in struct nk_style.
 *
 * Define the implementation in one .c file only:
 *
 *     #include "neuklear.h"
 *     #include "neuklear_system.h"
 *     #define NK_STYLE_EDITOR_IMPLEMENTATION
 *     #include "nk_style_editor.h"
 *     #define NK_STYLE_FILES_IMPLEMENTATION
 *     #include "nk_style_files.h"
 *
 *     static struct nk_style_editor editor;
 *     static const struct nk_style_files files = {"styles", "style.txt", 0};
 *     nk_style_files_start(ctx, &editor, &files);
 *
 * Then every frame; the last call comes after the frame is drawn:
 *
 *     enum nk_style_editor_request request = NK_STYLE_EDITOR_NOTHING;
 *     if (nk_begin(ctx, "Style", bounds, 0))
 *         request = nk_style_editor_show(ctx, &editor);
 *     nk_end(ctx);
 *     nk_style_files_update(ctx, &editor, &files, request);
 *
 * The editor is too large for the stack. It works on a copy of the style and does
 * not touch files. nk_style_files.h does that part with neuklear_system.h. Without
 * it the program calls nk_style_editor_take() at the start, does what
 * nk_style_editor_show() asks for, fills in "names" and "message" and calls
 * nk_style_editor_apply() between two frames.
 */
#ifndef NK_STYLE_EDITOR_H_
#define NK_STYLE_EDITOR_H_

#ifdef __cplusplus
extern "C" {
#endif

#define NK_STYLE_EDITOR_VALUES 1024
#define NK_STYLE_EDITOR_STYLES 64
#define NK_STYLE_EDITOR_NAME 64

enum nk_style_editor_request {
    NK_STYLE_EDITOR_NOTHING,
    NK_STYLE_EDITOR_LOAD,      /* the style "wanted" */
    NK_STYLE_EDITOR_SAVE,      /* under the name "current" */
    NK_STYLE_EDITOR_SAVE_AS    /* under the name "wanted" */
};

struct nk_style_editor {
    /* the styles one can choose */
    char names[NK_STYLE_EDITOR_STYLES][NK_STYLE_EDITOR_NAME];
    int name_count;
    nk_bool fixed; /* the current one cannot be saved over */
    char current[NK_STYLE_EDITOR_NAME];
    char wanted[NK_STYLE_EDITOR_NAME];
    char typed[NK_STYLE_EDITOR_NAME];
    char message[160];

    struct nk_style style;
    nk_bool changed; /* since it was loaded or saved */
    nk_bool apply;   /* since the last nk_style_editor_apply() */

    struct nk_style_value values[NK_STYLE_EDITOR_VALUES]; /* point into "style" */
    int value_count;

    /* the different colors, and which of them a value has */
    struct nk_color palette[NK_STYLE_EDITOR_VALUES];
    int palette_count;
    int palette_index[NK_STYLE_EDITOR_VALUES];
};

/* Takes over the style of the interface. Call it at the start and whenever another
 * style has been loaded. */
NK_API void nk_style_editor_take(struct nk_style_editor*, const struct nk_context*);

/* Notices when somebody else has changed the style, and takes that over. */
NK_API void nk_style_editor_notice(struct nk_style_editor*, struct nk_context*);

/* Gives the changes to the interface. Font and cursors stay as they are. */
NK_API void nk_style_editor_apply(struct nk_style_editor*, struct nk_context*);

/* Call it between nk_begin() and nk_end(). Returns what the program shall do. */
NK_API enum nk_style_editor_request nk_style_editor_show(struct nk_context*,
    struct nk_style_editor*);

#ifdef __cplusplus
}
#endif

#endif /* NK_STYLE_EDITOR_H_ */

#if defined(NK_STYLE_EDITOR_IMPLEMENTATION) && !defined(NK_STYLE_EDITOR_IMPLEMENTED_)
#define NK_STYLE_EDITOR_IMPLEMENTED_
#include <stdio.h>
#include <string.h>
#include "editor.c"
#endif
