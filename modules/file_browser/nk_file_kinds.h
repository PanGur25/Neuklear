/*
 * Kinds of files: what a file is called and how it is shown, by the ending of its
 * name. The file browser uses them, any other module or program can do so too, with or
 * without it.
 *
 *     #include "neuklear.h"
 *     #define NK_FILE_KINDS_IMPLEMENTATION
 *     #include "nk_file_kinds.h"
 *
 *     static const struct nk_file_kind kinds[] = {
 *         {"map", "Maps", "map bsp", NK_FILE_SYMBOL_PICTURE, {120, 200, 160, 255}, 0},
 *         {"script", "Scripts", "lua con", NK_FILE_SYMBOL_TEXT, {0, 0, 0, 0}, 0}
 *     };
 *     const struct nk_file_kind *kind = nk_file_kind_find("E1L1.MAP", kinds, 2);
 *
 * NK_FILE_BROWSER_IMPLEMENTATION includes the implementation already.
 *
 * Kinds of the program come before the standard ones, so they can take over an ending.
 * Small and capital letters count as the same.
 */
#ifndef NK_FILE_KINDS_H_
#define NK_FILE_KINDS_H_

#ifdef __cplusplus
extern "C" {
#endif

enum nk_file_symbol {
    NK_FILE_SYMBOL_FILE, /* an empty sheet */
    NK_FILE_SYMBOL_TEXT, NK_FILE_SYMBOL_SOUND, NK_FILE_SYMBOL_PICTURE,
    NK_FILE_SYMBOL_MOVIE, NK_FILE_SYMBOL_FONT, NK_FILE_SYMBOL_ARCHIVE,
    NK_FILE_SYMBOL_PROGRAM
};

/* Only "name" and "endings" are needed, the rest may be 0. */
struct nk_file_kind {
    const char *name;    /* of one file: "map" */
    const char *filter;  /* in the choice of kinds: "Maps"; 0: the same as "name" */
    const char *endings; /* without dots, separated by spaces: "map bsp tar.gz" */
    enum nk_file_symbol symbol;
    struct nk_color color; /* of the symbol; with an opacity of 0 that of the text */
    const struct nk_image *image; /* a picture instead of the symbol */
};

/* The standard kinds, 0 behind the last one. The first one is for all files that
 * have no other, it has no endings. */
NK_API const struct nk_file_kind *nk_file_kind_standard(int index);

/* The kind of a file, first among "own", which may be 0. Always finds one. */
NK_API const struct nk_file_kind *nk_file_kind_find(const char *file,
    const struct nk_file_kind *own, int count);

/* Whether the file has one of the endings of this kind. */
NK_API nk_bool nk_file_kind_fits(const struct nk_file_kind*, const char *file);

/* Writes what the file is: "WAV sound". "size" is that of "text". */
NK_API void nk_file_kind_text(char *text, int size, const struct nk_file_kind*,
    const char *file);

/* Draws the symbol or the picture in the middle of "place". "color" is for kinds
 * without a color of their own. */
NK_API void nk_file_kind_draw(struct nk_command_buffer*, const struct nk_file_kind*,
    struct nk_rect place, struct nk_color color);

#ifdef __cplusplus
}
#endif

#endif /* NK_FILE_KINDS_H_ */

#if (defined(NK_FILE_KINDS_IMPLEMENTATION) || defined(NK_FILE_BROWSER_IMPLEMENTATION)) && \
    !defined(NK_FILE_KINDS_IMPLEMENTED_)
#define NK_FILE_KINDS_IMPLEMENTED_
#include <math.h>
#include <string.h>
#include "icons.c"
#include "kinds.c"
#endif
