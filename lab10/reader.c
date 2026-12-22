#include <stdlib.h>
#include <libgen.h>
#include "rw_common.h"

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    int delay = (argc > 1) ? atoi(argv[1]) : 0;
    const char *name = basename(argv[0]);

    int semid = rw_sem_get();
    if (semid == -1) { perror("semget"); return 1; }

    usleep((useconds_t)delay * 1000);

    FILE *f = fopen(RW_FILE, "r");
    if (!f) {
        printf("%s [PID %d]: файл пока пуст\n", name, getpid());
        return 0;
    }
    setvbuf(f, NULL, _IONBF, 0);

    printf("%s [PID %d] читает файл:\n", name, getpid());
    char line[256];
    for (;;) {
        struct sembuf enter[2] = { { WW, 0, IPC_NOWAIT }, { AR, +1, SEM_UNDO } };
        if (semop(semid, enter, 2) == -1) {
            printf("%s [PID %d] ждёт, пока Писатель допишет...\n", name, getpid());
            enter[0].sem_flg = 0;
            semop(semid, enter, 2);
        }

        char *ok = fgets(line, sizeof line, f);
        int readers = semctl(semid, AR, GETVAL);

        struct sembuf leave = { AR, -1, SEM_UNDO };
        semop(semid, &leave, 1);

        if (!ok) break;
        printf("    | (читателей: %d) %s", readers, line);
        usleep(100000);
    }
    fclose(f);
    printf("%s [PID %d] закончил чтение.\n", name, getpid());
    return 0;
}
