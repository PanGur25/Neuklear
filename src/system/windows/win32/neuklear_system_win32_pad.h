/*
 * neuklear_system_win32_pad.h - the gamepad, a part of neuklear_system_win32.h.
 *
 * XInput is a part of Windows, but loaded only if it is there. It knows the
 * gamepads of the Xbox and those that pretend to be one.
 */
#include "../../portable/neuklear_system_pad.h"

/* The same as XINPUT_STATE, whose header not every compiler has. */
struct nkp_xinput_state {
    DWORD packet;
    WORD buttons;
    BYTE left_trigger, right_trigger;
    SHORT left_x, left_y, right_x, right_y;
};
typedef DWORD (WINAPI *nkp_xinput_get)(DWORD, struct nkp_xinput_state*);

struct nkp_pad {
    HMODULE library;
    nkp_xinput_get get;
    int loaded, connected;
    DWORD number;
    double next_search;
};

static void
nkp_pad_load(struct nkp_pad *pad)
{
    static const WCHAR *const names[] = {L"xinput1_4.dll", L"xinput9_1_0.dll"};
    size_t i;
    pad->loaded = 1;
    for (i = 0; i < 2 && !pad->library; ++i) /* only from the system folder */
        pad->library = LoadLibraryExW(names[i], 0, 0x800);
    if (!pad->library) return;
    { /* a function pointer is copied, not cast: C has no such cast */
    const FARPROC found = GetProcAddress(pad->library, "XInputGetState");
    memcpy(&pad->get, &found, sizeof(pad->get)); }
}

/* Asking for a gamepad that is not there takes long, so it is done rarely. */
static int
nkp_pad_get(struct nkp_pad *pad, struct nkp_xinput_state *state)
{
    const double now = nk_system_time();
    if (pad->connected) {
        if (pad->get(pad->number, state) == ERROR_SUCCESS) return 1;
        pad->connected = 0;
    }
    if (now < pad->next_search) return 0;
    pad->next_search = now + NKP_PAD_SEARCH;
    for (pad->number = 0; pad->number < 4; ++pad->number)
        if (pad->get(pad->number, state) == ERROR_SUCCESS)
            return pad->connected = 1;
    return 0;
}

static void
nkp_pad_read(struct nkp_pad *pad, struct nk_context *ctx, int is_active)
{
    static const struct { WORD bit; unsigned char key; } buttons[] = {
        {0x0001, NK_PAD_UP}, {0x0002, NK_PAD_DOWN}, {0x0004, NK_PAD_LEFT},
        {0x0008, NK_PAD_RIGHT}, {0x0010, NK_PAD_START}, {0x0020, NK_PAD_BACK},
        {0x0040, NK_PAD_LEFT_STICK}, {0x0080, NK_PAD_RIGHT_STICK},
        {0x0100, NK_PAD_LEFT_SHOULDER}, {0x0200, NK_PAD_RIGHT_SHOULDER},
        {0x1000, NK_PAD_SOUTH}, {0x2000, NK_PAD_EAST}, {0x4000, NK_PAD_WEST},
        {0x8000, NK_PAD_NORTH}
    };
    struct nkp_xinput_state s;
    size_t i;
    if (!pad->loaded) nkp_pad_load(pad);
    if (!pad->get) return;
    if (!is_active || !nkp_pad_get(pad, &s)) {
        nkp_pad_release(ctx);
        return;
    }
    for (i = 0; i < sizeof(buttons) / sizeof(buttons[0]); ++i)
        nk_input_pad(ctx, (enum nk_pads)buttons[i].key,
            (s.buttons & buttons[i].bit) != 0);
    nk_input_pad(ctx, NK_PAD_LEFT_TRIGGER, s.left_trigger > 64);
    nk_input_pad(ctx, NK_PAD_RIGHT_TRIGGER, s.right_trigger > 64);
    nkp_pad_stick(ctx, 0, s.left_x / 32767.0f, s.left_y / -32767.0f);
    nkp_pad_stick(ctx, 1, s.right_x / 32767.0f, s.right_y / -32767.0f);
}

static void
nkp_pad_close(struct nkp_pad *pad)
{
    if (pad->library) FreeLibrary(pad->library);
    memset(pad, 0, sizeof(*pad));
}
