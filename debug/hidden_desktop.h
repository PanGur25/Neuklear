/*
 * hidden_desktop.h - for tests that open windows on Windows: the program starts
 * itself once more on a desktop that is never shown, where neither the test
 * disturbs the user nor the mouse and keyboard of the user the test.
 *
 *     if (!is_hidden()) return run_hidden();
 *
 * The pointer itself exists only once. Never send WM_SYSCOMMAND with SC_SIZE or
 * SC_MOVE: Windows then moves the real pointer and locks it in, from here too.
 */
static int
is_hidden(void)
{
    char value[2];
    return GetEnvironmentVariableA("NEUKLEAR_TEST_HIDDEN", value,
        sizeof(value)) != 0;
}

static int
run_hidden(void)
{
    char desktop[] = "neuklear_test";
    STARTUPINFOA start;
    PROCESS_INFORMATION process;
    DWORD code = 1;
    HDESK hidden = CreateDesktopA(desktop, 0, 0, 0, GENERIC_ALL, 0);
    memset(&start, 0, sizeof(start));
    start.cb = sizeof(start);
    start.lpDesktop = desktop;
    SetEnvironmentVariableA("NEUKLEAR_TEST_HIDDEN", "1");
    if (hidden && CreateProcessA(0, GetCommandLineA(), 0, 0, TRUE, 0, 0, 0,
        &start, &process)) {
        WaitForSingleObject(process.hProcess, INFINITE);
        GetExitCodeProcess(process.hProcess, &code);
    } else {
        printf("no hidden desktop\n");
    }
    return (int)code;
}
