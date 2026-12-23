/*
 * neuklear_system_posix.h - time and files of neuklear_system.h for Linux
 * and macOS. Their parts include this file themselves, it is not meant to be
 * included by programs.
 */
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>

NK_API double
nk_system_time(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) return 0;
    return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}

NK_API void
nk_system_sleep(double seconds)
{
    struct timespec pause;
    if (!(seconds > 0)) return;
    if (seconds > 86400.0) seconds = 86400.0;
    pause.tv_sec = (time_t)seconds;
    pause.tv_nsec = (long)((seconds - (double)pause.tv_sec) * 1e9);
    nanosleep(&pause, 0);
}

static FILE*
nkp_open_file(const char *path, const char *mode)
{
    return fopen(path, mode);
}

static int
nkp_read_folder(const char *folder, struct nkp_names *names)
{
    const size_t length = strlen(folder);
    DIR *d = opendir(folder);
    struct dirent *entry;
    if (!d) return 0;
    while ((entry = readdir(d)) != 0) {
        struct stat info;
        const size_t room = length + strlen(entry->d_name) + 2;
        char *path;
        if (entry->d_name[0] == '.') continue; /* also the hidden ones */
        path = (char*)malloc(room);
        if (!path) continue;
        memcpy(path, folder, length);
        path[length] = '/';
        strcpy(path + length + 1, entry->d_name);
        if (stat(path, &info) == 0)
            nkp_add_name(names, entry->d_name, S_ISDIR(info.st_mode) != 0);
        free(path);
    }
    closedir(d);
    return 1;
}

/* Adds the folders of a folder in which the system mounts disks. */
static void
nkp_add_drives(struct nkp_names *drives, const char *folder)
{
    char *found = nk_system_list_folders(folder), *name;
    for (name = found; name && *name; name += strlen(name) + 1) {
        char *path = (char*)malloc(strlen(folder) + strlen(name) + 2);
        if (!path) break;
        sprintf(path, "%s%s/", folder, name);
        nkp_append_name(drives, path);
        nkp_append_name(drives, name);
        free(path);
    }
    nk_system_free(found);
}

NK_API char*
nk_system_list_drives(void)
{
    struct nkp_names drives;
    memset(&drives, 0, sizeof(drives));
    nkp_append_name(&drives, "/");
    nkp_append_name(&drives, "System (/)");
#ifdef __APPLE__
    nkp_add_drives(&drives, "/Volumes/");
#else
    {
        static const char *const places[] = {"/media/", "/run/media/"};
        const char *user = getenv("USER");
        int i;
        for (i = 0; user && *user && i < 2; ++i) {
            char *folder = (char*)malloc(strlen(places[i]) + strlen(user) + 2);
            if (!folder) break;
            sprintf(folder, "%s%s/", places[i], user);
            nkp_add_drives(&drives, folder);
            free(folder);
        }
        nkp_add_drives(&drives, "/mnt/");
    }
#endif
    return nkp_take_names(&drives);
}

NK_API int
nk_system_file_info(const char *path, struct nk_system_file *info)
{
    struct stat found;
    const struct tm *when;
    const char *name;
    memset(info, 0, sizeof(*info));
    if (!path || stat(path, &found) != 0) return 0;
    name = strrchr(path, '/');
    name = name ? name + 1 : path;
    info->is_folder = S_ISDIR(found.st_mode) != 0;
    info->is_hidden = *name == '.';
    if (!info->is_folder) info->size = (double)found.st_size;
    when = localtime(&found.st_mtime);
    if (when) {
        info->year = when->tm_year + 1900;
        info->month = when->tm_mon + 1;
        info->day = when->tm_mday;
        info->hour = when->tm_hour;
        info->minute = when->tm_min;
    }
    return 1;
}

NK_API int
nk_system_make_folder(const char *path)
{
    return path && mkdir(path, 0777) == 0;
}
