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

    printf("%s [PID %d] хочет читать...\n", name, getpid());
    struct sembuf enter[2] = { { WW, 0, IPC_NOWAIT }, { AR, +1, SEM_UNDO } };
    if (semop(semid, enter, 2) == -1) {
        printf("%s [PID %d] ждёт, пока Писатели допишут...\n", name, getpid());
        enter[0].sem_flg = 0;
        semop(semid, enter, 2);
    }

    printf("%s [PID %d] читает файл (читателей сейчас: %d):\n",
           name, getpid(), semctl(semid, AR, GETVAL));
    FILE *f = fopen(RW_FILE, "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof line, f)) {
            printf("    | %s", line);
            usleep(200000);
        }
        fclose(f);
    } else
        printf("    (файл пока пуст)\n");

    struct sembuf leave = { AR, -1, SEM_UNDO };
    semop(semid, &leave, 1);
    printf("%s [PID %d] закончил чтение.\n", name, getpid());
    return 0;
}
