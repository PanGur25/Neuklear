/*
 * neuklear_system_win32_files.h - time, UTF-8, files and disks.
 * neuklear_system_win32.h includes this file itself, it is not meant to be
 * included by programs.
 */

NK_API double
nk_system_time(void)
{
    LARGE_INTEGER now, frequency;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&now);
    return (double)now.QuadPart / (double)frequency.QuadPart;
}

NK_API void
nk_system_sleep(double seconds)
{
    if (!(seconds > 0)) return;
    if (seconds > 86400.0) seconds = 86400.0;
    timeBeginPeriod(1); /* otherwise Sleep() counts in steps of 16 ms */
    Sleep((DWORD)(seconds * 1000.0));
    timeEndPeriod(1);
}

/* UTF-8 to UTF-16 with a zero at the end. Release with free(). */
static WCHAR*
nkp_wide(const char *text, int len)
{
    const int n = len ? MultiByteToWideChar(CP_UTF8, 0, text, len, 0, 0) : 0;
    WCHAR *wide = (WCHAR*)malloc(((size_t)n + 1) * sizeof(WCHAR));
    if (!wide) return 0;
    if (n) MultiByteToWideChar(CP_UTF8, 0, text, len, wide, n);
    wide[n] = 0;
    return wide;
}

/* The other way round. */
static char*
nkp_utf8(const WCHAR *wide)
{
    const int n = WideCharToMultiByte(CP_UTF8, 0, wide, -1, 0, 0, 0, 0);
    char *text = n > 0 ? (char*)malloc((size_t)n) : 0;
    if (text) WideCharToMultiByte(CP_UTF8, 0, wide, -1, text, n, 0, 0);
    return text;
}

static FILE*
nkp_open_file(const char *path, const char *mode)
{
    FILE *f = 0;
    WCHAR *wide_path = nkp_wide(path, (int)strlen(path));
    WCHAR *wide_mode = nkp_wide(mode, (int)strlen(mode));
    if (wide_path && wide_mode) {
#ifdef _MSC_VER
        if (_wfopen_s(&f, wide_path, wide_mode) != 0) f = 0;
#else
        f = _wfopen(wide_path, wide_mode);
#endif
    }
    free(wide_path);
    free(wide_mode);
    return f;
}

static char*
nkp_program_path(void)
{
    DWORD room = MAX_PATH;
    for (;;) { /* a path can be longer than MAX_PATH */
        WCHAR *wide = (WCHAR*)malloc(room * sizeof(WCHAR));
        const DWORD length = wide ? GetModuleFileNameW(0, wide, room) : 0;
        char *path = 0;
        if (length && length < room) path = nkp_utf8(wide);
        free(wide);
        if (!length || length < room || room > 32768) return path;
        room *= 2;
    }
}

static int
nkp_read_folder(const char *folder, struct nkp_names *names)
{
    const size_t length = strlen(folder);
    char *pattern = (char*)malloc(length + 3);
    WCHAR *wide;
    WIN32_FIND_DATAW found;
    HANDLE search;
    if (!pattern) return 0;
    memcpy(pattern, folder, length);
    memcpy(pattern + length, "/*", 3);
    wide = nkp_wide(pattern, (int)length + 2);
    free(pattern);
    if (!wide) return 0;
    search = FindFirstFileW(wide, &found);
    free(wide);
    if (search == INVALID_HANDLE_VALUE) return 0;
    do {
        char *name;
        if (!wcscmp(found.cFileName, L".") || !wcscmp(found.cFileName, L".."))
            continue;
        name = nkp_utf8(found.cFileName);
        if (name) nkp_add_name(names, name,
            (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
        free(name);
    } while (FindNextFileW(search, &found));
    FindClose(search);
    return 1;
}

NK_API char*
nk_system_list_drives(void)
{
    struct nkp_names drives;
    const DWORD present = GetLogicalDrives();
    /* no message of the system about an empty DVD drive */
    const UINT mode = SetErrorMode(SEM_FAILCRITICALERRORS);
    int i;
    memset(&drives, 0, sizeof(drives));
    for (i = 0; i < 26; ++i) {
        WCHAR root[4] = L"A:\\", label[MAX_PATH + 1] = L"";
        char path[4] = "A:/", *name, *shown;
        UINT type;
        if (!(present & (1u << i))) continue;
        root[0] = (WCHAR)(root[0] + i);
        path[0] = (char)(path[0] + i);
        type = GetDriveTypeW(root);
        /* a computer in the network might not answer for a long time */
        if (type == DRIVE_REMOTE || !GetVolumeInformationW(root, label,
            MAX_PATH + 1, 0, 0, 0, 0, 0) || !label[0])
            wcscpy(label, type == DRIVE_REMOTE ? L"Network" :
                type == DRIVE_CDROM ? L"DVD" :
                type == DRIVE_REMOVABLE ? L"Removable disk" : L"Local disk");
        name = nkp_utf8(label);
        shown = name ? (char*)malloc(strlen(name) + 6) : 0;
        if (shown) {
            sprintf(shown, "%s (%c:)", name, path[0]);
            nkp_append_name(&drives, path);
            nkp_append_name(&drives, shown);
        }
        free(shown);
        free(name);
    }
    SetErrorMode(mode);
    return nkp_take_names(&drives);
}

NK_API int
nk_system_file_info(const char *path, struct nk_system_file *info)
{
    WIN32_FILE_ATTRIBUTE_DATA found;
    SYSTEMTIME world, local;
    WCHAR *wide = path ? nkp_wide(path, (int)strlen(path)) : 0;
    int ok;
    memset(&found, 0, sizeof(found));
    ok = wide && GetFileAttributesExW(wide, GetFileExInfoStandard, &found);
    if (wide && !ok && !wcspbrk(wide, L"*?")) {
        /* a file in use, like the one for swapping: its folder knows it */
        WIN32_FIND_DATAW listed;
        const HANDLE search = FindFirstFileW(wide, &listed);
        ok = search != INVALID_HANDLE_VALUE;
        if (ok) {
            FindClose(search);
            found.dwFileAttributes = listed.dwFileAttributes;
            found.ftLastWriteTime = listed.ftLastWriteTime;
            found.nFileSizeHigh = listed.nFileSizeHigh;
            found.nFileSizeLow = listed.nFileSizeLow;
        }
    }
    free(wide);
    memset(info, 0, sizeof(*info));
    if (!ok) return 0;
    info->is_folder =
        (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    info->is_hidden = (found.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) != 0;
    if (!info->is_folder)
        info->size = found.nFileSizeHigh * 4294967296.0 + found.nFileSizeLow;
    if (FileTimeToSystemTime(&found.ftLastWriteTime, &world) &&
        SystemTimeToTzSpecificLocalTime(0, &world, &local)) {
        info->year = local.wYear;
        info->month = local.wMonth;
        info->day = local.wDay;
        info->hour = local.wHour;
        info->minute = local.wMinute;
    }
    return 1;
}

NK_API int
nk_system_make_folder(const char *path)
{
    WCHAR *wide = path ? nkp_wide(path, (int)strlen(path)) : 0;
    const int ok = wide && CreateDirectoryW(wide, 0);
    free(wide);
    return ok;
}
