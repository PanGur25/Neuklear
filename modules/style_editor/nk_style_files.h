/*
 * The files of the style editor: a sheet "name.nks" for each style in a folder, and
 * the name of the one in use in a file of its own. Files "name.txt" of
 * nk_style_save() are read as well; saving writes a sheet and leaves them alone. Needs neuklear_system.h; how to use
 * it stands in nk_style_editor.h.
 */
#ifndef NK_STYLE_FILES_H_
#define NK_STYLE_FILES_H_
#include "nk_style_editor.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The style that is always there. It can be changed like the ones of the user. Its
 * template is the look that is built into Neuklear: without the file it is written
 * anew from there. */
#define NK_STYLE_FILES_CLASSIC "classic"

/* The names are seen from the folder of the program. */
struct nk_style_files {
    const char *folder;      /* "styles" */
    const char *choice_file; /* "style.txt"; 0: always start with the classic one */
    const char *fixed;       /* a style that is not overwritten, or 0 */
};

/* Loads the style of the last time, or the classic one. */
NK_API void nk_style_files_start(struct nk_context*, struct nk_style_editor*,
    const struct nk_style_files*);

/* Gives the changes to the interface and does what the window asks for. Call it
 * between two frames. */
NK_API void nk_style_files_update(struct nk_context*, struct nk_style_editor*,
    const struct nk_style_files*, enum nk_style_editor_request);

/* Gives the memory of the editor and the files back. The editor can start again. */
NK_API void nk_style_files_end(struct nk_style_editor*);

#ifdef __cplusplus
}
#endif

#endif /* NK_STYLE_FILES_H_ */

#if defined(NK_STYLE_FILES_IMPLEMENTATION) && !defined(NK_STYLE_FILES_IMPLEMENTED_)
#define NK_STYLE_FILES_IMPLEMENTED_
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "files.c"
#endif
