/*
 * neuklear_system_gl_api.h - OpenGL for programs that use neuklear_system.h.
 * neuklear_system_graphics_api.h includes this file itself.
 */

/* Like nk_system_open(), with an OpenGL context for drawing of your own under
 * the interface. It has the core profile and at least the given version (never
 * less than 3.2), 24 bits of depth and 8 of stencil, two buffers. Returns NULL if
 * the system has no such OpenGL.
 *
 * Draw between nk_system_begin_frame(), which makes the context the current
 * one, and nk_system_end_frame(), which lays the interface over it and shows
 * both. The state of OpenGL is not changed by that.
 *
 * With NK_INCLUDE_VERTEX_BUFFER_OUTPUT the graphics card draws the interface,
 * without it the processor does. Add NK_UINT_DRAW_INDEX if the interface may
 * need more than 65534 vertices. Then nk_image_id() with the number of a texture
 * of your own shows it in the interface, a view of a scene for example. The first
 * row of the texture is the upper one. */
NK_API struct nk_system *nk_system_open_gl(const char *title, int width,
    int height, int major, int minor);

/* Address of an OpenGL function, "glClear" for example, NULL if there is none.
 * Call it after nk_system_open_gl(), convert the result to the real type of
 * the function. Fits loaders that want a function like this one. */
typedef void (*nk_system_gl_proc)(void);
NK_API nk_system_gl_proc nk_system_gl_function(const char *name);
