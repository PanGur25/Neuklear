/*
 * neuklear_system_linux_pad.h - the gamepad. neuklear_system_x11.h includes this file
 * itself, it is not meant to be included by programs.
 *
 * Read from /dev/input/event*, which the desktop opens for the user who sits at the
 * computer. Other systems with X11 have no gamepad here.
 */
#include "../../portable/neuklear_system_pad.h"

#ifdef __linux__
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

struct nkp_pad {
    int is_open, file;
    int swapped; /* the driver calls the left button "north" */
    double next_search;
    struct { int min, max, value; } axes[ABS_HAT0Y + 1];
    int buttons[NK_PAD_MAX];
};

static int
nkp_pad_has(const unsigned char *bits, unsigned int bit)
{
    return (bits[bit / 8] >> (bit % 8)) & 1;
}

static int
nkp_pad_open_file(struct nkp_pad *pad, const char *path)
{
    unsigned char keys[KEY_MAX / 8 + 1];
    char name[80];
    int i;
    const int file = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (file < 0) return 0;
    memset(keys, 0, sizeof(keys));
    if (ioctl(file, EVIOCGBIT(EV_KEY, sizeof(keys)), keys) < 0 ||
        !nkp_pad_has(keys, BTN_GAMEPAD)) {
        close(file);
        return 0;
    }
    memset(pad, 0, sizeof(*pad));
    for (i = 0; i <= ABS_HAT0Y; ++i) {
        struct input_absinfo info;
        if (ioctl(file, EVIOCGABS(i), &info) < 0) continue;
        pad->axes[i].min = info.minimum;
        pad->axes[i].max = info.maximum;
        pad->axes[i].value = info.value;
    }
    memset(name, 0, sizeof(name));
    if (ioctl(file, EVIOCGNAME(sizeof(name) - 1), name) >= 0)
        pad->swapped = strstr(name, "X-Box") || strstr(name, "Xbox");
    pad->file = file;
    return pad->is_open = 1;
}

static void
nkp_pad_search(struct nkp_pad *pad)
{
    const double now = nk_system_time();
    const struct dirent *entry;
    DIR *folder;
    if (now < pad->next_search) return;
    pad->next_search = now + NKP_PAD_SEARCH;
    folder = opendir("/dev/input");
    while (folder && !pad->is_open && (entry = readdir(folder)) != 0) {
        char path[300];
        if (strncmp(entry->d_name, "event", 5)) continue;
        sprintf(path, "/dev/input/%.255s", entry->d_name);
        nkp_pad_open_file(pad, path);
    }
    if (folder) closedir(folder);
}

static void
nkp_pad_close(struct nkp_pad *pad)
{
    if (pad->is_open) close(pad->file);
    memset(pad, 0, sizeof(*pad));
}

static enum nk_pads
nkp_pad_button(const struct nkp_pad *pad, unsigned int code)
{
    switch (code) {
    case BTN_SOUTH: return NK_PAD_SOUTH;
    case BTN_EAST: return NK_PAD_EAST;
    case BTN_NORTH: return pad->swapped ? NK_PAD_WEST : NK_PAD_NORTH;
    case BTN_WEST: return pad->swapped ? NK_PAD_NORTH : NK_PAD_WEST;
    case BTN_TL: return NK_PAD_LEFT_SHOULDER;
    case BTN_TR: return NK_PAD_RIGHT_SHOULDER;
    case BTN_TL2: return NK_PAD_LEFT_TRIGGER;
    case BTN_TR2: return NK_PAD_RIGHT_TRIGGER;
    case BTN_SELECT: return NK_PAD_BACK;
    case BTN_START: return NK_PAD_START;
    case BTN_THUMBL: return NK_PAD_LEFT_STICK;
    case BTN_THUMBR: return NK_PAD_RIGHT_STICK;
    case BTN_DPAD_UP: return NK_PAD_UP;
    case BTN_DPAD_DOWN: return NK_PAD_DOWN;
    case BTN_DPAD_LEFT: return NK_PAD_LEFT;
    case BTN_DPAD_RIGHT: return NK_PAD_RIGHT;
    default: return NK_PAD_NONE;
    }
}

/* From 0 to 1, or -1 if the gamepad has no such axis. */
static float
nkp_pad_axis(const struct nkp_pad *pad, int axis)
{
    const int min = pad->axes[axis].min, max = pad->axes[axis].max;
    if (max <= min) return -1;
    return (float)(pad->axes[axis].value - min) / (float)(max - min);
}

static float
nkp_pad_centered(const struct nkp_pad *pad, int axis)
{
    const float value = nkp_pad_axis(pad, axis);
    return value < 0 ? 0 : value * 2 - 1;
}

/* The cross and the triggers are buttons or axes, as the maker likes. */
static void
nkp_pad_send(const struct nkp_pad *pad, struct nk_context *ctx)
{
    int down[NK_PAD_MAX], i;
    memcpy(down, pad->buttons, sizeof(down));
    down[NK_PAD_LEFT] |= pad->axes[ABS_HAT0X].value < 0;
    down[NK_PAD_RIGHT] |= pad->axes[ABS_HAT0X].value > 0;
    down[NK_PAD_UP] |= pad->axes[ABS_HAT0Y].value < 0;
    down[NK_PAD_DOWN] |= pad->axes[ABS_HAT0Y].value > 0;
    down[NK_PAD_LEFT_TRIGGER] |= nkp_pad_axis(pad, ABS_Z) > 0.25f;
    down[NK_PAD_RIGHT_TRIGGER] |= nkp_pad_axis(pad, ABS_RZ) > 0.25f;
    for (i = 1; i < NK_PAD_MAX; ++i) nk_input_pad(ctx, (enum nk_pads)i, down[i]);
    nkp_pad_stick(ctx, 0, nkp_pad_centered(pad, ABS_X), nkp_pad_centered(pad, ABS_Y));
    nkp_pad_stick(ctx, 1, nkp_pad_centered(pad, ABS_RX), nkp_pad_centered(pad, ABS_RY));
}

static void
nkp_pad_read(struct nkp_pad *pad, struct nk_context *ctx, int is_active)
{
    struct input_event event;
    ssize_t size;
    if (!pad->is_open) nkp_pad_search(pad);
    if (!pad->is_open) return;
    while ((size = read(pad->file, &event, sizeof(event))) == (ssize_t)sizeof(event)) {
        if (event.type == EV_KEY)
            pad->buttons[nkp_pad_button(pad, event.code)] = event.value != 0;
        else if (event.type == EV_ABS && event.code <= ABS_HAT0Y)
            pad->axes[event.code].value = event.value;
        else continue;
        /* one by one, so that a short press is not lost */
        if (is_active) nkp_pad_send(pad, ctx);
    }
    if (size < 0 && errno != EAGAIN && errno != EINTR) { /* pulled out */
        nkp_pad_close(pad);
        nkp_pad_release(ctx);
    } else if (is_active) nkp_pad_send(pad, ctx);
    else nkp_pad_release(ctx);
}
#else
struct nkp_pad { int unused; };
static void
nkp_pad_read(struct nkp_pad *pad, struct nk_context *ctx, int is_active)
{
    (void)pad; (void)ctx; (void)is_active;
    (void)nkp_pad_release; (void)nkp_pad_stick;
}
static void nkp_pad_close(struct nkp_pad *pad) { (void)pad; }
#endif
