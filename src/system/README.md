# System

`neuklear.h` only builds an interface. It opens no window, reads no mouse and
puts nothing on the screen. The files of this folder do that. They may use the
rest of `src`, the rest of `src` never uses them.

## One program for Windows, Linux and macOS

`neuklear_system.h` is the common layer: window, mouse, keyboard, clipboard,
time and files, with the same functions on all of them. It draws with the
processor and needs no additional library.

```
python src/build.py --platform windows    writes neuklear_windows.h
python src/build.py --platform linux      writes neuklear_linux.h
python src/build.py --platform macos      writes neuklear_macos.h
python src/build.py --platform all        writes neuklear_all.h, for all three
```

Such a file contains `neuklear.h` too, so a program includes only this one:

```c
#define NK_IMPLEMENTATION
#include "neuklear_all.h"

int main(void)
{
    struct nk_system *p = nk_system_open("Example", 800, 600);
    struct nk_context *ctx = nk_system_context(p);
    if (!p) return 1;
    while (nk_system_begin_frame(p)) {
        if (nk_begin(ctx, "Window", nk_rect(20, 20, 240, 120), NK_WINDOW_TITLE)) {
            nk_layout_row_dynamic(ctx, 30, 1);
            if (nk_button_label(ctx, "Press me")) { /* ... */ }
        }
        nk_end(ctx);
        nk_system_end_frame(p, nk_rgb(30, 30, 30));
    }
    nk_system_close(p);
    return 0;
}
```

Windows: Visual C++ needs no list of libraries, other compilers need
`-lgdi32 -lwinmm`. Linux: `-lX11 -lXext -ldl -lm`. macOS:
`-framework Cocoa -lobjc`. All functions are described at
the top of `neuklear_system.h`.

Ukrainian and other Cyrillic letters: define `NK_INCLUDE_CYRILLIC` next to
`NK_IMPLEMENTATION`. Another font: `nk_system_set_font(p, "file.ttf", 16)`,
at any time between two frames.

### OpenGL

`nk_system_open_gl()` opens the same window with an OpenGL context (core
profile, 3.2 or newer). Draw your own picture between `nk_system_begin_frame()`
and `nk_system_end_frame()`, the interface is laid over it:

```c
struct nk_system *p = nk_system_open_gl("Example", 800, 600, 3, 2);
...
nk_system_end_frame(p, nk_rgba(0, 0, 0, 0)); /* no background of its own */
```

`nk_system_gl_function("glClear")` gives the address of a function of OpenGL,
so no additional library is needed. The interface itself is still drawn by the
processor. Example: [opengl/native](../../example/platforms/graphics/opengl/native/).

### Pictures

`nk_system_add_image()` makes a picture for `nk_image()` or a style out of red,
green, blue and opacity. Reading a file is up to the program, see
`example/features/setup.h`.

### Files

Besides reading and writing whole files the layer lists files, folders and
disks (`nk_system_list_files()`, `_folders()`, `_drives()`), tells size and date
(`nk_system_file_info()`) and makes a folder (`nk_system_make_folder()`). Names
are UTF-8 everywhere. `modules/file_browser` uses all of it.

### Docked panels in windows of their own

`nk_system_use_dock()` shows the floating windows of a dock as windows of the
system. On Linux this needs X11 or XWayland; a window manager that places all
windows by itself may put them elsewhere.

### Input methods

Accents that take two presses and languages like Chinese work through the input
method of the system. While a word is being composed, macOS shows it in the text
field, Windows and Linux in a window of the input method.

### What is not there yet

macOS: nobody has built this part on a Mac so far. It was only run against a
small stand-in for Cocoa.

## Single backends

These connect to one certain system or drawing method, each with functions of
its own. Take one of them when the common layer does not fit, for example to
draw with the graphics card.

| Folder | Works on | Files |
|---|---|---|
| `portable` | everywhere | `neuklear_software.h` needs no library and draws into plain memory |
| `linux` | Linux with X11 | Xlib, Xlib with OpenGL 2 and 3, XCB with Cairo; `neuklear_software_x11.h` shows the frame of `neuklear_software.h` in a window |
| `macos` | macOS | only the part of the common layer |
| `windows` | Windows | GDI, GDI+, Direct3D 9, 11 and 12; `neuklear_gdi_multi.h` is GDI for several windows |

`python src/build.py --list` shows their names for `--platform`. [example/platforms](../../example/platforms/)
has complete programs for them.

