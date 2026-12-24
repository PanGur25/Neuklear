/*
 * File browser: a place in your program to choose a file to open or to save.
 *
 * Define the implementation in one .c file only:
 *
 *     #include "neuklear.h"
 *     #include "neuklear_system.h"
 *     #define NK_FILE_BROWSER_IMPLEMENTATION
 *     #include "nk_file_browser.h"
 *
 *     struct nk_file_browser *files =
 *         nk_file_browser_create(NK_FILE_BROWSER_OPEN, 0, 0);
 *
 * Then every frame, as long as a file is being chosen:
 *
 *     if (nk_begin(ctx, "Open", bounds, NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_TITLE))
 *         switch (nk_file_browser_show(ctx, files)) {
 *         case NK_FILE_BROWSER_CHOSEN: load(nk_file_browser_path(files)); break;
 *         case NK_FILE_BROWSER_CANCELLED: close_it(); break;
 *         case NK_FILE_BROWSER_BUSY: break;
 *         }
 *     nk_end(ctx);
 *
 *     nk_file_browser_free(files);
 *
 * It fills the window or docked panel that is open. It does not work inside of a
 * popup, because it opens popups itself.
 *
 * Keys, when no field is in use: arrows choose, Enter opens, Backspace goes to the
 * folder around, Escape is the same as Cancel (not in a window with the flag
 * NK_WINDOW_NO_CANCEL). Tab leads to everything else; on a bookmark Delete removes it.
 *
 * Kinds of files that only your program knows get a name, a symbol and a place in the
 * list with nk_file_browser_set_kinds(), see nk_file_kinds.h.
 *
 * Of neuklear_system.h only the functions for files are used. A program with a
 * window layer of its own can include that header without its implementation and
 * write them itself: nk_system_read_file, _write_file, _free, _list_files,
 * _list_folders, _list_drives, _file_info and _make_folder.
 *
 * Names of files are UTF-8. To see Cyrillic ones, define NK_INCLUDE_CYRILLIC or
 * use a font of your own that has these letters.
 */
#ifndef NK_FILE_BROWSER_H_
#define NK_FILE_BROWSER_H_

#include "nk_file_kinds.h"

#ifdef __cplusplus
extern "C" {
#endif

struct nk_file_browser;

enum nk_file_browser_mode {
    NK_FILE_BROWSER_OPEN, /* a file that exists */
    NK_FILE_BROWSER_SAVE  /* any name; asks before a file is replaced */
};

enum nk_file_browser_answer {
    NK_FILE_BROWSER_BUSY, /* the user is still choosing */
    NK_FILE_BROWSER_CHOSEN,
    NK_FILE_BROWSER_CANCELLED
};

/* "folder" is shown first, 0 means the one of the user. "places_file" is the file
 * that keeps the bookmarks and the last folders, 0 if they shall be forgotten.
 * Returns 0 if there is no memory. */
NK_API struct nk_file_browser *nk_file_browser_create(enum nk_file_browser_mode mode,
    const char *folder, const char *places_file);

/* Writes "places_file". 0 is allowed. */
NK_API void nk_file_browser_free(struct nk_file_browser*);

/* Call it between nk_begin() and nk_end(). An answer is given once; the browser
 * can be shown again after it. */
NK_API enum nk_file_browser_answer nk_file_browser_show(struct nk_context*,
    struct nk_file_browser*);

/* Adds kinds of the program in front of the standard ones: they give the files their
 * name and symbol, and the list of kinds has them after "All files". They are not
 * copied and have to stay as they are; 0 removes them. All files are shown again. */
NK_API void nk_file_browser_set_kinds(struct nk_file_browser*,
    const struct nk_file_kind *kinds, int count);

/* Shows only files of one kind, by its "name": "map" or "picture". The user can choose
 * another one. 0 shows all files. Returns 0 if there is no such kind. */
NK_API nk_bool nk_file_browser_choose_kind(struct nk_file_browser*, const char *name);

/* The file that was chosen, with its folder, "" before that. Valid until the next
 * call of another function for this browser. */
NK_API const char *nk_file_browser_path(const struct nk_file_browser*);

/* Puts a name into the field at the bottom, such as "untitled.txt". */
NK_API void nk_file_browser_set_name(struct nk_file_browser*, const char *name);

#ifdef __cplusplus
}
#endif

#endif /* NK_FILE_BROWSER_H_ */

#if defined(NK_FILE_BROWSER_IMPLEMENTATION) && !defined(NK_FILE_BROWSER_IMPLEMENTED_)
#define NK_FILE_BROWSER_IMPLEMENTED_
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "look.c"
#include "folder.c"
#include "places.c"
#include "browser.c"
#include "side.c"
#include "content.c"
#include "window.c"
#endif
