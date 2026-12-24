# Neuklear tasks

Goal: make Neuklear a multi-purpose framework - one interface toolkit for game engines, games and ordinary programs, like Qt.
Pure C, one code for Windows, Linux and macOS.

Neuklear now works like ImGui: the program describes the whole window again every frame and keeps the state itself.
`neuklear.h` is built from `src/`, do not edit it by hand.

Priority (`!`) is not decided yet. The numbers are permanent.

## Foundation
| No. | ! | Task |
|---|---|---|
| N-01 | | Two modes on the same widgets: game (drawn every frame over the game) and program (system windows, drawn only after changes) |
| N-02 | | A widget tree that remembers its own state |
| N-03 | | Events and signals: "pressed", "changed", "selected" |
| N-05 | | Layout: rows, columns, grid, splitters, stretching together with the window |

## For programs (like Qt)
| No. | ! | Task |
|---|---|---|
| N-11 | | Table: columns, sorting, selecting several rows, renaming in the row, thousands of rows without slowdown. Also: changing column width and order with the mouse, hidden columns, frozen header and first columns, saving all this to a file. There is no table now, only `nk_list_view` with rows of equal height |
| N-12 | | Tree, tabs, list with icons |
| N-14 | | Dialogs, clipboard, dragging files. Windows that belong to another one are ready (`nk_system_open_owned()`), not yet checked on a real Mac. "Open" and "Save" exist as `modules/file_browser`, still to do: several files at once, the question dialog |

## For games
| No. | ! | Task |
|---|---|---|
| N-20 | | Drawing the interface straight into the game frame |
| N-21 | | Own pictures instead of the standard look: buttons, frames, cursor, the game's font |
| N-22 | | Control from the keyboard and gamepad without a mouse is ready and checked by tests, also in the title of a window, the colour picker, a dock and the file browser. Still to do: try a real gamepad on Windows and Linux, everything on a real Mac |
| N-23 | | Ready parts: inventory with dragging, dialogue, health bars, developer console |

## Common
| No. | ! | Task |
|---|---|---|
| N-30 | | The common layer `src/system/neuklear_system.h` is ready and checked on Windows and Linux, also with OpenGL, Direct3D and Vulkan. Still to do: build and check the macOS part on a real Mac: the window, separate panel windows and changing between docks, windows that belong to another one, several fonts, new pixels in a picture, dragging the border of a window, accents and input methods (so far checked only against a stand-in for Cocoa) |
| N-31 | | Themes: 10 ready colour sets exist (`nk_style_set_theme`), and styles have a language of their own (`resource/styles/README.md`), which programs and modules use too. Still to do: "like Windows" and a game one. Screen scale is N-52 |
| N-33 | | Check on a real program: a working window with a table, a tree and fields |
| N-34 | | Check on a real game: menu and inventory |
| N-42 | | Wayland in `src/system/linux`: the window and the program are now mixed in `example/platforms/software/wayland/main.c`, there is no separate header |
| N-81 | | OpenGL tests: a real driver that refuses exactly the Core Profile, on Linux. The standard (`WGL_ARB_create_context`) demands Core from every driver with 3.2 or newer, so look for one that has less. Known: on Windows Mesa gives `ERROR_INVALID_PROFILE_ARB` only for a wrong mask; Mesa 20.1 with `MESA_EXTENSION_OVERRIDE=-GL_ARB_texture_buffer_object` has no Core at all and refuses without an error code; with `MESA_GL_VERSION_OVERRIDE=4.6COMPAT` it gives a context without Core and reports no error. On Linux check whether GLX answers `GLXBadProfileARB`. On the way: `test_real` in `debug/test_opengl_probe.c` prints the error code for version 9.9 but does not check it |

## Closing the gap with Dear ImGui and Qt
Compared on 2026-12-23: Dear ImGui 1.93.2 WIP (docking branch) and the Qt 6 documentation against our code.
We take only ideas, the implementation is our own. What was already planned is refined above: N-10, N-11, N-13, N-22.

### First: the rest stands on this
| No. | ! | Task | From |
|---|---|---|---|
| N-51 | | Questions to the last element: hovered, pressed, just changed. Focused (`nk_widget_has_focus`) and editing finished (`nk_widget_edit_finished`) exist | ImGui |
| N-52 | | Screen scale (DPI): get it from the system, rebuild the font and the sizes, react when the window moves to another monitor. `nk_style_scale` exists, the window layer does not ask for the scale | both |
| N-53 | | Letters on demand: add them to the atlas when they first occur, and in any size. The set of letters is now given in advance | ImGui |
| N-13 | | Text field: selection and undo exist. Still to do: line wrapping, a hint in an empty field, password, completion and history, search, script highlighting | own |
| N-56 | | Tabs as an ordinary element, not only in dock panels: order with the mouse, closing, a "not saved" mark | both |
| N-10 | | Menu, context menu, toolbar, status bar. Menus exist, but without nested submenus, check marks and hotkey labels | own |

### Elements
| No. | ! | Task | From |
|---|---|---|---|
| N-54 | | Selecting several: Ctrl, Shift, a frame with the mouse, "select all". The program keeps the selection itself. Shared by the table, the tree and tiles | ImGui |
| N-55 | | Dragging between elements: from where, to where, what exactly, a picture under the mouse. Separately, files from the system into our window | both |
| N-57 | | Numbers: several in a row (X Y Z), a range, logarithmic and vertical sliders, typing straight into a slider | ImGui |
| N-58 | | Scroll to an element; long lists with rows of different height | ImGui |
| N-59 | | A checkbox with a third state, "partly" | ImGui |
| N-60 | | Cursor shape: hand, text, resizing. The core says which one is needed, the window layer sets it | ImGui |

### For programs
| No. | ! | Task | From |
|---|---|---|---|
| N-61 | | Data separate from the view: the table and the tree ask the program for a row and do not keep a copy; sorting and filtering on top | Qt |
| N-62 | | Undo and redo for the whole program: a stack of actions, merging of small ones, a "saved" mark | Qt |
| N-63 | | Translation of the interface: strings from a language file, plural forms, changing the language on the fly | Qt |
| N-64 | | Program settings in a file: window sizes, recent files, the user's choices. Styles and the panel layout already work this way | both |
| N-65 | | Accessibility: programs that read the screen. Look at AccessKit: it has a layer for C and needs permanent numbers from us, they are ready. It would be a third-party library, so only as an option | Qt |
| N-66 | | Right-to-left writing and complex letters (Arabic, Indic) | Qt |

### For games and engines
| No. | ! | Task | From |
|---|---|---|---|
| N-67 | | Metal for macOS in our window layer. OpenGL, Direct3D 9, 11, 12 and Vulkan are ready: the graphics card draws the interface there. A new renderer is a folder in `src/system/graphics`, the windows stay as they are | ImGui |
| N-68 | | Connection to another engine: an example and a description of what the engine has to give (input, pictures, triangles). Without SDL, GLFW and other third-party libraries | ImGui |
| N-69 | | Animation: smooth appearing, hovering, colour change. The program gives the time | Qt |
| N-70 | | Transparency of a whole window, shadows, rounded pictures, gradients in the style | both |
| N-71 | | Touch: phone, tablet, Android; web through Emscripten | both |

### For the developer
| No. | ! | Task | From |
|---|---|---|---|
| N-72 | | A "what is inside" window: elements, their numbers and bounds, drawing commands, memory. Point with the mouse to see what it is | ImGui |
| N-73 | | Automatic interface tests: "press Save" by name, not by coordinates as now in `debug/live.py`. The numbers are ready | ImGui |
| N-74 | | An explanation instead of silence: a forgotten `nk_end`, two elements with the same number | ImGui |
| N-77 | | Crash window (bug trap): when a program crashes, a window explains it: what happened, where in the code (call stack), the version of the program and the system. Buttons "Copy", "Save report", "Restart", "Close". It has to work when the program itself is already broken, so it is a separate process drawn by the processor. Windows, Linux and macOS, our own implementation. The report is never sent by itself | own idea |
