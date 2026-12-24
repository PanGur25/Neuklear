/*
 * neuklear_system.h - one window layer for Windows, Linux and macOS
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where a public domain dedication is not recognised, the MIT-0 licence
 * (MIT No Attribution) applies instead. No warranty of any kind.
 *
 * Opens a window, reads mouse, keyboard and clipboard, shows the interface,
 * tells the time and reads and writes files. The same program compiles on
 * all of them. Drawing is done by neuklear_software.h, so no graphics library
 * is needed. A window can also have OpenGL, Direct3D or Vulkan for the program's
 * own pictures; there the graphics card can draw the interface too, see
 * graphics/neuklear_system_graphics_api.h.
 *
 * Usage: include "neuklear.h" first, with these switches on:
 *     NK_INCLUDE_FIXED_TYPES, NK_INCLUDE_DEFAULT_ALLOCATOR,
 *     NK_INCLUDE_FONT_BAKING, NK_INCLUDE_DEFAULT_FONT
 * In exactly one .c file define NK_SYSTEM_IMPLEMENTATION before including
 * this header. A header made with "build.py --platform" does all of this
 * itself and needs only NK_IMPLEMENTATION.
 *
 * Link: Windows  user32 gdi32 winmm (Visual C++ finds them by itself)
 *       Linux    -lX11 -lXext -ldl -lm, compiled with GNU or POSIX extensions
 *       macOS    -framework Cocoa -lobjc
 *
 *     struct nk_system *p = nk_system_open("Title", 800, 600);
 *     struct nk_context *ctx = nk_system_context(p);
 *     while (nk_system_begin_frame(p)) {
 *         ... build the interface with ctx ...
 *         nk_system_end_frame(p, nk_rgb(30, 30, 30));
 *     }
 *     nk_system_close(p);
 *
 * All text, titles and file names included, is UTF-8.
 */
#ifndef NK_SYSTEM_H_
#define NK_SYSTEM_H_

#ifdef __cplusplus
extern "C" {
#endif

struct nk_system;

/* ---------------------------------------------------------------- window */

/* Opens a window whose inside has the given size. Returns NULL on failure.
 * On Linux it also sets the character type of the locale (LC_CTYPE), which
 * typing needs. */
NK_API struct nk_system *nk_system_open(const char *title, int width,
    int height);

/* Closes the window and releases everything; accepts NULL. */
NK_API void nk_system_close(struct nk_system *p);

/* The context to build the interface with. */
NK_API struct nk_context *nk_system_context(struct nk_system *p);

NK_API void nk_system_set_title(struct nk_system *p, const char *title);

/* Opens a window that belongs to another one: a question, a choice of files,
 * settings. It stays above its owner, is minimised together with it and starts in
 * the middle of it with the same style, values of the program and fonts. The
 * processor draws it, whatever draws the owner. With "blocks" the owner takes
 * neither the mouse nor the keys until this window is closed; then it gets the
 * keyboard back. A window that is owned can own others.
 *
 * It has a context of its own. Go on with the frames of all windows in one loop,
 * they do not slow down each other:
 *
 *     while (nk_system_begin_frame(p)) {
 *         ... if (nk_button_label(ctx, "Settings") && !settings)
 *             settings = nk_system_open_owned(p, "Settings", 400, 300, nk_true);
 *         nk_system_end_frame(p, background);
 *         if (settings) {
 *             int open = nk_system_begin_frame(settings);
 *             ... the interface with nk_system_context(settings) ...
 *             nk_system_end_frame(settings, background);
 *             if (!open) {
 *                 nk_system_close(settings);
 *                 settings = 0;
 *             }
 *         }
 *     }
 *
 * Pictures from nk_system_add_image(owner, ...), also those of the style, are shown in
 * it too, as long as they exist. Textures of the graphics card are not.
 *
 * Close it before its owner; one that is left over goes on as a window of its
 * own. Returns NULL on failure. */
NK_API struct nk_system *nk_system_open_owned(struct nk_system *owner,
    const char *title, int width, int height, nk_bool blocks);

/* Asks a question in a window of its own and waits for the answer. The buttons stand
 * side by side: Enter presses the first one, Escape and closing the window mean the last
 * one. With a single button it is a message. The size follows from the text, "\n" begins
 * a new line in it.
 *
 *     static const char *const buttons[] = {"Save", "Don't save", "Cancel"};
 *     switch (nk_system_ask(p, "Editor", "Save the changes?", buttons, 3)) {
 *     case 0: save(); break;
 *     case 1: break;
 *     default: return;
 *     }
 *
 * Without an owner, NULL, it is a window of its own: for an error before the program has
 * a window. Its font is a usual one of the system then.
 *
 * It can be called from anywhere, also in the middle of a frame of the owner, which takes
 * no input and does not go on meanwhile; if it has to, open a window of your own with
 * nk_system_open_owned(). Returns the number of the button, counted from 0, or -1 if the
 * window could not be opened or there are no buttons or more than 15. */
NK_API int nk_system_ask(struct nk_system *owner, const char *title, const char *text,
    const char *const *buttons, int count);

/* Gives a window the style, the values of the program and the fonts of another
 * one, for example after they have changed. Call it between two frames of both.
 * Returns 0 on failure. */
NK_API int nk_system_copy_look(struct nk_system *to,
    const struct nk_system *from);

/* Changes the font of the interface to a TTF or OTF file, NULL stands for the
 * built-in font. The height is in pixels. Call it between two frames, after
 * nk_system_end_frame(). Returns 0 and keeps the old font on failure, see
 * nk_software_set_font(). */
NK_API int nk_system_set_font(struct nk_system *p, const char *path,
    float height);

/* One of several fonts, from a file or from memory. Fill it with zeros first,
 * only the height is always needed. */
struct nk_system_font {
    const char *path;     /* a TTF or OTF file, or */
    const void *ttf;      /* its content, for example inside of the program; */
    nk_size size;         /* NULL for both stands for the built-in font */
    float height;         /* in pixels */
    const nk_rune *range; /* the letters: first and last of each group, 0 at the
                           * end; NULL for the usual ones */
    nk_bool joins;        /* belongs to the font before it in the list, so that
                           * its symbols can stand in the same text */
    float down;           /* moves its letters down, up if it is less than 0 */
};

/* Changes all fonts at once. The first one is for the whole interface, another
 * one for a part of it:
 *
 *     static const nk_rune symbols[] = {0xE000, 0xE0FF, 0};
 *     struct nk_system_font fonts[3];
 *     memset(fonts, 0, sizeof(fonts));
 *     fonts[0].path = "text.ttf"; fonts[0].height = 16;
 *     fonts[1].path = "icons.ttf"; fonts[1].height = 16;
 *     fonts[1].range = symbols; fonts[1].joins = nk_true;
 *     fonts[2].path = "mono.ttf"; fonts[2].height = 15;
 *     nk_system_set_fonts(p, fonts, 3);
 *     ...
 *     if (nk_style_push_font(ctx, nk_system_get_font(p, 2))) {
 *         ... code ...
 *         nk_style_pop_font(ctx);
 *     }
 *
 * Call it between two frames. Returns 0 and keeps the old fonts if one of them
 * cannot be used, see nk_software_set_fonts(). */
NK_API int nk_system_set_fonts(struct nk_system *p,
    const struct nk_system_font *fonts, int count);

/* A font by its place in the list, NULL if there is none. Ask again after the
 * fonts have changed: the old pointers are invalid then. */
NK_API const struct nk_user_font *nk_system_get_font(const struct nk_system *p,
    int place);

/* Makes a picture for the interface out of red, green, blue and opacity, one
 * byte each, and releases it; nk_system_close() releases the rest. See
 * nk_software_add_image(). */
NK_API struct nk_image nk_system_add_image(struct nk_system *p,
    const void *rgba, int width, int height);
NK_API void nk_system_remove_image(struct nk_system *p,
    struct nk_image image);

/* Puts other pixels into a picture or a part of it, as often as in every frame; its
 * struct nk_image stays valid. The size cannot change. Returns 0 on failure, then the
 * picture is as before. See nk_software_update_image(). */
NK_API int nk_system_update_image(struct nk_system *p, struct nk_image image,
    const void *rgba, int x, int y, int width, int height);

/* Whether a picture that is shown larger keeps its pixels as sharp squares, for pixel art
 * and the view of an old game; at first every picture is smooth. See
 * nk_software_sharpen_image(). Textures of the graphics card that belong to the program
 * have settings of their own. */
NK_API void nk_system_sharpen_image(struct nk_system *p, struct nk_image image,
    nk_bool sharp);

/* Size of the inside of the window in pixels. */
NK_API void nk_system_get_size(const struct nk_system *p, int *width,
    int *height);

/* Shows the floating windows of a dock as windows of the system, which can
 * leave the main one. Call it before the dock is built: once, or in every frame,
 * for the same dock again changes nothing. If the main window is moved they
 * stay where they are; on macOS they move along, as is usual there.
 *
 * A program with several docks, one for each workspace, calls it with the one it
 * builds. The windows of the dock before are hidden, and when that one is used
 * again they are back where they were.
 *
 * NULL puts the windows back into the main one. That is also needed before
 * nk_dock_free() of the dock in use. Returns 0 on failure: then they stay inside
 * of the main window, until it is called with NULL or another dock. */
NK_API int nk_system_use_dock(struct nk_system *p, struct nk_dock *dock);

/* ----------------------------------------------------------------- frame */

/* Reads the input. Returns 0 when the user wants to close the window. The
 * window stays open until nk_system_close(), so a program may ask first
 * and go on. */
NK_API int nk_system_begin_frame(struct nk_system *p);

/* Draws the interface, shows it and waits, so that there are no more than
 * NK_SYSTEM_FPS frames per second. In a window with OpenGL the background lies
 * over your own picture: give it an opacity of 0, nk_rgba(0, 0, 0, 0). */
NK_API void nk_system_end_frame(struct nk_system *p,
    struct nk_color background);

/* ------------------------------------------------------------------ keys */

/* What is written on a key in the layout the user has now, for a menu with the
 * controls of a game: NK_SCAN_W is "W", "Z" on a French keyboard, and a Cyrillic
 * letter on a Ukrainian one. Keys that type nothing, and those whose letter is not
 * known, have the name of nk_scan_name(). On macOS that is so for all of them.
 * UTF-8; the text stays valid until the next call. */
NK_API const char *nk_system_key_name(struct nk_system *p, enum nk_scans key);

/* ------------------------------------------------------------------ time */

/* Seconds since some fixed moment. Never goes back. */
NK_API double nk_system_time(void);

NK_API void nk_system_sleep(double seconds);

/* ----------------------------------------------------------------- files */

/* Reads a whole file. One zero byte follows the content, so text can be used
 * as a string; size (may be NULL) does not count it. Returns NULL on failure.
 * Release the result with nk_system_free(). */
NK_API void *nk_system_read_file(const char *path, nk_size *size);

/* Creates or replaces a file. Returns 0 on failure. */
NK_API int nk_system_write_file(const char *path, const void *data,
    nk_size size);

NK_API void nk_system_free(void *data);

/* Full name of a file that lies beside the program, wherever the program was
 * started from: nk_system_beside("fonts/font.ttf"). Returns NULL on
 * failure. Release the result with nk_system_free(). */
NK_API char *nk_system_beside(const char *name);

/* Names of the files in a folder that end with "ending", such as ".txt". A
 * zero byte ends every name, an empty name the list. The order is the one of
 * the system. NULL if there is no such folder. Release the result with
 * nk_system_free(). */
NK_API char *nk_system_list_files(const char *folder, const char *ending);

/* The same for the folders in a folder. */
NK_API char *nk_system_list_folders(const char *folder);

/* The disks of the computer: a path like "C:/" and then a name to show, for
 * each of them. On Linux and macOS these are "/" and what is mounted for the
 * user. The list looks and is released like the ones above. */
NK_API char *nk_system_list_drives(void);

struct nk_system_file {
    int is_folder, is_hidden;
    double size; /* in bytes, 0 for a folder */
    int year, month, day, hour, minute; /* of the last change, local time */
};

/* What the system knows about a file or a folder. Returns 0 if there is
 * none. */
NK_API int nk_system_file_info(const char *path, struct nk_system_file *info);

/* Returns 0 on failure, also if there is something with this name already. */
NK_API int nk_system_make_folder(const char *path);

#ifdef __cplusplus
}
#endif

/* Windows with OpenGL, Direct3D or Vulkan. */
#include "graphics/neuklear_system_graphics_api.h"

#endif /* NK_SYSTEM_H_ */

#if defined(NK_SYSTEM_IMPLEMENTATION) && !defined(NK_SYSTEM_IMPLEMENTED_)
#define NK_SYSTEM_IMPLEMENTED_

#ifndef NK_SYSTEM_FPS
#define NK_SYSTEM_FPS 60
#endif

#ifndef NK_SOFTWARE_IMPLEMENTATION
#define NK_SOFTWARE_IMPLEMENTATION
#endif
#include "portable/neuklear_software.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The part for each system defines struct nk_system and the window, frame
 * and time functions above, and uses the helpers declared here. */

/* fopen() for an UTF-8 name; each system has its own. */
static FILE *nkp_open_file(const char *path, const char *mode);

/* Path of the running program, NULL on failure. Released with free(). */
static char *nkp_program_path(void);

/* Calls nkp_add_name() for everything in a folder but "." and ".."; returns 0
 * if there is no such folder. */
struct nkp_names;
static int nkp_read_folder(const char *folder, struct nkp_names *names);

/* Tells the context how much time has passed since the last frame. */
static void
nkp_start_frame(struct nk_context *ctx, double *frame_start)
{
    const double now = nk_system_time();
    ctx->delta_time_seconds = (float)(now - *frame_start);
    *frame_start = now;
}

/* Each window has its own time for the next frame. In a loop with several of them
 * the first one waits and the others are due by then. */
static void
nkp_wait_for_next_frame(double *next_frame)
{
    const double step = 1.0 / NK_SYSTEM_FPS, now = nk_system_time();
    const double late = now - *next_frame;
    if (late < 0 && late > -2 * step) nk_system_sleep(-late);
    *next_frame = (late > -2 * step && late < step ? *next_frame : now) + step;
}

/* The keys whose name depends on the layout. */
static int
nkp_key_types(enum nk_scans key)
{
    return (key >= NK_SCAN_A && key <= NK_SCAN_9) ||
        (key >= NK_SCAN_MINUS && key <= NK_SCAN_EXTRA);
}

static const char*
nkp_key_name(char name[NK_UTF_SIZE + 1], enum nk_scans key, nk_rune character)
{
    if (!character) return nk_scan_name(key);
    name[nk_utf_encode(character, name, NK_UTF_SIZE)] = 0;
    return name;
}

NK_API void*
nk_system_read_file(const char *path, nk_size *size)
{
    char *data = 0;
    size_t used = 0, room = 0, got;
    FILE *f;
    if (size) *size = 0;
    f = path ? nkp_open_file(path, "rb") : 0;
    if (!f) return 0;
    do { /* the size is not asked for beforehand: not every file knows it */
        if (room - used < 2) {
            const size_t more = room ? room * 2 : 4096;
            char *bigger = more > room ? (char*)realloc(data, more) : 0;
            if (!bigger) goto failed;
            data = bigger;
            room = more;
        }
        got = fread(data + used, 1, room - used - 1, f);
        used += got;
    } while (got);
    if (ferror(f)) goto failed;
    fclose(f);
    data[used] = 0;
    if (size) *size = (nk_size)used;
    return data;

failed:
    fclose(f);
    free(data);
    return 0;
}

NK_API int
nk_system_write_file(const char *path, const void *data, nk_size size)
{
    int ok;
    FILE *f;
    if (!path || (!data && size)) return 0;
    f = nkp_open_file(path, "wb");
    if (!f) return 0;
    ok = !size || fwrite(data, 1, (size_t)size, f) == (size_t)size;
    /* a full disk may show up only here */
    if (fclose(f) != 0) ok = 0;
    return ok;
}

NK_API void
nk_system_free(void *data)
{
    free(data);
}

NK_API char*
nk_system_beside(const char *name)
{
    char *program = nkp_program_path(), *path = 0;
    size_t folder;
    if (program && name) {
        folder = strlen(program);
        while (folder && program[folder-1] != '/' && program[folder-1] != '\\')
            --folder;
        path = (char*)malloc(folder + strlen(name) + 1);
        if (path) {
            memcpy(path, program, folder);
            strcpy(path + folder, name);
        }
    }
    free(program);
    return path;
}

struct nkp_names {
    int folders; /* wanted are folders, not files */
    const char *ending;
    char *text; /* the names, one after the other */
    size_t used;
    int failed;
};

static void
nkp_append_name(struct nkp_names *names, const char *name)
{
    const size_t length = strlen(name);
    char *longer;
    if (names->failed || !length) return;
    longer = (char*)realloc(names->text, names->used + length + 2);
    if (!longer) {
        names->failed = 1;
        return;
    }
    memcpy(longer + names->used, name, length + 1);
    names->used += length + 1;
    longer[names->used] = 0;
    names->text = longer;
}

static void
nkp_add_name(struct nkp_names *names, const char *name, int is_folder)
{
    const size_t length = strlen(name), ending = strlen(names->ending);
    if (length > ending && names->folders == is_folder &&
        !strcmp(name + length - ending, names->ending))
        nkp_append_name(names, name);
}

/* The finished list; an empty one is a list too. */
static char*
nkp_take_names(struct nkp_names *names)
{
    if (names->failed) {
        free(names->text);
        return 0;
    }
    return names->text ? names->text : (char*)calloc(1, 1);
}

static char*
nkp_list(const char *folder, const char *ending, int folders)
{
    struct nkp_names names;
    memset(&names, 0, sizeof(names));
    names.ending = ending ? ending : "";
    names.folders = folders;
    if (!folder || !nkp_read_folder(folder, &names)) return 0;
    return nkp_take_names(&names);
}

NK_API char*
nk_system_list_files(const char *folder, const char *ending)
{
    return nkp_list(folder, ending, 0);
}

NK_API char*
nk_system_list_folders(const char *folder)
{
    return nkp_list(folder, 0, 1);
}

/* The window does not know what draws into it. */
#include "graphics/neuklear_system_renderer.h"

#if defined(_WIN32)
#include "windows/neuklear_system_win32.h"
#elif defined(__APPLE__)
#include "macos/neuklear_system_cocoa.h"
#else
#include "linux/neuklear_system_x11.h"
#endif

#include "graphics/neuklear_system_graphics.h"

#include "portable/neuklear_system_fonts.h"

NK_API int
nk_system_copy_look(struct nk_system *to, const struct nk_system *from)
{
    if (!to || !from || !nk_software_share_fonts(to->gui, from->gui)) return 0;
    nk_style_copy(&to->gui->ctx, &from->gui->ctx);
    return 1;
}

NK_API struct nk_system*
nk_system_open_owned(struct nk_system *owner, const char *title, int width,
    int height, nk_bool blocks)
{
    struct nkp_wish wish;
    struct nk_system *p;
    if (!owner) return 0;
    memset(&wish, 0, sizeof(wish));
    wish.open = nkp_processor_open;
    wish.owner = owner;
    wish.blocks = blocks;
    p = nkp_open(title, width, height, &wish);
    if (!p) return 0;
    if (nk_software_share_images(p->gui, owner->gui)) nkp_family(p)->gui = p->gui;
    nk_system_copy_look(p, owner);
    return p;
}

#include "portable/neuklear_system_ask.h"

NK_API struct nk_image
nk_system_add_image(struct nk_system *p, const void *rgba, int width,
    int height)
{
    if (!p) return nk_image_id(0);
    return p->renderer->call->add_image(p->renderer, p->gui, rgba, width,
        height);
}

/* The renderers with a card see by the number of the picture that it has changed. */
NK_API int
nk_system_update_image(struct nk_system *p, struct nk_image image, const void *rgba,
    int x, int y, int width, int height)
{
    return p ? nk_software_update_image(p->gui, image, rgba, x, y, width, height) : 0;
}

/* The renderers with a card ask the picture whenever they draw it. */
NK_API void
nk_system_sharpen_image(struct nk_system *p, struct nk_image image, nk_bool sharp)
{
    if (p) nk_software_sharpen_image(p->gui, image, sharp);
}

NK_API void
nk_system_remove_image(struct nk_system *p, struct nk_image image)
{
    if (!p) return;
    p->renderer->call->remove_image(p->renderer, p->gui, image);
}

#endif /* NK_SYSTEM_IMPLEMENTATION */
