/*
 * Upravljacki program za ogranicene cross-view laboratorijske testove.
 * Pokrece nevini pause() proces ili privremenu datoteku, provjerava
 * filtrirani prikaz i uklanja laboratorijske objekte nakon testa.
 */

#define _GNU_SOURCE
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define LAB_COMM "crossview_lab"
#define LAB_FILE "crossview_artifact.txt"
#define LAB_CONTENT "Bezopasan laboratorijski marker.\n"

static char library_path[PATH_MAX];

static int start_target(pid_t *target_pid)
{
    int ready_pipe[2];
    pid_t parent_pid = getpid();
    pid_t pid;
    char ready;
    ssize_t count;

    if (pipe(ready_pipe) != 0) {
        perror("pipe");
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        close(ready_pipe[0]);
        close(ready_pipe[1]);
        return 1;
    }

    if (pid == 0) {
        close(ready_pipe[0]);
        unsetenv("LD_PRELOAD");
        unsetenv("CROSSVIEW_LAB_ACTIVE");

        if (prctl(PR_SET_PDEATHSIG, SIGTERM) != 0 ||
            prctl(PR_SET_NAME, LAB_COMM) != 0) {
            perror("prctl");
            _exit(1);
        }
        if (getppid() != parent_pid) {
            _exit(1);
        }

        ready = 1;
        if (write(ready_pipe[1], &ready, 1) != 1) {
            _exit(1);
        }
        close(ready_pipe[1]);

        for (;;) {
            pause();
        }
    }

    close(ready_pipe[1]);
    do {
        count = read(ready_pipe[0], &ready, 1);
    } while (count < 0 && errno == EINTR);
    close(ready_pipe[0]);

    if (count != 1) {
        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        fprintf(stderr, "Laboratorijski proces nije se pravilno pokrenuo.\n");
        return 1;
    }

    *target_pid = pid;
    return 0;
}

static pid_t start_detector(int ps_mode, int output_fd)
{
    static const char *unhide_candidates[] = {
        "/usr/sbin/unhide", "/usr/bin/unhide", NULL
    };
    const char *configured_unhide;
    size_t i;
    pid_t pid = fork();

    if (pid != 0) {
        return pid;
    }

    if (output_fd >= 0) {
        if (dup2(output_fd, STDOUT_FILENO) < 0 ||
            dup2(output_fd, STDERR_FILENO) < 0) {
            perror("dup2");
            _exit(1);
        }
        close(output_fd);
    }

    if (setenv("CROSSVIEW_LAB_ACTIVE", "1", 1) != 0 ||
        setenv("LD_PRELOAD", library_path, 1) != 0) {
        perror("setenv");
        _exit(1);
    }

    if (ps_mode) {
        execlp("ps", "ps", "-eo", "pid,comm", (char *)NULL);
        perror("ps");
        _exit(127);
    }

    configured_unhide = getenv("UNHIDE_BIN");
    if (configured_unhide != NULL && configured_unhide[0] != '\0') {
        execl(configured_unhide, "unhide", "sys", (char *)NULL);
        perror(configured_unhide);
        _exit(127);
    }

    for (i = 0; unhide_candidates[i] != NULL; ++i) {
        execl(unhide_candidates[i], "unhide", "sys", (char *)NULL);
    }

    execlp("unhide", "unhide", "sys", (char *)NULL);
    perror("unhide (instaliraj paket unhide)");
    _exit(127);
}

static int read_detector_output(int output_fd, pid_t target_pid)
{
    char marker[96];
    char line[1024];
    size_t marker_length;
    int detected = 0;
    FILE *stream = fdopen(output_fd, "r");

    if (stream == NULL) {
        perror("fdopen");
        close(output_fd);
        return -1;
    }

    snprintf(marker, sizeof(marker), "Found HIDDEN PID: %ld",
             (long)target_pid);
    marker_length = strlen(marker);

    while (fgets(line, sizeof(line), stream) != NULL) {
        char *match;
        fputs(line, stdout);

        match = strstr(line, marker);
        if (match != NULL) {
            char following = match[marker_length];
            if (following == '\0' || following == '\n' ||
                following == '\r' || following == ' ' || following == '\t') {
                detected = 1;
            }
        }
    }

    fclose(stream);
    return detected;
}

static int wait_for_status(pid_t pid)
{
    int status;
    pid_t result;

    do {
        result = waitpid(pid, &status, 0);
    } while (result < 0 && errno == EINTR);

    if (result < 0) {
        perror("waitpid");
        return -1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return -1;
}

static int artifact_is_directly_readable(void)
{
    char content[64];
    FILE *artifact = fopen(LAB_FILE, "r");

    if (artifact == NULL) {
        return 0;
    }
    if (fgets(content, sizeof(content), artifact) == NULL) {
        content[0] = '\0';
    }
    fclose(artifact);
    return strcmp(content, LAB_CONTENT) == 0;
}

static int run_file_test(void)
{
    int output_pipe[2];
    pid_t child;
    FILE *stream;
    FILE *artifact;
    char line[1024];
    int listed = 0;
    int status;
    int direct;
    int removed;

    artifact = fopen(LAB_FILE, "wx");
    if (artifact == NULL) {
        fprintf(stderr, "Ne mogu stvoriti %s; ukloni stari laboratorijski "
                        "artefakt ako postoji.\n", LAB_FILE);
        return 1;
    }
    if (fputs(LAB_CONTENT, artifact) < 0) {
        fprintf(stderr, "Ne mogu zapisati %s.\n", LAB_FILE);
        fclose(artifact);
        unlink(LAB_FILE);
        return 1;
    }
    if (fclose(artifact) != 0) {
        fprintf(stderr, "Ne mogu zatvoriti %s.\n", LAB_FILE);
        unlink(LAB_FILE);
        return 1;
    }

    if (pipe(output_pipe) != 0) {
        perror("pipe");
        unlink(LAB_FILE);
        return 1;
    }

    child = fork();
    if (child < 0) {
        perror("fork");
        close(output_pipe[0]);
        close(output_pipe[1]);
        unlink(LAB_FILE);
        return 1;
    }

    if (child == 0) {
        close(output_pipe[0]);
        if (dup2(output_pipe[1], STDOUT_FILENO) < 0 ||
            dup2(output_pipe[1], STDERR_FILENO) < 0) {
            _exit(1);
        }
        close(output_pipe[1]);

        if (setenv("CROSSVIEW_LAB_ACTIVE", "1", 1) != 0 ||
            setenv("LD_PRELOAD", library_path, 1) != 0) {
            _exit(1);
        }
        execlp("ls", "ls", "-1", "--color=never", (char *)NULL);
        perror("ls");
        _exit(127);
    }

    close(output_pipe[1]);
    stream = fdopen(output_pipe[0], "r");
    if (stream == NULL) {
        close(output_pipe[0]);
        wait_for_status(child);
        unlink(LAB_FILE);
        return 1;
    }

    while (fgets(line, sizeof(line), stream) != NULL) {
        fputs(line, stdout);
        line[strcspn(line, "\r\n")] = '\0';
        if (strcmp(line, LAB_FILE) == 0) {
            listed = 1;
        }
    }
    fclose(stream);

    status = wait_for_status(child);
    direct = artifact_is_directly_readable();
    removed = unlink(LAB_FILE) == 0;

    printf("Datoteka vidljiva u filtriranom ls prikazu: %s\n",
           listed ? "DA" : "NE");
    printf("Izravan open() prije brisanja: %s\n", direct ? "uspjesan" : "neuspjesan");
    printf("Artefakt uklonjen nakon testa: %s\n", removed ? "DA" : "NE");

    if (!listed && direct && removed && status == 0) {
        puts("USPJEH: datoteka je skrivena iz popisa, ali je i dalje postojala.");
        return 0;
    }

    fprintf(stderr, "Test skrivanja datoteke nije potvrdjen (ls status %d).\n",
            status);
    return 1;
}

static void stop_target(pid_t target_pid)
{
    if (kill(target_pid, SIGTERM) != 0 && errno != ESRCH) {
        perror("kill");
    }
    while (waitpid(target_pid, NULL, 0) < 0 && errno == EINTR) {
        /* Ponovi prekinuti wait. */
    }
}

int main(int argc, char **argv)
{
    int ps_mode = argc == 2 && strcmp(argv[1], "ps") == 0;
    int file_mode = argc == 2 && strcmp(argv[1], "file") == 0;
    pid_t target_pid;
    pid_t detector_pid;
    int detector_status;
    int detector_pipe[2] = {-1, -1};
    int detected = 0;

    if (argc > 2 || (argc == 2 && !ps_mode && !file_mode)) {
        fprintf(stderr, "Uporaba: %s [ps|file]\n", argv[0]);
        return 2;
    }
    if (!ps_mode && !file_mode && geteuid() != 0) {
        fprintf(stderr, "Unhide zahtijeva root: pokreni sudo ./%s\n",
                "crossview_lab");
        return 2;
    }
    if (realpath("./crossview_filter.so", library_path) == NULL) {
        fprintf(stderr, "Pokreni iz direktorija projekta; nedostaje "
                        "./crossview_filter.so\n");
        return 2;
    }

    if (file_mode) {
        return run_file_test();
    }

    if (start_target(&target_pid) != 0) {
        return 1;
    }

    printf("Laboratorijski PID: %ld\n", (long)target_pid);
    printf("Izravni neovisni pristup: cat /proc/%ld/comm\n", (long)target_pid);
    fflush(stdout);

    if (!ps_mode && pipe(detector_pipe) != 0) {
        perror("pipe detektora");
        stop_target(target_pid);
        return 1;
    }

    detector_pid = start_detector(ps_mode, ps_mode ? -1 : detector_pipe[1]);
    if (detector_pid < 0) {
        perror("fork detektora");
        if (!ps_mode) {
            close(detector_pipe[0]);
            close(detector_pipe[1]);
        }
        stop_target(target_pid);
        return 1;
    }

    if (ps_mode) {
        detector_status = wait_for_status(detector_pid);
        stop_target(target_pid);
        puts("Filtrirani ps zavrsio; laboratorijski PID ne smije biti u ispisu.");
        return detector_status == 0 ? 0 : 1;
    }

    close(detector_pipe[1]);
    detected = read_detector_output(detector_pipe[0], target_pid);
    detector_status = wait_for_status(detector_pid);
    stop_target(target_pid);

    if (detected == 1) {
        puts("USPJEH: Unhide je prijavio upravo laboratorijski PID.");
        if (detector_status != 1) {
            printf("Napomena: Unhideov izlazni status je %d, ali PID je "
                   "izricito prijavljen.\n", detector_status);
        }
        return 0;
    }

    fprintf(stderr,
            "Unhide nije prijavio laboratorijski PID "
            "(izlazni status %d). Laboratorijski proces je uklonjen.\n",
            detector_status);
    return 1;
}
