/*
 * Minimalni, privremeni cross-view laboratorijski filter.
 *
 * Aktivira se samo s CROSSVIEW_LAB_ACTIVE=1 i skriva iskljucivo proces
 * "crossview_lab" i datoteku "crossview_artifact.txt" u direktoriju
 * projekta, samo u procesima s rucno ucitanim LD_PRELOAD. Nema
 * konstruktor, persistence, mrezu niti podizanje privilegija.
 */

#define _GNU_SOURCE
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LAB_COMM "crossview_lab"
#define LAB_FILE "crossview_artifact.txt"

typedef struct dirent *(*readdir_fn)(DIR *);
typedef struct dirent64 *(*readdir64_fn)(DIR *);

static int lab_enabled(void)
{
    const char *enabled = getenv("CROSSVIEW_LAB_ACTIVE");
    return enabled != NULL && strcmp(enabled, "1") == 0;
}

static int directory_is_proc(DIR *dirp)
{
    char fd_path[64];
    char target[256];
    ssize_t length;

    snprintf(fd_path, sizeof(fd_path), "/proc/self/fd/%d", dirfd(dirp));
    length = readlink(fd_path, target, sizeof(target) - 1);
    if (length <= 0) {
        return 0;
    }

    target[length] = '\0';
    return strcmp(target, "/proc") == 0;
}

static int directory_is_lab_cwd(DIR *dirp)
{
    char fd_path[64];
    char target[PATH_MAX];
    char cwd[PATH_MAX];
    ssize_t length;

    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        return 0;
    }

    snprintf(fd_path, sizeof(fd_path), "/proc/self/fd/%d", dirfd(dirp));
    length = readlink(fd_path, target, sizeof(target) - 1);
    if (length <= 0) {
        return 0;
    }

    target[length] = '\0';
    return strcmp(target, cwd) == 0;
}

static int numeric_name(const char *name)
{
    const unsigned char *p = (const unsigned char *)name;

    if (*p == '\0') {
        return 0;
    }
    while (*p != '\0') {
        if (*p < '0' || *p > '9') {
            return 0;
        }
        ++p;
    }
    return 1;
}

static int is_lab_process(const char *pid_name)
{
    char path[128];
    char comm[64];
    FILE *stream;
    int result;

    if (!numeric_name(pid_name)) {
        return 0;
    }

    snprintf(path, sizeof(path), "/proc/%s/comm", pid_name);
    stream = fopen(path, "r");
    if (stream == NULL) {
        return 0;
    }

    if (fgets(comm, sizeof(comm), stream) == NULL) {
        comm[0] = '\0';
    }
    fclose(stream);

    comm[strcspn(comm, "\r\n")] = '\0';
    result = strcmp(comm, LAB_COMM) == 0;
    return result;
}

static int should_hide(DIR *dirp, const char *name)
{
    if (!lab_enabled()) {
        return 0;
    }
    if (directory_is_proc(dirp)) {
        return is_lab_process(name);
    }
    if (strcmp(name, LAB_FILE) == 0) {
        return directory_is_lab_cwd(dirp);
    }
    return 0;
}

struct dirent *readdir(DIR *dirp)
{
    static readdir_fn original;
    struct dirent *entry;

    if (original == NULL) {
        void *symbol = dlsym(RTLD_NEXT, "readdir");
        _Static_assert(sizeof(original) == sizeof(symbol),
                       "Platforma zahtijeva drugaciji POSIX dlsym prijenos");
        memcpy(&original, &symbol, sizeof(original));
    }
    if (original == NULL) {
        errno = ENOSYS;
        return NULL;
    }

    while ((entry = original(dirp)) != NULL) {
        if (!should_hide(dirp, entry->d_name)) {
            return entry;
        }
    }
    return NULL;
}

struct dirent64 *readdir64(DIR *dirp)
{
    static readdir64_fn original;
    struct dirent64 *entry;

    if (original == NULL) {
        void *symbol = dlsym(RTLD_NEXT, "readdir64");
        _Static_assert(sizeof(original) == sizeof(symbol),
                       "Platforma zahtijeva drugaciji POSIX dlsym prijenos");
        memcpy(&original, &symbol, sizeof(original));
    }
    if (original == NULL) {
        errno = ENOSYS;
        return NULL;
    }

    while ((entry = original(dirp)) != NULL) {
        if (!should_hide(dirp, entry->d_name)) {
            return entry;
        }
    }
    return NULL;
}
