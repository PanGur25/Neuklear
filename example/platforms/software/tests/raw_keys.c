/*
 * Presses keys by key code through the XTEST extension. Unlike xdotool it
 * leaves the active keyboard layout alone.
 * raw_keys d50 k42 u50    down, down and up, up
 *
 * Dedicated to the public domain (Unlicense, https://unlicense.org).
 * Where that is not recognised, the MIT-0 licence applies instead.
 */
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
int main(int argc, char **argv)
{
    Display *d = XOpenDisplay(0);
    int i;
    if (!d) return 1;
    for (i = 1; i < argc; ++i) {
        const unsigned code = (unsigned)atoi(argv[i] + 1);
        if (argv[i][0] != 'u') XTestFakeKeyEvent(d, code, True, 40);
        if (argv[i][0] != 'd') XTestFakeKeyEvent(d, code, False, 40);
    }
    XCloseDisplay(d);
    return 0;
}
