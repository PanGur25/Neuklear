# Examples

Start with `platforms/software/native`: it needs no additional library and
shows all windows of `common`, the first ones as docked panels. It keeps their
layout in `dock_layout.txt` beside the program; without this file it starts with
the default layout. The panel "Style" changes the look: the styles are
[sheets](../resource/styles/README.md) in the folder `styles` beside the program, `style.txt` has the name of the one in
use. `classic` can be changed and saved too: delete `classic.nks`, and the program
writes it anew with the look that is built into Neuklear. Building again touches
neither `classic` nor styles of your own.

| Folder | Content |
|---|---|
| `platforms` | where Neuklear works: the same windows, shown in different ways |
| `platforms/software` | drawn by the processor: `native` for Windows, Linux and macOS without libraries, `x11` and `wayland` for one system each; `tests` checks the windows on Linux |
| `platforms/graphics` | drawn by the graphics card: `opengl`, `direct3d`. `opengl/native` needs no library: a cube of its own under the interface. Windows with Direct3D and Vulkan of the common layer are described in [src/system](../src/system/README.md#graphics-card) |
| `platforms/system` | drawn by the system itself: GDI and GDI+ on Windows, X11 and Cairo on Linux |
| `common` | the windows all of `platforms` show: overview (its sections are in `overview/`), calculator, canvas, node editor (drag a link off its input to remove it, the wheel zooms), `style_configurator.c` (changes the style, made of the [module](../modules/README.md) `style_editor`); `docking.c` and `text_editor.c` are only used by `native`. The node editor and the text editor themselves are [modules](../modules/README.md) |
| `features` | what can be made: file browser, skins, own drawing, a larger interface. `file_browser` shows the [module](../modules/README.md) of the same name, `file_browser --save` asks for a name to save under. `editors` opens a window for each of the modules sequencer, vector editor, zoom slider and node editor. `several_fonts` has symbols in its texts and another font for code. `several_windows` opens settings, a choice of files and a question in windows that belong to the main one. All of them work on Windows, Linux and macOS, `setup.h` is their shared part |
| `icon`, `stb_image.h` | pictures and the reader for them, used by several programs |

A build puts only the files beside the program that it reads: fonts into `fonts`,
styles into `styles`. Most programs need none, their font is built in. To try one
of the fonts that are commented out in a `main.c`, copy it from `resource` into
`fonts` first.

A program is built in its own folder, with `make` or `build.bat`. The window and
input code of all of them is in [src/system](../src/system/README.md).
