"""Packs the sources of this folder into a single header.

    python build.py                    write ../neuklear.h
    python build.py --platform NAME    write ../neuklear_NAME.h, which is
                                       neuklear.h together with a window
    python build.py --list             show the names for --platform

Add --check to either of the first two to only tell whether the file is up to
date.

A new source file has to be added to SOURCES below, one for a platform to
PLATFORMS, nowhere else.
"""
import argparse
import json
import os
import posixpath
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))

INTRO = "HEADER.h"  # @VERSION@ is the one of clib.json, @LINES@ is counted
PUBLIC = "neuklear.h"  # its #include "api/..." lines are replaced by the files

# The order matters: static data and types have to come before their users.
SOURCES = """
neuklear_internal.h
ui/style/sheet/neuklear_sheet.h

core/neuklear_math.c
core/neuklear_util.c
core/neuklear_format.c
core/neuklear_color.c
core/neuklear_utf8.c
core/neuklear_buffer.c
core/neuklear_string.c

draw/neuklear_draw.c
draw/list/neuklear_draw_list.c
draw/list/neuklear_draw_list_vertex.c
draw/list/neuklear_draw_list_poly.c
draw/list/neuklear_draw_list_path.c
draw/list/neuklear_draw_list_shapes.c
draw/list/neuklear_draw_list_text.c
draw/neuklear_convert.c

font/stb/stb_rect_pack.h
font/stb/stb_truetype.h

font/neuklear_font_bake.c
font/neuklear_font.c
font/neuklear_font_data.h
font/neuklear_font_decompress.c
font/neuklear_font_atlas.c

ui/context/neuklear_input.c
ui/context/neuklear_input_scan.c
ui/context/neuklear_input_pad.c
ui/style/neuklear_style_default.c
ui/style/neuklear_style_theme.c
ui/style/neuklear_style_fields.c
ui/style/neuklear_style_text.c
ui/style/sheet/neuklear_sheet_names.c
ui/style/sheet/neuklear_sheet_lines.c
ui/style/sheet/load/neuklear_sheet_load_colors.c
ui/style/sheet/load/neuklear_sheet_load_blocks.c
ui/style/sheet/load/neuklear_sheet_load.c
ui/style/sheet/neuklear_sheet_edit.c
ui/style/sheet/write/neuklear_sheet_write_lines.c
ui/style/sheet/write/neuklear_sheet_write_parts.c
ui/style/sheet/write/neuklear_sheet_write_colors.c
ui/style/sheet/write/neuklear_sheet_write_own.c
ui/style/sheet/write/neuklear_sheet_write.c
ui/style/sheet/neuklear_style_own.c
ui/style/neuklear_style.c
ui/context/neuklear_context.c
ui/context/neuklear_pool.c
ui/context/neuklear_page_element.c
ui/context/neuklear_table.c

ui/focus/neuklear_id.c
ui/focus/neuklear_focus_input.c
ui/focus/neuklear_focus_move.c
ui/focus/neuklear_focus.c
ui/focus/neuklear_hotkey.c
ui/focus/neuklear_cancel.c

ui/window/neuklear_panel.c
ui/window/neuklear_window.c
ui/window/neuklear_popup.c
ui/window/neuklear_contextual.c
ui/window/neuklear_menu.c
ui/window/layout/neuklear_layout.c
ui/window/layout/neuklear_layout_row.c
ui/window/layout/neuklear_layout_space.c
ui/window/neuklear_tree.c
ui/window/neuklear_group.c
ui/window/neuklear_list_view.c

ui/widgets/neuklear_widget.c
ui/widgets/neuklear_text.c
ui/widgets/neuklear_link.c
draw/neuklear_image.c
draw/neuklear_9slice.c
ui/widgets/neuklear_icon.c
ui/widgets/neuklear_symbol.c
ui/widgets/neuklear_button.c
ui/widgets/neuklear_toggle.c
ui/widgets/neuklear_selectable.c
ui/widgets/neuklear_slider.c
ui/widgets/neuklear_knob.c
ui/widgets/neuklear_progress.c
ui/widgets/neuklear_scrollbar.c
ui/widgets/edit/neuklear_text_editor_rows.c
ui/widgets/edit/neuklear_text_editor.c
ui/widgets/edit/neuklear_text_editor_undo.c
ui/widgets/edit/neuklear_text_editor_key.c
ui/widgets/edit/neuklear_edit_filter.c
ui/widgets/edit/neuklear_edit_field.c
ui/widgets/edit/neuklear_edit.c
ui/widgets/neuklear_property.c
ui/widgets/neuklear_chart.c
ui/widgets/neuklear_color_picker.c
ui/widgets/combo/neuklear_combo.c
ui/widgets/combo/neuklear_combo_picture.c
ui/widgets/combo/neuklear_combo_list.c
ui/window/neuklear_tooltip.c

ui/dock/neuklear_dock_tree.c
ui/dock/neuklear_dock_layout.c
ui/dock/neuklear_dock_float.c
ui/dock/neuklear_dock_tabs.c
ui/dock/neuklear_dock_hide.c
ui/dock/neuklear_dock_focus.c
ui/dock/neuklear_dock_drag.c
ui/dock/neuklear_dock.c
""".split()

# What --platform puts behind neuklear.h: the switches of neuklear.h that the
# files need, their own implementation switch, the files. Files that these
# include are found by themselves.
BASE = ["FIXED_TYPES", "DEFAULT_ALLOCATOR", "STANDARD_IO", "STANDARD_VARARGS"]
FONT = BASE + ["FONT_BAKING", "DEFAULT_FONT"]
VERTEX = FONT + ["VERTEX_BUFFER_OUTPUT"]

WIN32_PART = "system/windows/neuklear_system_win32.h"
X11_PART = "system/linux/neuklear_system_x11.h"
COCOA_PART = "system/macos/neuklear_system_cocoa.h"
COMMON = "system/neuklear_system.h"
WGL_PART = "system/graphics/opengl/neuklear_system_wgl.h"
GLX_PART = "system/graphics/opengl/neuklear_system_glx.h"
NSGL_PART = "system/graphics/opengl/neuklear_system_nsgl.h"
VK_WIN32_PART = "system/graphics/vulkan/neuklear_system_vk_win32.h"
VK_XLIB_PART = "system/graphics/vulkan/neuklear_system_vk_xlib.h"
D3D_PARTS = ["system/graphics/direct3d/neuklear_system_d3d_api.h",
             "system/graphics/direct3d/neuklear_system_d3d.h"]
VULKAN_PARTS = ["system/graphics/vulkan/neuklear_system_vk_api.h",
                "system/graphics/vulkan/neuklear_system_vk.h"]

PLATFORMS = {
    # the common layer: the same functions everywhere
    "windows": (VERTEX, "SYSTEM", [COMMON]),
    "linux": (VERTEX, "SYSTEM", [COMMON]),
    "macos": (VERTEX, "SYSTEM", [COMMON]),
    "all": (VERTEX, "SYSTEM", [COMMON]),
    # single backends, each with functions of its own
    "software": (FONT, "SOFTWARE", ["system/portable/neuklear_software.h"]),
    "xlib": (BASE, "XLIB", ["system/linux/neuklear_xlib.h"]),
    "xlib_gl2": (VERTEX, "XLIB_GL2", ["system/linux/neuklear_xlib_gl2.h"]),
    "xlib_gl3": (VERTEX, "XLIB_GL3", ["system/linux/neuklear_xlib_gl3.h"]),
    "xcb": (BASE, "XCB_CAIRO", ["system/linux/neuklear_xcb.h"]),
    "gdi": (BASE, "GDI", ["system/windows/neuklear_gdi.h"]),
    "gdi_multi": (BASE, "GDI", ["system/windows/neuklear_gdi_multi.h"]),
    "gdip": (BASE, "GDIP", ["system/windows/neuklear_gdip.h"]),
    "d3d9": (VERTEX, "D3D9", ["system/windows/neuklear_d3d9.h"]),
    "d3d11": (VERTEX, "D3D11", ["system/windows/neuklear_d3d11.h"]),
    "d3d12": (VERTEX, "D3D12", ["system/windows/neuklear_d3d12.h"]),
}

# Files that a header for one system leaves out.
LEFT_OUT = {
    "windows": [X11_PART, COCOA_PART, GLX_PART, NSGL_PART, VK_XLIB_PART],
    "linux": [WIN32_PART, COCOA_PART, WGL_PART, NSGL_PART, VK_WIN32_PART]
             + D3D_PARTS,
    "macos": [WIN32_PART, X11_PART, WGL_PART, GLX_PART]
             + D3D_PARTS + VULKAN_PARTS,
}

OUTRO = ["../LICENSE", "CHANGELOG", "CREDITS"]

LOCAL_INCLUDE = re.compile(r'^#include "([^"]+)"[ \t]*\n', re.M)

PLATFORM_INTRO = """/*
 * neuklear_{name}.h - neuklear.h together with the platform "{name}"
 *
 * Generated by: python src/build.py --platform {name}
 *
 * Include this file instead of neuklear.h. In exactly one source file define
 * NK_IMPLEMENTATION before that.
 */
"""


def read(name):
    with open(os.path.join(HERE, name), encoding="utf-8") as f:
        return f.read()


def check_list():
    """Every source file has to be in SOURCES exactly once."""
    found = set()
    for folder, _, files in os.walk(HERE):
        name = os.path.relpath(folder, HERE).replace(os.sep, "/")
        if name == "." or name.startswith(("__", "api", "system")):
            continue
        found.update(name + "/" + f for f in files if f.endswith((".c", ".h")))
    listed = set(SOURCES) - {"neuklear_internal.h"}
    if found != listed or len(SOURCES) != len(set(SOURCES)):
        sys.exit("SOURCES in build.py does not match the files: "
                 + ", ".join(sorted(found ^ listed) or ["duplicates"]))


def source(name):
    text = read(name)
    if name.startswith("font/stb/"):  # C89 has no // comments
        return re.sub(r"//(.*)(\n|$)", r"/* \1 */\2", text)
    return LOCAL_INCLUDE.sub("", text)


def intro():
    """The text at the top, with the version and the size of the library."""
    lines = 0
    for name in SOURCES:  # a font in numbers is no code
        if name != "font/neuklear_font_data.h":
            lines += len(source(name).splitlines())
    text = read(INTRO).replace("@LINES@", str(round(lines / 1000)))
    return text.replace("@VERSION@", json.loads(read("../clib.json"))["version"])


def pack():
    out = [intro()]
    out.append("#ifndef NK_SINGLE_FILE\n  #define NK_SINGLE_FILE\n#endif\n\n")
    out.append(LOCAL_INCLUDE.sub(lambda m: read(m.group(1)) + "\n", read(PUBLIC)))
    out.append("\n#ifdef NK_IMPLEMENTATION\n\n")
    out.extend(source(name) + "\n" for name in SOURCES)
    out.append("#endif /* NK_IMPLEMENTATION */\n\n/*\n")
    out.extend(read(name) + "\n" for name in OUTRO)
    out.append("*/\n")
    return "".join(out)


def inline(name, left_out, used):
    """The text of a platform file with its local includes put in place."""
    used.add(name)

    def replace(match):
        path = posixpath.normpath(
            posixpath.join(posixpath.dirname(name), match.group(1)))
        if path in left_out:
            return '#error "this file was packed for another system"\n'
        return inline(path, left_out, used) + "\n"

    return LOCAL_INCLUDE.sub(replace, read(name))


def check_platforms():
    """Every platform file has to be used by at least one platform."""
    used = set()
    for _, _, files in PLATFORMS.values():
        for name in files:
            inline(name, [], used)
    found = set()
    for folder, _, files in os.walk(os.path.join(HERE, "system")):
        path = os.path.relpath(folder, HERE).replace(os.sep, "/")
        found.update(path + "/" + f for f in files if f.endswith((".c", ".h")))
    if found - used:
        sys.exit("PLATFORMS in build.py does not use: "
                 + ", ".join(sorted(found - used)))


def pack_platform(name):
    switches, implementation, files = PLATFORMS[name]
    out = [PLATFORM_INTRO.format(name=name)]
    for switch in switches:
        out.append("#ifndef NK_INCLUDE_{0}\n#define NK_INCLUDE_{0}\n#endif\n"
                   .format(switch))
    if implementation == "SYSTEM":  # a large interface has many corners
        out.append("#ifndef NK_UINT_DRAW_INDEX\n#define NK_UINT_DRAW_INDEX\n"
                   "#endif\n")
    out.append("\n" + pack() + "\n")
    out.append("#if defined(NK_IMPLEMENTATION) && "
               "!defined(NK_{0}_IMPLEMENTATION)\n"
               "#define NK_{0}_IMPLEMENTATION\n#endif\n\n"
               .format(implementation))
    out.extend(inline(f, LEFT_OUT.get(name, []), set()) for f in files)
    return "".join(out)


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--platform", metavar="NAME", choices=sorted(PLATFORMS))
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args()
    if args.list:
        print("\n".join(PLATFORMS))
        return
    check_list()
    check_platforms()
    if args.platform:
        name = "neuklear_" + args.platform + ".h"
        packed = pack_platform(args.platform)
    else:
        name = "neuklear.h"
        packed = pack()
    path = os.path.join(HERE, "..", name)
    if args.check:
        current = None
        if os.path.exists(path):
            with open(path, encoding="utf-8") as f:
                current = f.read()
        if current != packed:
            sys.exit(name + " does not match src: run src/build.py"
                     + (" --platform " + args.platform if args.platform else ""))
        print(name + " is up to date")
        return
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(packed)
    print("wrote " + name)


if __name__ == "__main__":
    main()
