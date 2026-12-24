/*
 * neuklear_system_win32_pump.h - frames go on while Windows keeps the program.
 * neuklear_system_win32.h includes this file itself.
 *
 * While a border or the title is dragged and while the window menu is open,
 * DefWindowProcW() runs a loop of its own and does not return. The program would
 * draw nothing until the mouse button is up. So all messages are delivered on a
 * stack of their own, a fiber. As long as Windows is in its loop, each new size
 * and a timer switch back to the program, which draws a frame, and
 * nk_system_begin_frame() returns into the loop of Windows.
 */
#ifdef _MSC_VER
#define NKP_THREAD __declspec(thread)
#else
#define NKP_THREAD __thread
#endif
#define NKP_PUMP_TIMER 0x4E4B
#define NKP_PUMP_STEP 10 /* milliseconds, Windows has no shorter timer */

/* Messages belong to a thread: its windows share one of these. */
struct nkp_pump {
    void *fiber;             /* here the messages are delivered */
    void *program;           /* here the program runs */
    int converted;           /* the thread was no fiber before */
    int users;               /* windows that have it open */
    struct nk_system *system;/* the one that asks for messages now */
    int depth;               /* calls that might have a loop inside */
    HWND window;             /* the one that Windows has its loop for */
};
static NKP_THREAD struct nkp_pump nkp_pump;

static void
nkp_deliver_messages(void)
{
    MSG message;
    /* Neuklear accepts only NK_INPUT_MAX bytes of text per frame. The rest
     * stays in the queue for the next one. The system can be another one after
     * each message, for frames may have passed in between. */
    while (nkp_pump.system->gui->ctx.input.keyboard.text_len + NK_UTF_SIZE <
        NK_INPUT_MAX && PeekMessageW(&message, 0, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            nkp_pump.system->closing = 1;
            break;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

static VOID CALLBACK
nkp_pump_run(void *unused)
{
    (void)unused;
    for (;;) {
        nkp_deliver_messages();
        SwitchToFiber(nkp_pump.program);
    }
}

/* Without a fiber everything works too, only with no frames meanwhile. */
static void
nkp_pump_open(struct nk_system *p)
{
    if (p->uses_pump) return;
    p->uses_pump = 1;
    if (nkp_pump.users++) return;
    if (!IsThreadAFiber())
        nkp_pump.converted =
            ConvertThreadToFiberEx(0, FIBER_FLAG_FLOAT_SWITCH) != 0;
    if (IsThreadAFiber())
        nkp_pump.fiber = CreateFiberEx(0, 0, FIBER_FLAG_FLOAT_SWITCH,
            nkp_pump_run, 0);
}

/* Delivers what has come. Returns also when Windows is still in a loop. */
static void
nkp_pump_messages(struct nk_system *p)
{
    nkp_pump_open(p);
    nkp_pump.system = p;
    if (nkp_pump.fiber) {
        nkp_pump.program = GetCurrentFiber();
        SwitchToFiber(nkp_pump.fiber);
    } else {
        nkp_deliver_messages();
    }
}

/* Lets the program draw a frame if Windows is in its loop. */
static void
nkp_pump_yield(void)
{
    /* a message that the program itself has caused is not from the loop */
    if (nkp_pump.depth && nkp_pump.fiber &&
        GetCurrentFiber() == nkp_pump.fiber)
        SwitchToFiber(nkp_pump.program);
}

/* DefWindowProcW() for messages that Windows might begin its loop with. */
static LRESULT
nkp_pump_long_call(HWND window, UINT message, WPARAM w, LPARAM l)
{
    LRESULT result;
    if (!nkp_pump.fiber || GetCurrentFiber() != nkp_pump.fiber)
        return DefWindowProcW(window, message, w, l);
    if (!nkp_pump.depth++) {
        nkp_pump.window = window;
        SetTimer(window, NKP_PUMP_TIMER, NKP_PUMP_STEP, 0);
    }
    result = DefWindowProcW(window, message, w, l);
    if (!--nkp_pump.depth) {
        KillTimer(window, NKP_PUMP_TIMER);
        nkp_pump.window = 0;
    }
    return result;
}

/* Call it while the window still exists. */
static void
nkp_pump_close(struct nk_system *p)
{
    int i;
    if (!p->uses_pump) return;
    /* first out of the loop of Windows, it needs the window */
    for (i = 0; i < 100 && nkp_pump.depth && nkp_pump.window == p->window; ++i) {
        SendMessageW(p->window, WM_CANCELMODE, 0, 0); /* a drag */
        EndMenu();
        nkp_pump_messages(p);
    }
    p->uses_pump = 0;
    /* it returns into this stack; better to lose the memory than to crash */
    if (nkp_pump.depth && nkp_pump.window == p->window) return;
    if (--nkp_pump.users) return;
    if (nkp_pump.fiber) DeleteFiber(nkp_pump.fiber);
    if (nkp_pump.converted) ConvertFiberToThread();
    memset(&nkp_pump, 0, sizeof(nkp_pump));
}
