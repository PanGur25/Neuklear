# System

`neuklear.h` only builds an interface. It opens no window, reads no mouse and
puts nothing on the screen. The files of this folder do that. They may use the
rest of `src`, the rest of `src` never uses them.

## One program for Windows, Linux and macOS

`neuklear_system.h` is the common layer: window, mouse, keyboard, clipboard,
time and files, with the same functions on all of them. By default it draws with
the processor and needs no additional library; the graphics card can do it too.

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

Several fonts and sizes at once, for example one for labels and one for code:
`nk_system_set_fonts()`. Each comes from a file or from memory, when the program has it
inside. Symbols can join the font of the text, so that both stand in one line. A part of
the interface gets its font with `nk_style_push_font(ctx, nk_system_get_font(p, 1))`. The
program `example/features/several_fonts.c` shows all of it.

### Graphics card

The same window with OpenGL, Direct3D or Vulkan. The functions are different only
for opening it, everything else stays as it is:

| Way | Opens the window | Switch | Works on |
|---|---|---|---|
| processor | `nk_system_open()` | | everywhere |
| OpenGL 3.2 or newer | `nk_system_open_gl()` | | Windows, Linux, macOS |
| Direct3D 9, 11, 12 | `nk_system_open_d3d9()`, `_d3d11()`, `_d3d12()` | `NK_SYSTEM_D3D9`, `NK_SYSTEM_D3D11`, `NK_SYSTEM_D3D12` | Windows |
| Vulkan 1.0 or newer | `nk_system_open_vulkan()` | `NK_SYSTEM_VULKAN`, needs the headers of Vulkan | Windows, Linux |

Define the switches everywhere before the header is included, and with them

```c
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT /* the card draws the interface */
#define NK_UINT_DRAW_INDEX              /* also a very large one */
```

A header made with `--platform` has these two already. Without them OpenGL works
too, but the processor draws the interface. All libraries are loaded while the
program runs, so nothing has to be linked.

Draw your own picture between `nk_system_begin_frame()` and
`nk_system_end_frame()`, the interface is laid over it:

```c
struct nk_system *p = nk_system_open_gl("Example", 800, 600, 3, 2);
...
nk_system_end_frame(p, nk_rgba(0, 0, 0, 0)); /* no background of its own */
```

`nk_system_gl_function("glClear")` gives the address of a function of OpenGL,
so no additional library is needed. Example:
[opengl/native](../../example/platforms/graphics/opengl/native/).
`nk_system_get_d3d11()`, `nk_system_get_vulkan()` and their relatives give the
device and the target of the frame, see
[neuklear_system_d3d_api.h](graphics/direct3d/neuklear_system_d3d_api.h) and
[neuklear_system_vk_api.h](graphics/vulkan/neuklear_system_vk_api.h).

A texture of your own, a view of a scene for example, is shown in the interface
with `nk_image_id()` (OpenGL) or `nk_image_ptr()` (the others).

### Windows and renderers

A window does not know what draws into it, and a renderer knows nothing about
input. The border between them is `graphics/neuklear_system_renderer.h`:

| Part | Where | What it does |
|---|---|---|
| window | `windows`, `linux`, `macos` | window, input, clipboard; shows a frame that lies in memory |
| renderer | `graphics/processor`, `opengl`, `direct3d`, `vulkan` | draws the interface and shows it |
| connection | a small file beside the renderer: `neuklear_system_wgl.h`, `_glx.h`, `_nsgl.h`, `_d3d_win32.h`, `_vk_win32.h`, `_vk_xlib.h` | opens the renderer for the window of one system |

A new renderer needs a folder of its own and its lines in
`graphics/neuklear_system_graphics.h` and, for its public functions,
`graphics/neuklear_system_graphics_api.h`. The windows stay as they are. The shaders of
Direct3D and Vulkan lie in the folders `shaders`, `python src/build_shaders.py`
makes the headers out of them.

### Windows that belong to another one

`nk_system_open_owned(p, "Settings", 400, 300, nk_false)` opens a second window: a choice
of files, a question, settings. It stays above its owner, is minimised together with it and
starts with the same style and fonts. With `nk_true` at the end the owner takes neither the
mouse nor the keys until it is closed, then the owner gets the keyboard back.
`nk_system_copy_look()` gives it the look once more when that of the owner has changed.

Each window has a context of its own, and all of them go on in one loop. Only one waits for
the next frame, so five windows are as fast as one. The program
`example/features/several_windows.c` shows a window of each kind.

For a question or a message there is a finished window. It waits for the answer and returns
the number of the button; Enter presses the first one, Escape and closing mean the last one:

```c
static const char *const buttons[] = {"Save", "Don't save", "Cancel"};
if (nk_system_ask(p, "Editor", "Save the changes?", buttons, 3) == 0) save();
```

With NULL instead of `p` it needs no window: for an error before the program has one.

On Linux the window manager keeps the order of the windows; one that ignores the usual hints
may do it differently, but the owner does not take the input there either. On macOS the
window also moves along with its owner, as is usual there.

### Pictures

`nk_system_add_image()` makes a picture for `nk_image()` or a style out of red,
green, blue and opacity. Reading a file is up to the program, see
`example/features/setup.h`.

`nk_system_update_image()` puts new pixels into a picture or a part of it, for a map, small
views of files or the frame of a game. The `struct nk_image` stays valid, no new memory is
needed, and it can be done in every frame: 1280 x 720 pixels take 2 to 5 ms with a
graphics card. The size of a picture never changes; for another one add a new picture and
remove the old one. If the call fails, the old picture stays.

Enlarged pictures are smooth. For the frame of an old game or a tile of a map
`nk_system_sharpen_image(p, image, nk_true)` shows the pixels as sharp squares, for this
picture only and until it is called with `nk_false`.

### Files

Besides reading and writing whole files the layer lists files, folders and
disks (`nk_system_list_files()`, `_folders()`, `_drives()`), tells size and date
(`nk_system_file_info()`) and makes a folder (`nk_system_make_folder()`). Names
are UTF-8 everywhere. `modules/file_browser` uses all of it.

### Docked panels in windows of their own

`nk_system_use_dock()` shows the floating windows of a dock as windows of the
system. On Linux this needs X11 or XWayland; a window manager that places all
windows by itself may put them elsewhere.

It can be called in every frame, the same dock again changes nothing. A program with
several workspaces has a dock for each one:

```c
struct nk_dock *dock = &docks[workspace];
nk_system_use_dock(p, dock);
nk_dock_begin(ctx, dock, "Main", area);
```

The windows of the dock before are hidden. When it is used again, they are back where they
were. `NULL` puts the windows back into the main one. On macOS all of this is not yet
checked on a real Mac.

### Keys and gamepad

The windows of `neuklear_system.h` tell each key by its place (`nk_input_is_scan_down()`)
besides the text it types, and `nk_system_key_name()` tells what is written on it. All
keys are up when another program gets the keyboard.

A gamepad is found by itself, also when it is plugged in later. Windows: XInput, so those
of the Xbox and those that act like one. Linux: `/dev/input/event*`; the user needs the
right to read them, which desktops give. macOS: GameController, not yet checked on a real
Mac. Nothing has to be linked.

The other files of this folder, with their own window code, do not know gamepads; only
`neuklear_software_x11.h` tells the places of the keys.

### Input methods

Accents that take two presses and languages like Chinese work through the input
method of the system. While a word is being composed, macOS shows it in the text
field, Windows and Linux in a window of the input method.

### What is not there yet

macOS: nobody has built this part on a Mac so far. It was only run against a
small stand-in for Cocoa. The graphics card works there only through OpenGL, Metal
is not there yet.

## Single backends

These connect to one certain system or drawing method, each with functions of
its own. Take one of them when the common layer does not fit, for example when the
program has a window already.

| Folder | Works on | Files |
|---|---|---|
| `graphics` | see above | the renderers of the common layer |
| `portable` | everywhere | `neuklear_software.h` needs no library and draws into plain memory |
| `linux` | Linux with X11 | Xlib, Xlib with OpenGL 2 and 3, XCB with Cairo; `neuklear_software_x11.h` shows the frame of `neuklear_software.h` in a window |
| `macos` | macOS | only the part of the common layer |
| `windows` | Windows | GDI, GDI+, Direct3D 9, 11 and 12; `neuklear_gdi_multi.h` is GDI for several windows |

Programs include the files that lie directly in these folders. The folders below them
(`windows/gdi`, `linux/xcb`, `portable/software` and so on) hold the parts of the header with
the same name. What several headers have in common lies in a folder `shared`:
`windows/shared` for GDI, GDI+ and Direct3D, `linux/shared` for the three of Xlib, and
`shared` beside these folders for both systems. To copy a backend into your program, take
the header together with its folders, or make one file of it with
`python src/build.py --platform NAME`.

`python src/build.py --list` shows their names for `--platform`. [example/platforms](../../example/platforms/)
has complete programs for them.

