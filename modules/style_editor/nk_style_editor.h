/*
 * Style editor: shows and changes a style sheet with all that can stand in it: named
 * colors, every element, "like", the base, and the values of programs and modules.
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
 * The editor is too large for the stack. It works on the text of the sheet: a change
 * touches one line, everything else, such as comments, the order and lines that
 * nobody knows, stays as it was written. It does not touch files; nk_style_files.h
 * does that part with neuklear_system.h. Without it the program calls
 * nk_style_editor_take() or nk_style_editor_load() at the start, does what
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
#define NK_STYLE_EDITOR_COLORS 256
#define NK_STYLE_EDITOR_VALUE 128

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

    /* A program may change this copy too and set "changed" and "apply". */
    struct nk_style style;
    nk_bool changed; /* since it was loaded or saved */
    nk_bool apply;   /* since the last nk_style_editor_apply() */

    struct nk_style_value values[NK_STYLE_EDITOR_VALUES]; /* point into "style" */
    int value_count;

    /* where the bases of a sheet come from; without it there is only "classic" */
    struct nk_style_bases bases;

    /* the rest belongs to the editor */
    struct nk_str text;             /* the sheet */
    struct nk_context reader;       /* works out what it means */
    struct nk_style shown;          /* the look of the text */
    struct nk_style_named_color colors[NK_STYLE_EDITOR_COLORS];
    int color_count;
    struct nk_style_entry *entries; /* all names of the language */
    struct nk_style_entry entry;
    int entry_count;
    char touched[2 * NK_STYLE_NAME_SIZE + 16]; /* the line that was changed last */
    char new_color[NK_STYLE_NAME_SIZE];
    char typing[2 * NK_STYLE_NAME_SIZE + 16], typing_value[NK_STYLE_EDITOR_VALUE];
    char *own_values;
    size_t own_size;
};

/* Takes over the style of the interface. Call it at the start and whenever another
 * style has been loaded. */
NK_API void nk_style_editor_take(struct nk_style_editor*, const struct nk_context*);

/* Gives the interface the look of a text, a sheet or one of nk_style_save(), and
 * takes it over as it stands there. The name is for a text of nk_style_save(), which
 * becomes a sheet. If something is wrong nothing changes, and "message" tells the
 * line. */
NK_API nk_bool nk_style_editor_load(struct nk_style_editor*, struct nk_context*,
    const char *text, nk_size len, const char *name);

/* The sheet with all changes, to be saved. It is not terminated by a zero and stays
 * where it is until the next call. */
NK_API const char *nk_style_editor_text(struct nk_style_editor*, nk_size *len);

/* Puts another name behind "style" in the sheet. */
NK_API nk_bool nk_style_editor_rename(struct nk_style_editor*, const char *name);

/* Gives the memory back, at the end of the program. */
NK_API void nk_style_editor_free(struct nk_style_editor*);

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
#include <stdlib.h>
#include <string.h>
#include "sheet.c"
#include "controls.c"
#include "editor.c"
#endif
