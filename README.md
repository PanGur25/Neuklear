# Neuklear

**English** · [Українська](README.uk.md)

This is a minimal-state, immediate-mode graphical user interface toolkit
written in ANSI C and licensed under public domain. It was designed as a simple
embeddable user interface for application and does not have any dependencies.
Its core has no default render backend or OS window/input handling but instead
provides a highly modular, library-based approach, with simple input state for
input and draw commands describing primitive shapes as output. So the core
focuses only on the actual UI: widgets, windows, docked panels and styles that
are kept as text. A program that also needs a window, input and drawing can take
them from a separate layer for Windows, Linux and macOS, which needs no
additional library either.

## Features

- Immediate-mode graphical user interface toolkit
- Single-header library
- Written in C89 (ANSI C)
- About 38,000 lines together with the descriptions
- Focus on portability, efficiency and simplicity
- No dependencies (not even the standard library if not wanted)
- Fully skinnable and customizable
- Low memory footprint with total control of memory usage if needed / wanted
- UTF-8 support
- No global or hidden state
- Customizable library modules (you can compile and use only what you need)
- Optional font baker and vertex buffer output
- Docking: panels as tabs, side by side, floating or hidden at the edge
- Works without a mouse too: keyboard and gamepad, with a frame around the element
- Keys by their place for games, hotkeys that act in the window with the focus
- Styles as text files that can be changed while the program runs
- Smooth vector symbols in every size
- Latin letters in the built-in font, Cyrillic ones as an option
- Optional window layer for Windows, Linux and macOS: input, clipboard, files,
  pictures, input methods, docked panels as windows of the system; drawn by the processor,
  OpenGL, Direct3D 9, 11, 12 or Vulkan
- [Documentation of Nuklear](https://Immediate-Mode-UI.github.io/Nuklear/)

## Quick start

Whoever does not want to write a window and a renderer can take the ones in
[src/system](src/system/README.md): one layer for Windows, Linux and macOS.
This writes `neuklear_all.h`, which holds the interface and the window for all
three systems (needs Python 3):

```sh
python src/build.py --platform all
```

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

| System | Build | State |
|---|---|---|
| Windows | `cl main.c`; other compilers need `-lgdi32 -lwinmm` | tested |
| Linux | `cc main.c -lX11 -lXext -ldl -lm` | tested with X11 |
| macOS | `cc main.c -framework Cocoa -lobjc` | written, not yet tried on a Mac |

The processor draws by default. The graphics card can do it too: with OpenGL,
Direct3D 9, 11, 12 or Vulkan, see
[Graphics card](src/system/README.md#graphics-card).

Everything the layer can do is described in
[src/system/README.md](src/system/README.md).

## Usage

This library is self-contained in one single header file and can be used either
in header-only mode or in implementation mode. The header-only mode is used
by default when included and allows including this header in other headers
and does not contain the actual implementation.

The implementation mode requires defining the preprocessor macro
`NK_IMPLEMENTATION` in *one* .c/.cpp file before `#include`ing this file, e.g.:
```c
#define NK_IMPLEMENTATION
#include "neuklear.h"
```
IMPORTANT: Every time you include "neuklear.h" you have to define the same optional flags.
This is very important; not doing it either leads to compiler errors, or even worse, stack corruptions.

## Source layout

`neuklear.h` in this folder is generated, do not edit it. It is packed from
`src/` with `python src/build.py`; programs need only this one file.
With `--platform NAME` the script writes
`neuklear_NAME.h`, which also opens a window and reads the input.

| Folder | Content |
|---|---|
| `src/api` | public declarations, sorted into the same folders as below; `src/neuklear.h` joins them |
| `src/core` | general parts used everywhere: memory, strings, colors, math |
| `src/draw` | draw commands, images, conversion to vertices |
| `src/font` | font baking, atlas, built-in font |
| `src/font/stb` | stb_truetype and stb_rect_pack, used only by the fonts |
| `src/ui` | everything the user sees and touches: |
| `src/ui/context` | context, input, stored state of windows, panels and tables |
| `src/ui/focus` | numbers of the elements, the focus and its frame, hotkeys |
| `src/ui/window` | windows, panels, layout, popups, menus, trees |
| `src/ui/dock` | docking of panels: split tree, tabs, dragging, floating windows, auto-hide, saved layout |
| `src/ui/widgets` | buttons, text fields and all other widgets |
| `src/ui/style` | default theme, ready-made themes, style stacks, the style as text; `sheet` reads, changes and writes style sheets |
| `src/system` | window, input, drawing on Windows, Linux and macOS, drawing with OpenGL, Direct3D and Vulkan; not part of `neuklear.h`, see [src/system/README.md](src/system/README.md) |
| `modules` | finished parts for your own program: file browser, node editor, sequencer, curves, vector editor, text editor, style editor and others; not part of `neuklear.h`, see [modules/README.md](modules/README.md) |
| `debug` | tests of `neuklear.h`, its input, text fields, focus, docking, styles and default font, of `neuklear_software.h` and of the modules; `graphics` compares the graphics card with the processor; `live.py` clicks through a program on a hidden Windows desktop |
| `example` | example programs, see [example/README.md](example/README.md) |
| `resource` | fonts and styles for the programs; a build takes only the files its program reads |
| `resource/CC0_fonts`, `resource/extra_font` | fonts; Dzvin Sans is the default one, `src/font/embed_font.py` puts it into the code |
| `resource/styles` | ready-made styles `classic.nks` and `renaissance.nks`, and the description of their language |
| `_Documents` | task list, the pictures of this page |

The default font shows Latin letters. For Ukrainian and other Cyrillic text define
`NK_INCLUDE_CYRILLIC` next to `NK_IMPLEMENTATION`.

## Docking

Panels that can be split, stacked as tabs, pulled out and hidden at the edge:

```c
struct nk_dock dock; /* keep it between the frames */
nk_dock_init_default(&dock);
nk_dock_place(&dock, "Scene", 0, NK_DOCK_CENTER, 0);
nk_dock_place(&dock, "Files", "Scene", NK_DOCK_BOTTOM, 0.3f);
nk_dock_set_default(&dock);
nk_dock_load(&dock, text, length); /* damaged or missing: the default layout */

/* every frame */
nk_dock_begin(ctx, &dock, "Main", nk_rect(0, 0, width, height));
if (nk_dock_panel_begin(ctx, &dock, "Scene", 0)) {
    /* widgets */
}
nk_dock_panel_end(ctx, &dock);
/* the other panels */
nk_dock_end(ctx, &dock);
if (nk_dock_has_changed(&dock)) {
    /* nk_dock_save() writes the layout as text into a buffer,
     * the program puts it into a file */
}
```

A floating window can hold several panels, docked to each other like in the main
one. With `nk_dock_use_windows()` it can be a window of the system;
`nk_system_use_dock()` of `src/system` does all of that on Windows, Linux and
macOS, also for a program with a dock for each workspace.

Colors and sizes are in `ctx->style.dock`. The whole description is in
`src/api/ui/dock/neuklear_dock.h`, a program with it is
`example/platforms/software/native`.

## Styles

Everything in `struct nk_style` except font, cursors, callbacks and images can be kept in
a file with the ending `.nks`. It is short, because it has only what differs from its base:

```
style "Space dark"
base  renaissance

colors {
    accent  #3f6fb5
}

button {
    background  #303030     // for all states
    hover       accent      // and for one of them
    border      1 lighter(accent, 20%)
}

menu_button like button {
    border  0
}

program space {             // values of your program, see nk_style_own()
    axis_x  #e05050
}
```

`nk_style_load_sheet()` reads such a text and tells the line of a mistake; the look stays
as it was then. `nk_style_save_sheet()` writes one. Files of the older form, which begin
with `neuklear-style 1`, are read as before, and `nk_style_convert()` makes sheets of
them. The language is described in [resource/styles](resource/styles/README.md).

The classic look is built into the code (`nk_style_default()`), `renaissance.nks` is a
dark one with round corners. The panel
"Style" of `example/platforms/software/native` (`modules/style_editor`)
changes all values while the program runs and saves them, also as a style of your own.
If `classic.nks` is missing, the program writes it anew from the look in the code.
The functions are described in `src/api/ui/style/neuklear_style_sheet.h`.

## Modules

`modules` has finished parts for your own program. A module draws into the window or
docked panel that you have opened, so it fits into a tool, a game editor or an
ordinary program:

| Module | What it does |
|---|---|
| `file_browser` | choose a file to open or to save: places, disks, bookmarks, search, table or big symbols |
| `node_editor` | boxes with your widgets, connected by links; zoom, scrolling, menu, map, colors to choose |
| `text_editor` | a field for a long text with a choice of font and height |
| `style_editor` | shows and changes a whole style sheet while the program runs, keeps styles in files |
| `color_row` | a color as four numbers with a sample, in one row |
| `curve_editor` | values that change along an axis: points on curves in steps, straight or smooth |
| `sequencer` | a timeline: rows with bars, a ruler, copying, curves inside of a row |
| `vector_editor` | a pen for paths of Bezier curves: anchors, handles, undo, snapping |
| `zoom_slider` | a scrollbar whose ends change how much is seen |

```c
#define NK_FILE_BROWSER_IMPLEMENTATION /* in one .c file only */
#include "modules/file_browser/nk_file_browser.h"

struct nk_file_browser *files = nk_file_browser_create(NK_FILE_BROWSER_OPEN, 0, 0);

/* every frame, as long as a file is being chosen */
if (nk_begin(ctx, "Open", nk_rect(50, 50, 900, 600), NK_WINDOW_NO_SCROLLBAR))
    if (nk_file_browser_show(ctx, files) == NK_FILE_BROWSER_CHOSEN)
        puts(nk_file_browser_path(files));
nk_end(ctx);
```

The file browser and the files of the styles need the functions for files of
`src/system/neuklear_system.h`. A program can also write these functions itself, for
example to show the archives of a game instead of the disk. The whole description is in
[modules/README.md](modules/README.md).

## Tests

`make test` builds and runs the tests in `debug`, on Windows
`debug\test_windows.bat` does it. Each `test_*.c` there is a program of its own, the
folders hold the parts they share and those of the large ones. `debug/test_xlib.c` needs
an X server, how to run it is written at its top. The windows are checked on Linux with
`make -C example/platforms/software/tests windows`. On Windows `debug/live.py`
operates a program on a hidden desktop, away from the mouse of the user.
`debug/graphics/test_graphics.c` compares what the processor and the graphics card
draw, with every renderer of the system; how to build it is written at its top.

Without OpenGL 3.3 Core `test_windows.bat` leaves out only the parts with OpenGL and names
them at the end as `SKIPPED`; Windows is asked for it, not Neuklear. `NEUKLEAR_OPENGL` takes
a folder with another `opengl32.dll`, for example [Mesa](https://mesa3d.org), which draws
with the processor. The files are copied only beside the test programs. With
`NEUKLEAR_TEST_OPENGL` set to a part of its name the run fails when it gets another OpenGL.
GitHub runs both: with Mesa and without any driver. On Linux `debug/test_opengl_refused.c`
checks what happens when the driver refuses the wanted version.

```bat
set NEUKLEAR_OPENGL=C:\mesa\x64
set NEUKLEAR_TEST_OPENGL=llvmpipe
debug\test_windows.bat test_opengl_probe test_window_size test_graphics_gl
```

```sh
python debug/live.py example/platforms/software/native/bin/demo.exe click:60,390 shot:picture.png
```

## Gallery

![overview](_Documents/gallery/overview.png)
![red theme](_Documents/gallery/overview_red.png)
![docking](_Documents/gallery/docking.png)
![changing the style](_Documents/gallery/style.png)
![node editor](_Documents/gallery/nodes.png)
![skinning](_Documents/gallery/skins.png)
![file browser](_Documents/gallery/file_browser.png)

## Example

The interface is only described in the function `show()` below. What stands
around it, a window, input and drawing, can come from three places; `VARIANT`
chooses one. The file lies beside `neuklear.h`:

```c
/* 1: neuklear_system.h, our own window layer for Windows, Linux and macOS
 * 2: neuklear_gdi.h, a ready backend: it draws, the window is up to you
 * 3: your_..., everything outside of the interface is yours */
#define VARIANT 1

#include <stdlib.h>
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#include "neuklear.h"

/* The interface: the same for all three. */
static void show(struct nk_context *ctx)
{
    enum {EASY, HARD};
    static int op = EASY;
    static float value = 0.6f;

    if (nk_begin(ctx, "Show", nk_rect(50, 50, 220, 220),
        NK_WINDOW_BORDER|NK_WINDOW_MOVABLE|NK_WINDOW_CLOSABLE)) {
        /* fixed widget pixel width */
        nk_layout_row_static(ctx, 30, 80, 1);
        if (nk_button_label(ctx, "button")) {
            /* event handling */
        }

        /* fixed widget window ratio width */
        nk_layout_row_dynamic(ctx, 30, 2);
        if (nk_option_label(ctx, "easy", op == EASY)) op = EASY;
        if (nk_option_label(ctx, "hard", op == HARD)) op = HARD;

        /* custom widget pixel width */
        nk_layout_row_begin(ctx, NK_STATIC, 30, 2);
        nk_layout_row_push(ctx, 50);
        nk_label(ctx, "Volume:", NK_TEXT_LEFT);
        nk_layout_row_push(ctx, 110);
        nk_slider_float(ctx, 0, &value, 1.0f, 0.1f);
        nk_layout_row_end(ctx);
    }
    nk_end(ctx);
}

#if VARIANT == 1 /* ------------------------------------ neuklear_system.h */

#define NK_SYSTEM_IMPLEMENTATION
#include "src/system/neuklear_system.h"

int main(void)
{
    struct nk_system *p = nk_system_open("Example", 800, 600);
    if (!p) return 1;
    while (nk_system_begin_frame(p)) { /* reads the input */
        show(nk_system_context(p));
        nk_system_end_frame(p, nk_rgb(30, 30, 30)); /* draws and shows the frame */
    }
    nk_system_close(p);
    return 0;
}

#elif VARIANT == 2 /* ---------------------------------------- neuklear_gdi.h */

#define NK_GDI_IMPLEMENTATION
#include "src/system/windows/neuklear_gdi.h"

static LRESULT CALLBACK
window_proc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (nk_gdi_handle_event(window, msg, wparam, lparam)) return 0; /* input */
    return DefWindowProcW(window, msg, wparam, lparam);
}

int main(void)
{
    WNDCLASSW wc = {0};
    RECT r = {0, 0, 800, 600};
    HWND window;
    HDC dc;
    GdiFont *font;
    struct nk_context *ctx;
    int running = 1;

    /* the window */
    wc.lpfnWndProc = window_proc;
    wc.hInstance = GetModuleHandleW(0);
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.lpszClassName = L"Example";
    RegisterClassW(&wc);
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    window = CreateWindowW(L"Example", L"Example", WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
        0, 0, wc.hInstance, 0);
    dc = GetDC(window);

    /* the backend */
    font = nk_gdifont_create("Arial", 14);
    ctx = nk_gdi_init(font, dc, 800, 600);
    while (running) {
        MSG msg;
        nk_input_begin(ctx);
        while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = 0;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        nk_input_end(ctx);
        show(ctx);
        nk_gdi_render(nk_rgb(30, 30, 30));
        Sleep(10);
    }
    nk_gdi_shutdown();
    nk_gdifont_del(font);
    ReleaseDC(window, dc);
    return 0;
}

#else /* -------------------------------------------------------- your_... */

int main(void)
{
    struct nk_user_font font;
    struct nk_context ctx;
    const struct nk_command *cmd;

    /* init gui state (once at startup) */
    font.userdata = nk_handle_ptr(your_font_data);
    font.height = your_font_height;
    font.width = your_text_width_calculation;
    nk_init_default(&ctx, &font);

    while (your_window_is_open()) {
        /* mirror your window's input state into neuklear */
        nk_input_begin(&ctx);
        nk_input_motion(&ctx, your_mouse_x, your_mouse_y);
        nk_input_button(&ctx, NK_BUTTON_LEFT, your_mouse_x, your_mouse_y,
            your_mouse_is_down);
        /* nk_input_key(&ctx, ...), nk_input_scroll(&ctx, ...), ... */
        nk_input_end(&ctx);

        show(&ctx);

        /* draw: hand this frame's draw commands to your renderer */
        nk_foreach(cmd, &ctx) {
            switch (cmd->type) {
            case NK_COMMAND_LINE:
                your_draw_line((const struct nk_command_line*)cmd);
                break;
            case NK_COMMAND_RECT:
                your_draw_rect((const struct nk_command_rect*)cmd);
                break;
            default: /* [...] */
                break;
            }
        }
        nk_clear(&ctx);
    }
    nk_free(&ctx);
    return 0;
}

#endif
```

| Variant | Build |
|---|---|
| 1 | as in [Quick start](#quick-start) |
| 2 | `cl main.c user32.lib gdi32.lib msimg32.lib` (Windows) |
| 3 | with your own code in place of `your_...` |

An own backend also tells the keys by their place with `nk_input_scan()`, and a
gamepad with `nk_input_pad()` and `nk_input_pad_stick()`.
An own backend that supports input methods, for Chinese for example, also uses
`nk_input_caret()` and `nk_input_compose()`.

Ready-to-use rendering backends for X11, OpenGL, GDI and Direct3D are in
[src/system](src/system/), Vulkan is there as a part of the common layer. Programs that use them are in
[example/platforms](example/platforms/), each with a `Makefile`, a `build.bat`
or both, e.g.:

```sh
make -C example/platforms/software/native
```

### Keyboard, gamepad and games

The windows of `src/system` and every backend that reports the keys give a program:

```c
const struct nk_input *in = &ctx->input;

/* a camera: by place, so W, A, S, D are right in every layout */
if (!nk_wants_text_input(ctx)) {
    if (nk_input_is_scan_down(in, NK_SCAN_W)) forward();
    if (nk_input_is_scan_pressed(in, NK_SCAN_SPACE)) jump();
}
if (!nk_wants_mouse(ctx)) turn_camera(in->mouse.delta);

/* between nk_begin() and nk_end() only for this window, outside for all of them */
if (nk_hotkey(ctx, NK_MOD_CTRL, NK_SCAN_S)) save();

/* Escape: typing, a list or a question ends first, then it comes here */
if (nk_button_label(ctx, "Cancel") || nk_cancel(ctx)) close_it();

/* Enter presses this button, also without a Tab before */
nk_focus_default(ctx, nk_id(ctx, "Save"));

/* once for the whole drag: one step for undo */
nk_slider_float(ctx, 0, &volume, 1, 0.01f);
if (nk_widget_edit_finished(ctx)) add_undo_step();

/* the last element, here a view of the program: it takes the mouse while the button is held */
nk_image(ctx, view);
if (nk_item_is_hovered(ctx)) zoom(in->mouse.scroll_delta.y);
if (nk_item_is_pressed(ctx, NK_BUTTON_RIGHT)) {
    nk_hold_mouse(ctx);
    turn_camera(in->mouse.delta);
}

/* equal rows: each has numbers of its own */
nk_id_push_int(ctx, row);
if (nk_button_label(ctx, "Delete")) remove_row(row);
nk_id_pop(ctx);
```

Tab, arrows, Enter and Escape, or the cross and the buttons of a gamepad, control the
interface without a mouse; Ctrl+Tab or the shoulder buttons go to the next window, also
to the tabs of a dock. `nk_focus_widget()` includes a widget of your own,
`nk_focus_enable(ctx, nk_false)` turns all of it off. A window with the flag
`NK_WINDOW_NO_CANCEL` does not react to Escape, nor does a module inside of it.

More programs, among them a file browser, are in
[example/features](example/features/).
The interface built above looks like this (enlarged twice):

![example](_Documents/gallery/example.png)

## Credits

Neuklear is based on [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear).
Many thanks to its author Micha Mettke and to everybody who has contributed to
it: without their work there would be no Neuklear.

The author of Nuklear thanks Omar Cornut (ocornut@github) for the
[imgui](https://github.com/ocornut/imgui) library, which was the inspiration,
Casey Muratori for handmade hero and the original immediate-mode graphical user
interface idea, Sean Barrett for the amazing single-header
[libraries](https://github.com/nothings/stb), and Apoorva Joshi for the
single-header [file packer](http://apoorvaj.io/single-header-packer.html).

Embeds `stb_textedit`, `stb_truetype` and `stb_rect_pack` by Sean Barrett (public domain).

Dzvin Sans, the default font, is our own (CC0 1.0). Its Latin letters come from
Aileron by Sora Sagano (dot colon).

## License
Neuklear is available under either public domain (Unlicense) or the Boost Software
License 1.0, whichever you prefer.
See [LICENSE](LICENSE) for more info.
