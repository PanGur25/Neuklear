/*
 * neuklear_system_win32_owned.h - a window that belongs to another one.
 * neuklear_system_win32.h includes this file itself, it is not meant to be included
 * by programs.
 *
 * Windows keeps an owned window above its owner and hides it when the owner is
 * minimised. The owner is given to CreateWindowW().
 */

static struct nkp_family*
nkp_family(struct nk_system *p)
{
    return &p->family;
}

/* One of the windows of p has the keyboard. */
static int
nkp_has_focus(const struct nk_system *p)
{
    const HWND focus = GetFocus();
    return focus && !p->family.blocked &&
        (focus == p->window || nkp_find_child(p, focus) != 0);
}

/* The middle of the owner, but not outside of the monitor. */
static void
nkp_tie(struct nk_system *p, struct nk_system *owner)
{
    MONITORINFO monitor;
    RECT own, outer;
    int x, y;
    memset(&monitor, 0, sizeof(monitor));
    monitor.cbSize = sizeof(monitor);
    if (IsIconic(owner->window) || !GetWindowRect(p->window, &own) ||
        !GetWindowRect(owner->window, &outer) ||
        !GetMonitorInfoW(MonitorFromWindow(owner->window,
            MONITOR_DEFAULTTONEAREST), &monitor)) return;
    x = (outer.left + outer.right - (own.right - own.left)) / 2;
    y = (outer.top + outer.bottom - (own.bottom - own.top)) / 2;
    x = rfb_max(rfb_min(x, monitor.rcWork.right - (own.right - own.left)),
        monitor.rcWork.left);
    y = rfb_max(rfb_min(y, monitor.rcWork.bottom - (own.bottom - own.top)),
        monitor.rcWork.top);
    SetWindowPos(p->window, 0, x, y, 0, 0,
        SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOSIZE);
}

static void
nkp_untie(struct nk_system *p, struct nk_system *owner)
{
    (void)owner;
    SetWindowLongPtrW(p->window, GWLP_HWNDPARENT, 0);
}

static void
nkp_accept_input(struct nk_system *p, int accept)
{
    EnableWindow(p->window, accept);
}
