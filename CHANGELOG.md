# Changelog

All notable changes of Neuklear. The form follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), the version numbers follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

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

[5.1.0]: https://github.com/PanGur25/Neuklear/compare/v5.0.0...main
[5.0.0]: https://github.com/PanGur25/Neuklear/releases/tag/v5.0.0
