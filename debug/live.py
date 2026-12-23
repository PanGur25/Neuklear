"""Clicks through a Neuklear program on Windows without the user's mouse.

The program runs on a desktop of its own that is never shown. Windows sends the
real mouse and keyboard only to the desktop on the screen, so nobody can disturb
the test, and the test does not disturb anybody. It runs from a temporary copy of
its folder: the saved layout and style of the user stay as they are.

    python debug/live.py PROGRAM.exe STEP...

    move:X,Y     go there in several steps, seen from the main window's inside
    down  up     left button
    click:X,Y    move, down, up
    wheel:N      turn the wheel by N notches
    wait:MS      wait
    shot:FILE    save all windows of the program as one PNG

    --keep NAME  do not leave out this file of saved state (dock_layout.txt or
                 style.txt), can be given several times
    --out DIR    copy the saved state there after the end

Prints the windows with every shot. The exit code is not 0 if the program could
not be started, ended too early or did not close by itself.
"""
import argparse
import ctypes
import os
import shutil
import struct
import sys
import tempfile
import time
import zlib
from ctypes import wintypes as w

STATE = ("dock_layout.txt", "style.txt")
DESKTOP_ALL = 0x01FF
LEFT_HELD = 1

user = ctypes.WinDLL("user32", use_last_error=True)
gdi = ctypes.WinDLL("gdi32", use_last_error=True)
kernel = ctypes.WinDLL("kernel32", use_last_error=True)


class StartupInfo(ctypes.Structure):
    _fields_ = [("cb", w.DWORD), ("reserved", w.LPWSTR), ("desktop", w.LPWSTR),
                ("title", w.LPWSTR), ("numbers", w.DWORD * 8),
                ("show", w.WORD), ("reserved2", w.WORD), ("bytes", w.LPVOID),
                ("handles", w.HANDLE * 3)]


class ProcessInfo(ctypes.Structure):
    _fields_ = [("process", w.HANDLE), ("thread", w.HANDLE),
                ("pid", w.DWORD), ("tid", w.DWORD)]


class BitmapInfo(ctypes.Structure):
    _fields_ = [("size", w.DWORD), ("width", w.LONG), ("height", w.LONG),
                ("planes", w.WORD), ("bits", w.WORD), ("rest", w.DWORD * 6)]


def declare(library, name, result, *arguments):
    function = getattr(library, name)
    function.restype = result
    function.argtypes = arguments


EnumProc = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
declare(user, "CreateDesktopW", w.HANDLE, w.LPCWSTR, w.LPVOID, w.LPVOID,
        w.DWORD, w.DWORD, w.LPVOID)
declare(user, "SetThreadDesktop", w.BOOL, w.HANDLE)
declare(user, "CloseDesktop", w.BOOL, w.HANDLE)
declare(user, "EnumDesktopWindows", w.BOOL, w.HANDLE, EnumProc, w.LPARAM)
declare(user, "GetWindowThreadProcessId", w.DWORD, w.HWND, ctypes.POINTER(w.DWORD))
declare(user, "IsWindowVisible", w.BOOL, w.HWND)
declare(user, "GetClassNameW", ctypes.c_int, w.HWND, w.LPWSTR, ctypes.c_int)
declare(user, "GetWindow", w.HWND, w.HWND, w.UINT)
declare(user, "GetWindowRect", w.BOOL, w.HWND, ctypes.POINTER(w.RECT))
declare(user, "ClientToScreen", w.BOOL, w.HWND, ctypes.POINTER(w.POINT))
declare(user, "ScreenToClient", w.BOOL, w.HWND, ctypes.POINTER(w.POINT))
declare(user, "PostMessageW", w.BOOL, w.HWND, w.UINT, w.WPARAM, w.LPARAM)
declare(user, "PrintWindow", w.BOOL, w.HWND, w.HDC, w.UINT)
declare(user, "GetDC", w.HDC, w.HWND)
declare(user, "ReleaseDC", ctypes.c_int, w.HWND, w.HDC)
declare(gdi, "CreateCompatibleDC", w.HDC, w.HDC)
declare(gdi, "CreateDIBSection", w.HBITMAP, w.HDC, w.LPVOID, w.UINT,
        ctypes.POINTER(w.LPVOID), w.HANDLE, w.DWORD)
declare(gdi, "SelectObject", w.HGDIOBJ, w.HDC, w.HGDIOBJ)
declare(gdi, "DeleteObject", w.BOOL, w.HGDIOBJ)
declare(gdi, "DeleteDC", w.BOOL, w.HDC)
declare(kernel, "CreateProcessW", w.BOOL, w.LPCWSTR, w.LPWSTR, w.LPVOID,
        w.LPVOID, w.BOOL, w.DWORD, w.LPVOID, w.LPCWSTR,
        ctypes.POINTER(StartupInfo), ctypes.POINTER(ProcessInfo))
declare(kernel, "WaitForSingleObject", w.DWORD, w.HANDLE, w.DWORD)
declare(kernel, "TerminateProcess", w.BOOL, w.HANDLE, w.UINT)
declare(kernel, "CloseHandle", w.BOOL, w.HANDLE)


def write_png(path, width, height, rows):
    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data +
                struct.pack(">I", zlib.crc32(kind + data)))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" +
                chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) +
                chunk(b"IDAT", zlib.compress(b"".join(b"\0" + r for r in rows))) +
                chunk(b"IEND", b""))


def window_pixels(window, width, height):
    """The picture of one window, rows of red, green, blue."""
    info = BitmapInfo(40, width, -height, 1, 32)
    memory = w.LPVOID()
    screen = user.GetDC(None)
    dc = gdi.CreateCompatibleDC(screen)
    bitmap = gdi.CreateDIBSection(dc, ctypes.byref(info), 0, ctypes.byref(memory), None, 0)
    before = gdi.SelectObject(dc, bitmap)
    user.PrintWindow(window, dc, 0)
    data = ctypes.string_at(memory, width * height * 4)
    gdi.SelectObject(dc, before)
    gdi.DeleteObject(bitmap)
    gdi.DeleteDC(dc)
    user.ReleaseDC(None, screen)
    rgb = bytearray(width * height * 3)
    rgb[0::3], rgb[1::3], rgb[2::3] = data[2::4], data[1::4], data[0::4]
    return rgb


class Program:
    def __init__(self, path):
        self.name = "neuklear_live_%d" % os.getpid()
        self.desktop = user.CreateDesktopW(self.name, None, None, 0, DESKTOP_ALL, None)
        if not self.desktop or not user.SetThreadDesktop(self.desktop):
            raise ctypes.WinError(ctypes.get_last_error())
        start = StartupInfo(desktop=self.name)
        start.cb = ctypes.sizeof(start)
        self.info = ProcessInfo()
        if not kernel.CreateProcessW(path, None, None, None, False, 0, None,
                                     os.path.dirname(path), ctypes.byref(start),
                                     ctypes.byref(self.info)):
            raise ctypes.WinError(ctypes.get_last_error())
        self.x = self.y = 0  # on the screen
        self.held = None  # gets everything while the button is down
        self.main = None
        end = time.time() + 10
        while not self.main and time.time() < end and self.runs():
            time.sleep(0.05)
            self.main = next((x for x in self.windows() if not user.GetWindow(x, 4)), None)
        if not self.main:
            self.kill()
            raise SystemExit("the program has shown no window")
        time.sleep(0.5)

    def runs(self):
        return kernel.WaitForSingleObject(self.info.process, 0) != 0

    def kill(self):
        kernel.TerminateProcess(self.info.process, 1)
        kernel.WaitForSingleObject(self.info.process, 5000)

    def windows(self):
        """Visible windows of the program, the top one first. The system puts
        small ones of its own into every process, they do not count."""
        found = []

        def look(window, _):
            pid = w.DWORD()
            user.GetWindowThreadProcessId(window, ctypes.byref(pid))
            name = ctypes.create_unicode_buffer(64)
            user.GetClassNameW(window, name, 64)
            if (pid.value == self.info.pid and user.IsWindowVisible(window) and
                    "neuklear" in name.value.lower()):
                found.append(window)
            return True
        user.EnumDesktopWindows(self.desktop, EnumProc(look), 0)
        return found

    @staticmethod
    def bounds(window):
        r = w.RECT()
        user.GetWindowRect(window, ctypes.byref(r))
        return r.left, r.top, r.right, r.bottom

    def target(self):
        if self.held:
            return self.held
        for window in self.windows():
            x0, y0, x1, y1 = self.bounds(window)
            if x0 <= self.x < x1 and y0 <= self.y < y1:
                return window
        return self.main

    def post(self, message, keys=0):
        at = w.POINT(self.x, self.y)
        window = self.target()
        if message != 0x20A:  # the wheel comes with places on the screen
            user.ScreenToClient(window, ctypes.byref(at))
        user.PostMessageW(window, message, keys,
                          (at.y & 0xFFFF) << 16 | (at.x & 0xFFFF))
        time.sleep(0.05)  # a few frames
        return window

    def move(self, x, y):
        to = w.POINT(x, y)
        user.ClientToScreen(self.main, ctypes.byref(to))
        x0, y0 = self.x, self.y
        for i in range(1, 9):
            self.x = x0 + (to.x - x0) * i // 8
            self.y = y0 + (to.y - y0) * i // 8
            self.post(0x200, LEFT_HELD if self.held else 0)

    def down(self):
        self.post(0x201, LEFT_HELD)
        self.held = self.main  # the program captures the mouse with this one

    def up(self):
        self.post(0x202)
        self.held = None

    def wheel(self, notches):
        self.post(0x20A, (notches * 120 & 0xFFFF) << 16)

    def shot(self, path):
        time.sleep(0.1)
        windows = self.windows()
        places = [self.bounds(x) for x in windows]
        left, top = min(p[0] for p in places), min(p[1] for p in places)
        width = max(p[2] for p in places) - left
        height = max(p[3] for p in places) - top
        rows = [bytearray(width * 3) for _ in range(height)]
        for window, (x0, y0, x1, y1) in reversed(list(zip(windows, places))):
            size = (x1 - x0) * 3
            pixels = window_pixels(window, x1 - x0, y1 - y0)
            for y in range(y1 - y0):
                at = (x0 - left) * 3
                rows[y0 - top + y][at:at + size] = pixels[y * size:(y + 1) * size]
        write_png(path, width, height, rows)
        print(path, " ".join("%dx%d%+d%+d" % (p[2] - p[0], p[3] - p[1], p[0] - left,
                                             p[1] - top) for p in places))

    def close(self):
        user.PostMessageW(self.main, 0x10, 0, 0)
        if kernel.WaitForSingleObject(self.info.process, 5000) == 0:
            return True
        self.kill()
        return False


def run_step(program, step):
    name, _, value = step.partition(":")
    if name == "move":
        program.move(*map(int, value.split(",")))
    elif name == "click":
        program.move(*map(int, value.split(",")))
        program.down()
        program.up()
    elif name == "down":
        program.down()
    elif name == "up":
        program.up()
    elif name == "wheel":
        program.wheel(int(value))
    elif name == "wait":
        time.sleep(int(value) / 1000)
    elif name == "shot":
        program.shot(value)
    else:
        raise SystemExit("unknown step: " + step)


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("program")
    parser.add_argument("steps", nargs="*")
    parser.add_argument("--keep", action="append", default=[], choices=STATE)
    parser.add_argument("--out")
    options = parser.parse_args()
    source = os.path.abspath(options.program)
    leave_out = [name for name in STATE if name not in options.keep]
    with tempfile.TemporaryDirectory(prefix="neuklear_live_",
                                     ignore_cleanup_errors=True) as folder:
        copy = os.path.join(folder, "run")
        shutil.copytree(os.path.dirname(source), copy,
                        ignore=shutil.ignore_patterns("*.obj", *leave_out))
        program = Program(os.path.join(copy, os.path.basename(source)))
        closed = False
        try:
            for step in options.steps:
                if not program.runs():
                    raise SystemExit("the program ended before: " + step)
                run_step(program, step)
        finally:
            closed = program.close()
        if options.out:
            os.makedirs(options.out, exist_ok=True)
            for name in STATE:
                if os.path.exists(os.path.join(copy, name)):
                    shutil.copy(os.path.join(copy, name), options.out)
    if not closed:
        raise SystemExit("the program did not close by itself")


if __name__ == "__main__":
    main()
