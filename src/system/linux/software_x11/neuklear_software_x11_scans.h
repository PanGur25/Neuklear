/*
 * neuklear_software_x11_scans.h - keys by their place on the keyboard, a part of
 * neuklear_software_x11.h.
 */
#include "../../portable/neuklear_scan_codes.h"

/* The key codes of X are those of the evdev driver plus 8. */
static enum nk_scans
xl_scan(unsigned int code)
{
    switch (code < 8 ? 0 : code - 8) {
    case 96: return NK_SCAN_PAD_ENTER;
    case 97: return NK_SCAN_RIGHT_CTRL;
    case 98: return NK_SCAN_PAD_DIVIDE;
    case 100: return NK_SCAN_RIGHT_ALT;
    case 102: return NK_SCAN_HOME;
    case 103: return NK_SCAN_UP;
    case 104: return NK_SCAN_PAGE_UP;
    case 105: return NK_SCAN_LEFT;
    case 106: return NK_SCAN_RIGHT;
    case 107: return NK_SCAN_END;
    case 108: return NK_SCAN_DOWN;
    case 109: return NK_SCAN_PAGE_DOWN;
    case 110: return NK_SCAN_INSERT;
    case 111: return NK_SCAN_DELETE;
    case 125: return NK_SCAN_LEFT_SUPER;
    case 126: return NK_SCAN_RIGHT_SUPER;
    default: return nkp_scan_from_code(code < 8 ? 0 : code - 8);
    }
}
