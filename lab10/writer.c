#include <stdlib.h>
#include <string.h>
#include <libgen.h>
#include <fcntl.h>
#include "rw_common.h"

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc < 3) {
        fprintf(stderr, "Использование: %s <строка> <N> [период_мс]\n", argv[0]);
        return 1;
    }
    const char *name = basename(argv[0]);
    int n      = atoi(argv[2]);
    int period = (argc > 3) ? atoi(argv[3]) : 500;

    int semid = rw_sem_get();
    if (semid == -1) { perror("semget"); return 1; }

    int fd = open(RW_FILE, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd == -1) { perror(RW_FILE); return 1; }

    struct sembuf want = { WW, +1, SEM_UNDO };
    semop(semid, &want, 1);

    for (int k = 1; k <= n; k++) {
        struct sembuf enter[2] = { { WL, -1, SEM_UNDO }, { AR, 0, 0 } };
        semop(semid, enter, 2);

        char line[256];
        int len = snprintf(line, sizeof line, "%s [PID %d]: %s (%d/%d)\n",
                           name, getpid(), argv[1], k, n);
        write(fd, line, len);
        printf("%s [PID %d] записал: %s (%d/%d)\n", name, getpid(), argv[1], k, n);
        usleep(300000);

        struct sembuf leave = { WL, +1, SEM_UNDO };
        semop(semid, &leave, 1);

        usleep((useconds_t)period * 1000);
    }
    struct sembuf done = { WW, -1, SEM_UNDO };
    semop(semid, &done, 1);
    close(fd);
    printf("%s [PID %d] закончил: %d записей.\n", name, getpid(), n);
    return 0;
}
