# Modules

Finished parts for your own program. A module draws into the window or docked panel
that you have opened, so it fits into a tool, a game editor or an ordinary program,
with any backend.

| Module | What it does | Needs besides `neuklear.h` |
|---|---|---|
| `file_browser` | choose a file to open or to save: places, disks, bookmarks, search, table or big symbols | the functions for files of `src/system/neuklear_system.h` |
| `node_editor` | boxes with your widgets, connected by links; zoom, scrolling, menu, map, colors to choose | nothing; `nk_node_editor_settings.h`, a panel for its colors and sizes, needs `color_row` |
| `text_editor` | a field for a long text with a choice of font and height | nothing |
| `style_editor` | shows and changes a whole [style sheet](../resource/styles/README.md) while the program runs: named colors, every element, values of programs and modules | nothing; `nk_style_files.h`, which keeps the styles in files, needs the functions for files |
| `color_row` | a color as four numbers with a sample, in one row | nothing |
| `curve_editor` | values that change along an axis: points on curves in steps, straight or smooth | nothing |
| `sequencer` | a timeline: rows with bars, a ruler, copying, curves inside of a row | `curve_editor` and `zoom_slider` beside it |
| `vector_editor` | a pen for paths of Bezier curves: anchors, handles, undo, snapping | `color_row` beside it |
| `zoom_slider` | a scrollbar whose ends change how much is seen | nothing |

## How to use one

Copy its folder, or leave it where it is. Include the header after `neuklear.h`, in
one `.c` file with the implementation:

```c
#include "neuklear.h"
#include "neuklear_system.h"
#define NK_FILE_BROWSER_IMPLEMENTATION
#include "modules/file_browser/nk_file_browser.h"

struct nk_file_browser *files = nk_file_browser_create(NK_FILE_BROWSER_OPEN, 0, 0);

/* every frame, as long as a file is being chosen */
enum nk_file_browser_answer answer = NK_FILE_BROWSER_BUSY;
if (nk_begin(ctx, "Open", nk_rect(50, 50, 900, 600), NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_TITLE))
    answer = nk_file_browser_show(ctx, files);
nk_end(ctx);
if (answer == NK_FILE_BROWSER_CHOSEN)
    puts(nk_file_browser_path(files));
```

The other modules work in the same way. The beginning of each header describes how.

Kinds of files are described in `file_browser/nk_file_kinds.h`: a name, endings, a symbol or
picture and a color. The file browser takes those of the program with
`nk_file_browser_set_kinds()` and lists them beside the standard ones;
`nk_file_browser_choose_kind()` tells which files are shown at first. The header can also be
used alone, for example by a list of files of your own.

Escape is the same as the button Cancel of a module, after it has ended typing and closed
lists. A window with the flag `NK_WINDOW_NO_CANCEL` leaves it out.

| Module | Program that shows it |
|---|---|
| `file_browser` | `example/features/file_browser.c` |
| `node_editor` | `example/common/node_editor.c`, a part of all `example/platforms`; with its settings `example/features/editors.c` |
| `sequencer`, `curve_editor`, `vector_editor`, `zoom_slider`, `color_row` | `example/features/editors.c` |
| `text_editor` | `example/platforms/software/native` |
| `style_editor` | `example/platforms/software/native`; without files `example/common/style_configurator.c`, a part of most `example/platforms` |

## Colors

The modules take their colors from the style, so a theme or another style changes them at
once. A sheet can say more in a block for each module:

```
module file_browser {
    accent      #3f6fb5
    row_height  28
}
```

The names are in [resource/styles](../resource/styles/README.md#programs-and-modules). The
modules do not need `style_editor` for that: any program that loads a style changes them.
Colors that your program sets itself, such as `style` of `node_editor`, stay as they are.

## With a window layer of your own

The functions for files are the only link to `neuklear_system.h`. Include that header
without `NK_SYSTEM_IMPLEMENTATION` and write these functions yourself, for example to
show the archives of a game instead of the disk. `debug/test_modules.c` does it with
files that are only in memory.

## A new module

- A folder with the header `nk_NAME.h`; the header includes the other files when
  `NK_NAME_IMPLEMENTATION` is defined.
- Public names begin with `nk_NAME_`, all others are `static` with a short prefix.
- Colors and sizes that belong to the look are values of the style, in a block
  `module NAME` of the sheet: `nk_style_own()` reads them, `nk_style_own_follow()` too if
  the program can change them. Nothing else links a module to a style editor.
- It draws between `nk_begin()` and `nk_end()` of the program and leaves the style of
  the program as it was.
- Nothing in `src` may use a module.
