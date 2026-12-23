/*
 * Shared by all examples: neuklear.h with our own window layer, and loading of
 * pictures. Include it once, in place of neuklear.h.
 */
#ifndef EXAMPLE_SETUP_H_
#define EXAMPLE_SETUP_H_

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SYSTEM_IMPLEMENTATION
#include "../../neuklear.h"
#include "../../src/system/neuklear_system.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "../stb_image.h"

#define WINDOW_WIDTH 1200
#define WINDOW_HEIGHT 800

#define MAX(a,b) ((a) < (b) ? (b) : (a))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define LEN(a) (sizeof(a)/sizeof(a)[0])

static void
die(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputs("\n", stderr);
    exit(EXIT_FAILURE);
}

static struct nk_system*
window_open(const char *title)
{
    struct nk_system *window = nk_system_open(title, WINDOW_WIDTH, WINDOW_HEIGHT);
    if (!window) die("failed to open a window");
    return window;
}

/* The name is seen from the folder of the program. */
static struct nk_image
image_load(struct nk_system *window, const char *name)
{
    int width, height, channels;
    nk_size size;
    struct nk_image image;
    char *path = nk_system_beside(name);
    void *file = nk_system_read_file(path, &size);
    unsigned char *pixels = file ? stbi_load_from_memory((unsigned char*)file,
        (int)size, &width, &height, &channels, 4) : NULL;
    if (!pixels) die("failed to load image: %s", name);
    image = nk_system_add_image(window, pixels, width, height);
    stbi_image_free(pixels);
    nk_system_free(file);
    nk_system_free(path);
    return image;
}

/* The program may name a font of its own on the command line. */
static void
font_from_arguments(struct nk_system *window, int argc, char *argv[])
{
    if (argc > 1 && !nk_system_set_font(window, argv[1], 13))
        die("failed to load font: %s", argv[1]);
}

#endif /* EXAMPLE_SETUP_H_ */
