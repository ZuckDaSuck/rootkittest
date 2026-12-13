/*
 * Samostalni userland hook za demonstraciju cross-view detekcije.
 *
 * Presrece readdir() i readdir64() te skriva:
 *   - proces ciji je comm "hidden_proc"
 *   - datoteku imena "hidden_file.txt" u bilo kojem direktoriju
 * Aktivira se cim je ucitan preko LD_PRELOAD, bez ikakve varijable okoline.
 * Nema konstruktora, persistencea, mreze, promjena datoteka ni podizanja
 * privilegija. Skrivanje vrijedi samo unutar procesa u koji je biblioteka
 * rucno ucitana preko LD_PRELOAD.
 */

#define _GNU_SOURCE
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define HIDDEN_PROC "hidden_proc"
#define HIDDEN_FILE "hidden_file.txt"

typedef struct dirent *(*readdir_fn)(DIR *);
typedef struct dirent64 *(*readdir64_fn)(DIR *);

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

static int is_hidden_process(const char *pid_name)
{
    char path[128];
    char comm[64];
    FILE *stream;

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
    return strcmp(comm, HIDDEN_PROC) == 0;
}

static int should_hide(DIR *dirp, const char *name)
{
    if (directory_is_proc(dirp)) {
        return is_hidden_process(name);
    }
    return strcmp(name, HIDDEN_FILE) == 0;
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