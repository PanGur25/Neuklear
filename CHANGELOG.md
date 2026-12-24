# Changelog

All notable changes of Neuklear. The form follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), the version numbers follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [5.6.1] - 2026-12-24

### Changed

- Every version gets its tag on GitHub, a release is made only for a large one with a name.

### Fixed

- A click into a menu or list also reached the docked panel below it when the window of the
  menu is built before the dock: a tab, a border, a button or a slider there reacted too. Now
  the click is for the menu only, also while the button stays down, and
  `nk_item_is_hovered()` is false in the panel meanwhile.

## [5.6.0] - 2026-12-24

### Added

- Questions to the last element, the same for every kind and also for an own one:
  `nk_item_is_hovered()`, `nk_item_is_pressed()` for any mouse button until it is up, and
  `nk_item_is_changed()`. An open list or menu keeps the mouse from the elements of its
  window, also in the frame in which a click closes it.
- `nk_hold_mouse()` hides the mouse and keeps it in its place as long as it is called in every
  frame, to turn a camera without an end.
- `nk_system_ask()` also works without an owner, for an error before the program has a
  window. It takes a usual font of the system then, with Cyrillic letters.
- `debug/test_opengl_refused.c` checks on Linux what happens when a real driver refuses the
  wanted OpenGL. GitHub runs it with every change.

### Fixed

- A whole number stood still when it was dragged slowly (`nk_property_int()`): the part of the
  movement that is less than one was lost in every frame.
- A picture that changes in every frame got a new texture each time. Now the same one gets
  new pixels, with OpenGL, Direct3D and Vulkan, and the smaller copies are made only when the
  picture is shown reduced. The processor has up to four times less to do.

## [5.5.0] - 2026-12-24

### Added

- `nk_focus_default()` names the main button of a window: Enter presses it without a Tab
  before. A field where Enter makes a new line or is asked for keeps it.
- `nk_widget_edit_finished()` tells once when the user has finished changing the last
  element: one signal for the whole drag of a slider or for everything typed into a field,
  so one step for undo.
- `nk_system_ask()`: a finished window with a question or a message and buttons. It waits
  for the answer; Enter means the first button, Escape and closing mean the last one.
- `nk_system_sharpen_image()` and `nk_software_sharpen_image()`: an enlarged picture shows
  its pixels as sharp squares instead of blurring them, chosen for every picture, on the
  processor, OpenGL, Direct3D and Vulkan.
- `nk_text_wrap_height()`: the height a row needs for all lines of `nk_text_wrap()`.
- The tests with OpenGL also run on GitHub in a real window, drawn by the processor with
  Mesa: `debug/test_windows.bat` takes another `opengl32.dll` through `NEUKLEAR_OPENGL`. The
  run without a driver stays beside it and has to get OpenGL 1.1 of Windows itself.
- `test_windows.bat` compares the pictures of OpenGL with those of the processor too
  (`test_graphics_gl`).

### Fixed

- `nk_text_wrap()` cut off the right edge of a word longer than the line, such as the path
  of a file. It goes on in the next line now, and no line is wider than its place.
- The tests on Windows go on where the computer has no OpenGL 3.3 Core, as on GitHub: only
  the part with OpenGL is left out, and the end of the run names it. Windows itself is asked;
  a mistake of Neuklear stays a failure.

## [5.4.2] - 2026-12-24

**Break me like porcelain**

### Changed

- The code of the text field and of the beginning and the end of a window is divided by
  purpose: input, measuring, scrolling, drawing; title, scrollbars, grip. It behaves and
  looks as before.
- Xlib and Xlib with OpenGL 2 and 3 share one file for keys and mouse. Who copies a single
  header out of `src/system` also needs the folders `linux/shared` and `shared` now. The
  shaders of Direct3D 11 and 12 lie in `windows/d3d11` and `windows/d3d12`, the gamepad of
  Linux in `linux/x11`. The paths that programs include stay the same.
- The version at the top of `neuklear.h` comes from `clib.json`. It said 4.13.4 until now.
- `debug/test_windows.bat` builds and runs all tests on Windows, GitHub does it with every
  change too.

### Fixed

- A key like Down, Home or End in an empty text field could read memory that does not
  belong to it and crash the program. Whether it happened depended on the address.
- Gradients (`nk_fill_rect_multi_color()`): GDI mixed up the two lower corners and ignored
  the opacity, so the colour picker was black. GDI+ and Xlib did not draw them at all.
- The Ctrl key reaches the interface with GDI, GDI+ and Direct3D 9, 11 and 12, so hotkeys
  with Ctrl work there.
- Ctrl with Left and Right goes by words with Xlib and Xlib with OpenGL, and Ctrl+A selects
  all with OpenGL too.
- Two runs of the window tests on Linux at the same time no longer type into the windows
  of each other.

## [5.4.1] - 2026-12-24

### Changed

- Files that had grown over 800 lines are split by topic, their parts lie in folders beside
  them: `src/ui/widgets/edit`, `src/system/windows/win32` and others. `neuklear.h` and the
  paths that programs include stay the same. Who copies a single header out of
  `src/system` also needs its folder now, for GDI, GDI+ and Direct3D also
  `windows/shared`; `python src/build.py --platform NAME` still makes one file of all.
- GDI, GDI+ and Direct3D 9, 11 and 12 share one file for keys, mouse and clipboard.
  `neuklear_gdi_multi.h` draws with the same code as `neuklear_gdi.h`.

### Fixed

- The keys Up and Down reach the interface with `neuklear_gdi.h`, `neuklear_gdi_multi.h`,
  `neuklear_gdip.h`, `neuklear_d3d9.h` and `neuklear_d3d12.h` too. Only
  `neuklear_d3d11.h` had them.
- `neuklear_gdi_multi.h` draws arcs and sectors, and a circle that is only an outline does
  not cover what lies below it.

## [5.4.0] - 2026-12-24

The parts for macOS of the window layer are written, but not yet checked on a real Mac.

### Added

- **Style sheets:** a style is a short file `name.nks` now, with only what differs from its
  base. It has named colors, blocks instead of long names, `like` for an element that is
  almost the same as another one, `lighter`, `darker` and `alpha` for shades, and comments.
  `renaissance` has 334 lines instead of 820 and looks the same. The language is described
  in `resource/styles/README.md`:
  - `nk_style_load_sheet()` reads a sheet and tells the line of a mistake; the old style
    stays then. `nk_style_load()` reads sheets as well as the texts it knew before;
  - `nk_style_save_sheet()` writes the present style, `nk_style_convert()` makes a sheet of
    an old text and keeps the lines of the program with their comments;
  - `nk_style_sheet_get()`, `nk_style_sheet_set()`, `nk_style_sheet_name()` and
    `nk_style_sheet_colors()` read and change single lines of a sheet, all others stay as
    they were written; `nk_style_get_entry()` lists all names of the language.
- **Values of programs and modules in the style:** `nk_style_own()` gives a program its own
  colors and sizes from the block `program NAME` or `module NAME` of a sheet, with standard
  values that can follow the colors of the interface. `nk_style_own_follow()` leaves alone
  what the program has set itself.
- `nk_style_copy()` gives the look of one context to another one.
- `style_editor` shows and changes all that can stand in a sheet: named colors, shades,
  `like`, the base, groups such as all scrollbars, and the values of programs and modules.
  A change touches one line, comments and the order stay. A button beside a value gives it
  back to the base. New: `nk_style_editor_load()`, `nk_style_editor_text()`,
  `nk_style_editor_rename()`, `nk_style_editor_free()`, `nk_style_files_end()`.
- **Several fonts in a window:** `nk_system_set_fonts()` takes a list of fonts and sizes,
  from files or from memory; `nk_system_get_font()` gives one of them for
  `nk_style_push_font()`. A font can join the one before it, so that symbols stand in the
  same text as letters. `nk_software_set_fonts()` and `nk_software_get_font()` do it without
  the window layer. The letters may need more than 512 x 512 pixels now, up to
  1024 x 4096; `tex_mem` of `nk_software_init()` is not used any more and may be `NULL`.
  `example/features/several_fonts.c` shows it.
- **Windows that belong to another one:** `nk_system_open_owned()` opens a window that stays
  above its owner, is minimised with it and, if wanted, keeps the mouse and the keys from it
  until it is closed. It starts with the look of its owner; `nk_system_copy_look()` and
  `nk_software_share_fonts()` give it to a window again. `example/features/several_windows.c`
  shows it.
- **One rule for Escape:** a press does one thing and ends only what is on top: typing, then
  a list or a popup, then the window. `nk_cancel()` tells a program or module that it is its
  turn; the right button of a gamepad does the same. `file_browser` takes it as Cancel.
  A window with the new flag `NK_WINDOW_NO_CANCEL` never gets it.
- **Own kinds of files:** `modules/file_browser/nk_file_kinds.h` describes a kind by its name,
  endings, symbol or picture and color, for the file browser and any other module or program.
  `nk_file_browser_set_kinds()` adds those of the program to the standard ones,
  `nk_file_browser_choose_kind()` chooses the one shown at first.
- `nk_system_update_image()` and `nk_software_update_image()` put new pixels into a picture
  or a part of it, also in every frame; its `struct nk_image` stays valid.
  `nk_software_share_images()` shows the pictures of one interface in another one.
- `nk_layout_free_height()` tells the height of a row that fills a window, group, popup or
  docked panel down to its edge without a scrollbar, with room for rows below it.
- `nk_system_use_dock()` can be called in every frame, and with another dock for each
  workspace: the windows of the dock before are hidden and come back where they were.

### Changed

- Escape also ends typing in a field that was chosen with the mouse, and closes a popup with
  `NK_WINDOW_CLOSABLE` like the button in its title.
- Several windows in one loop do not slow down each other any more: only the first one waits
  for the next frame.
- `resource/styles/classic.txt` and `renaissance.txt` are `classic.nks` and
  `renaissance.nks` now. `nk_style_files.h` saves sheets; it still reads files `.txt`,
  and a sheet of the same name comes first.
- `file_browser` had fixed colors. It follows the style of the interface now, as do
  `node_editor`, `vector_editor`, `curve_editor` and `sequencer`; a sheet can change each of
  them in a block of its own. Colors that a program sets in `style` of `node_editor` or
  `vector_editor` stay.

### Fixed

- `merge_mode` of `struct nk_font_config` added the letters to the first font of an atlas,
  not to the last one as described.
- `nk_style_load_all_cursors()` left the pointer shown at the moment in the old set, which
  may be gone by then.
- A gamepad controlled all windows of a program at once on Windows, not only the one with
  the keyboard.
- Without memory for the letters of a font of the kind OpenType CFF the program crashed.
  The reader of fonts also uses `NK_ASSERT` now instead of `assert`.

## [5.3.1] - 2026-12-24

### Changed

- The examples: `example/common/overview.c` keeps the window and the menu, its sections
  are in `example/common/overview/`. The window looks and works as before.
- The window "Configurator" of the examples is the module `style_editor` now, with the
  ready-made themes. It changes every value of the style, not only those the old one knew.
  `style_configurator()` does not take a table of colors any more.

### Fixed

- A click into an open list, menu or popup also reached the window behind it: the chosen
  item closed the list, and a button there was pressed by the same click. While the
  button of the mouse is held, the window behind stays protected too.
- A window did not react to the mouse any more after the program had stopped showing a
  list that was still open in it.
- `nk_layout_space_bounds()` told the height with the space to the next row in it. It is
  the height given to `nk_layout_space_begin()` now. The map of `node_editor` was cut off
  at the bottom because of that.
- Texts that did not fit with a larger font or in a narrow window: "Copy" and "Paste" of
  `sequencer`, "Add Handles" and "Delete Handles" of `vector_editor`, the numbers and
  names of `color_row` and of the settings of `node_editor`.
- Undo in text fields:
  - letters typed in the middle of a text were not kept as steps. Ctrl+Z skipped them or
    removed a letter at a wrong place. Every letter is a step now, wherever it is typed;
  - a letter that did not fit into a full field became a step and moved the cursor.
    `nk_str_insert_text_utf8()` returns 0 now when nothing was inserted;
  - in a text of more than 32767 letters the cursor jumped to a wrong place, and undoing
    a paste that long read memory outside of the history. For this
    `nk_text_undo_record.delete_length` is an `int` now;
  - redo lost text after large pastes. When the history has no room, only the steps that
    would be repeated last are given up.
- `nk_str_delete_runes()` read a few bytes after the end of a full buffer when the end of
  the text was deleted.

## [5.3.0] - 2026-12-24

### Added

- **Everything can be reached without a mouse now:**
  - the buttons that close and minimize a window or popup. They come after everything
    else in the window; a minimized one can be opened again the same way;
  - the color picker. It has three parts; Enter on one of them lets the arrows change
    the color, Enter or Escape ends that;
  - the tabs, pins and borders of a dock. They are a window of their own for Ctrl+Tab.
    Enter shows a tab, once more goes into the panel; a hidden panel slides out and
    goes back with Escape; a border is moved with the arrows after Enter;
  - the file browser: buttons, places, headings, rows and tiles. Delete removes a
    bookmark, Backspace goes to the folder around.
- `nk_focus_widget()`: makes a widget of your own usable without a mouse.
  `nk_focus_adjust()`: after Enter the arrows change its value.
- **New modules**, each in a folder of its own; `example/features/editors.c` opens a
  window for every one:
  - `sequencer`: a timeline with bars that are moved and resized, a ruler, copying, and
    curves inside of a row;
  - `curve_editor`: curves with points, in steps, straight or smooth;
  - `vector_editor`: a pen for paths of Bezier curves, with handles, undo and snapping;
  - `zoom_slider`: a scrollbar whose ends change how much is seen;
  - `color_row`: a color as four numbers with a sample, in one row.
- Node editor: colors and sizes in `style` with a panel to change them
  (`nk_node_editor_settings.h`), a map of all nodes, `nk_node_editor_fit()`, several
  nodes chosen with a box or with Shift and moved together, names and colors of the
  inputs and outputs, straight links, a zoom that glides.

### Changed

- Ctrl+Tab goes through the windows from top to bottom and from left to right. Before,
  the order changed with every step and some windows never had a turn.
- A number in a property is shown without zeros at its end: `0.5`, not `0.50`.
- Node editor: nodes stop at multiples of 5 pixels, `style.snap = 0` turns that off.

### Fixed

- The arrows reach every row of `nk_list_view_begin()`, also those that are not built
  because they are not visible. Before, the list could not be scrolled up this way.
- All windows lost their state when an active window in the background was closed while
  others lay above it.
- **Frames are drawn while the border of a window is dragged.** On Windows the program
  stood still until then and the new part of the window was black, with every renderer;
  the same for an open window menu. Linux was right already. On macOS the border is now
  moved by the window layer itself; that is only tried against a stand-in for Cocoa.
- Properties cut numbers off instead of rounding them: 0.75 was shown as 0.74, and a
  click into the field stored that. Half of all numbers with two digits were wrong.
- A property with a number larger than 2147483647 could hang the program.
- A number that was dragged with the mouse opened for typing instead, if Tab had led to
  a button or another element that is no field before.
- Node editor: the view goes with the mouse while the middle button is held, not against
  it.

## [5.2.0] - 2026-12-23

### Added

- **Keys by their place on the keyboard**, the same numbers on Windows, Linux and macOS:
  `NK_SCAN_W` is above `NK_SCAN_S` in every layout, a Ukrainian or a French one too.
  `nk_input_is_scan_down()`, `_pressed()` and `_released()` tell the three states; repeats
  of a held key are no new presses, and all keys are up when the window loses the
  keyboard. Text is typed as before.
- `nk_wants_text_input()` and `nk_wants_mouse()`: whether the keyboard and the mouse
  belong to the interface now, so that a camera does not move while somebody types.
- `nk_system_key_name()`: what is written on a key in the layout of the user, for a menu
  with the controls. On macOS it gives the name on a US keyboard, as `nk_scan_name()`.
- **Control without a mouse.** Tab and Shift+Tab go through the elements, arrows to the
  nearest neighbour, Enter or Space presses, Escape closes or stops typing, Ctrl+Tab
  goes to the next window, Shift+F10 opens the menu of the right button. A frame shows
  where the focus is, its look is `focus` in the style. It appears with the first Tab;
  until then arrows and Enter do nothing. `nk_focus_enable()` turns all of it off.
- **Gamepad**: the cross, the left stick and the buttons do the same.
  `nk_input_is_pad_down()` and the others tell the buttons to a game. Windows through
  XInput, Linux through `/dev/input`, macOS through GameController; other backends call
  `nk_input_pad()`.
- `nk_hotkey()`: a hotkey that acts in the window with the focus, or everywhere if
  no window takes it. It goes by the letter: Ctrl+Z is right on a German keyboard too.
- **A permanent number for every element.** `nk_id_push()`, `nk_id_push_int()` and
  `nk_id_push_ptr()` tell equal rows of a list apart, `nk_id_next()` names one element,
  `nk_widget_id()` tells its number, `nk_widget_has_focus()` and `nk_focus_set()` use it.

### Changed

- Tab leads from one text field to the next. A field with `NK_EDIT_ALLOW_TAB` keeps it.
- The memory of a window for text fields, number fields and popups (`nk_edit_state`,
  `nk_property_state`, `nk_popup_state`) recognises elements by their numbers. Some
  members with names like `seq` and `old` are gone; programs had no use for them.

### Fixed

- A text field, number field, combo box or context menu that was in use lost its state
  or gave it to a neighbour when another element appeared above it.
- `nk_buffer_alloc()` calculated an address without memory when a buffer had none.

## [5.1.0] - 2026-12-23

### Added

- **The graphics card draws the interface** in the windows of `src/system`: with OpenGL,
  Direct3D 9, 11, 12 and Vulkan, without GLFW or SDL. New: `nk_system_open_d3d9()`,
  `nk_system_open_d3d11()`, `nk_system_open_d3d12()`, `nk_system_open_vulkan()`, and
  `nk_system_get_...()` for the device and the target of the frame. A program needs
  `NK_INCLUDE_VERTEX_BUFFER_OUTPUT` for that, and `NK_UINT_DRAW_INDEX` for a large
  interface.
- The switches `NK_SYSTEM_D3D9`, `NK_SYSTEM_D3D11`, `NK_SYSTEM_D3D12` and
  `NK_SYSTEM_VULKAN` turn these ways on. OpenGL needs none.
- Textures of the program can be shown in the interface of such a window.
- `debug/graphics`: compares the pictures of the processor and of the graphics card.
- `src/build_shaders.py`: builds the shaders of Direct3D and Vulkan.

### Changed

- Windows and renderers are separate parts: a window does not know what draws into it.
  The renderers are in `src/system/graphics`, the processor is one of them.
- With `NK_INCLUDE_VERTEX_BUFFER_OUTPUT` a window of `nk_system_open_gl()` draws the
  interface with the graphics card, without it with the processor as before.

### Fixed

- The drawn pointer stood in the upper left corner of the window until the mouse came
  into it for the first time.
- Visual C++ gives no warnings any more for the tests with `/W4` and for the examples
  with their own `build.bat`.
- `build.bat` of the examples `d3d11` and `d3d12` finds the shaders again.

## [5.0.0] - 2026-12-23 "Renaissance"

The first edition of Neuklear. It grew out of
[Nuklear](https://github.com/Immediate-Mode-UI/Nuklear) 4.13.4 together with the changes
made there shortly after that release. The changes below are compared with that state.

The first number goes up because a program written for Nuklear needs changes, see
"Moving from Nuklear". No public function was removed and none got other parameters.

### Moving from Nuklear

- Include `neuklear.h` instead of `nuklear.h`. The prefixes `nk_` and `NK_` stay.
- A renderer that reads the draw commands itself: the points of lines, curves, triangles,
  polygons and polylines are now `struct nk_vec2` (float) instead of `struct nk_vec2i`
  (short), and `struct nk_command_text` has a new member `turn`.
- `NK_INCLUDE_DEFAULT_FONT` now gives Dzvin Sans. Its letters differ in width, so texts
  take up other space than before.
- Ready backends for GLFW, SDL, SFML, Allegro and Vulkan are no longer included.

### Added

- **Docking**: panels side by side or as tabs, dragged with guides, floating, or hidden
  at the edge with a pin. A floating window can hold several panels. The layout is saved
  and loaded as text (`nk_dock_*`).
- **Styles as text**: `nk_style_save()` and `nk_style_load()` keep the whole look in a
  text; single values can be found and changed by name; `nk_style_scale()` scales all
  sizes. Two styles are included: `classic` and `renaissance`.
- **Themes**: ten sets of colors with `nk_style_set_theme()`.
- **Window layer** `src/system/neuklear_system.h`: the same program for Windows, Linux
  and macOS without an additional library. Window, mouse, keyboard, clipboard, time,
  files and disks, pictures, change of the font while running, OpenGL, input methods,
  and floating panels as windows of the system.
- **Modules**, finished parts for your own program:
  - `file_browser`: open and save, places, disks, bookmarks, search, table or big symbols;
  - `node_editor`: nodes with your widgets, links that can be taken off, zoom with the wheel;
  - `text_editor`: a long text with a choice of font and height;
  - `style_editor`: changes the whole style while the program runs.
- Smooth vector symbols: check mark, pin, folder, home, computer and kinds of files.
- Turned text: `nk_draw_text_turned()`.
- Check boxes with round corners and a symbol of choice.
- Text that is still being composed by an input method: `nk_input_caret()`,
  `nk_input_compose()`.
- Interface spread over several surfaces: `nk_select_surface()`.
- Cyrillic letters in the built-in font with `NK_INCLUDE_CYRILLIC`.
- `python src/build.py --platform NAME` writes one file with the interface and a window.
- Tests in `debug`, and `debug/live.py`, which clicks through a program on a hidden
  desktop of Windows.
- A Ukrainian README.

### Changed

- The sources are sorted by topic: `src/api`, `core`, `draw`, `font`, `ui`, `system`.
- The demos and examples are joined in `example`, sorted by what draws them. Those in
  `example/features` need neither GLFW nor GLEW any more.
- The processor renderer `rawfb` is now `neuklear_software.h` with the prefix
  `nk_software_`. It draws smooth edges, pictures and turned text.
- Fonts and styles lie in `resource`. A build copies only the files its program reads.

### Removed

- The backends for GLFW, SDL 2, SDL 3, SFML, Allegro 5 and Vulkan with their demos.

### Fixed

- Draw commands were read from memory that had already been released.
- Crashes when memory runs out: command buffer, windows, groups, popups, conversion to
  vertices, font atlas and `stb_truetype`.
- A growing buffer could overwrite the data at its end.
- The picture of the font atlas was released with the wrong allocator or not at all.
- A click that begins and ends within one frame was lost by buttons, check boxes, lists,
  text fields and windows.
- Pasting text with letters of several bytes, such as Cyrillic, read too much memory and
  left garbage; copying it took only a part.
- The fuzzy search told upper from lower case.
- `NK_UCHAR_MAX` was 256 instead of 255, so values that were too large became 0.
- GDI with several windows: the second window lost all key presses.
- Demos: the node editor could write past its memory, the canvas mixed up its paddings.

### Known limits

- macOS: the window layer has only been tried against a stand-in for Cocoa, never on a
  real Mac.
- The file browser has its own dark colors and does not follow the style of the program.

## Before 5.0.0

See the [releases of Nuklear](https://github.com/Immediate-Mode-UI/Nuklear/releases).

[Unreleased]: https://github.com/PanGur25/Neuklear/compare/v5.4.2...main
[5.4.2]: https://github.com/PanGur25/Neuklear/compare/v5.4.1...v5.4.2
[5.4.1]: https://github.com/PanGur25/Neuklear/compare/v5.4.0...v5.4.1
[5.4.0]: https://github.com/PanGur25/Neuklear/compare/v5.3.1...v5.4.0
[5.3.1]: https://github.com/PanGur25/Neuklear/compare/v5.3.0...v5.3.1
[5.3.0]: https://github.com/PanGur25/Neuklear/compare/v5.2.0...v5.3.0
[5.2.0]: https://github.com/PanGur25/Neuklear/compare/95ed7a9...v5.2.0
[5.1.0]: https://github.com/PanGur25/Neuklear/compare/v5.0.0...95ed7a9
[5.0.0]: https://github.com/PanGur25/Neuklear/releases/tag/v5.0.0
