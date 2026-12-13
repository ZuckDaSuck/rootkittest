/*
 * Drzi skriveni proces i datoteku zivima dok ne pritisnes Ctrl+C.
 *
 * Program sebi postavi ime "hidden_proc" i stvori "hidden_file.txt", pa ceka.
 * Dok ceka, u drugom terminalu pokreni bilo koji cross-view detektor s ucitanim
 * hookom, npr.:
 *   sudo env LD_PRELOAD=$PWD/hider.so /putanja/do/rkd scan --dir "$PWD" --no-modules
 *   sudo env LD_PRELOAD=$PWD/hider.so unhide-linux proc
 * Na Ctrl+C program obrise datoteku i izadje. Ne treba root ni varijablu
 * okoline; sam proces nema hook u sebi.
 */

#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <unistd.h>

#define HIDDEN_PROC "hidden_proc"
#define HIDDEN_FILE "hidden_file.txt"
#define HIDDEN_CONTENT "Bezopasan marker za cross-view demo.\n"

static volatile sig_atomic_t stop_requested = 0;

static void on_signal(int signum)
{
    (void)signum;
    stop_requested = 1;
}

int main(void)
{
    struct sigaction sa;
    FILE *f;

    f = fopen(HIDDEN_FILE, "wx");
    if (f == NULL) {
        fprintf(stderr, "Ne mogu stvoriti %s; ukloni stari ako postoji.\n",
                HIDDEN_FILE);
        return 1;
    }
    if (fputs(HIDDEN_CONTENT, f) < 0 || fclose(f) != 0) {
        fprintf(stderr, "Ne mogu zapisati %s.\n", HIDDEN_FILE);
        unlink(HIDDEN_FILE);
        return 1;
    }

    if (prctl(PR_SET_NAME, HIDDEN_PROC) != 0) {
        perror("prctl");
        unlink(HIDDEN_FILE);
        return 1;
    }

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    printf("Skriveni proces je ziv. PID: %ld, comm: \"%s\"\n",
           (long)getpid(), HIDDEN_PROC);
    printf("Skrivena datoteka: %s\n\n", HIDDEN_FILE);
    printf("U DRUGOM terminalu pokreni detektor s ucitanim hookom, npr.:\n");
    printf("  sudo env LD_PRELOAD=\"$PWD/hider.so\" "
           "RKD_BIN scan --dir \"$PWD\" --no-modules\n");
    printf("  (zamijeni RKD_BIN putanjom do rkd; za unhide: "
           "... unhide-linux proc)\n\n");
    printf("Neovisna rucna provjera: cat /proc/%ld/comm\n", (long)getpid());
    printf("Za kraj pritisni Ctrl+C.\n");
    fflush(stdout);

    while (!stop_requested) {
        pause();
    }

    unlink(HIDDEN_FILE);
    puts("\nZavrseno; proces i datoteka uklonjeni.");
    return 0;
}