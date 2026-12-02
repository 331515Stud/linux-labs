/*
 * Лабораторная работа №10, задание 3. Читатель.
 *
 * Запуск: ./reader [задержка_перед_чтением_мс]
 *
 * Читает весь общий файл и выводит его на экран, после чего завершается.
 * Несколько Читателей могут читать одновременно, если нет Писателей,
 * которые пишут или ждут записи.
 */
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

    /* Вход: дождаться, пока нет Писателей (WW == 0), и сразу же
       увеличить число читающих (AR += 1) — атомарно, одной операцией */
    printf("%s [PID %d] хочет читать...\n", name, getpid());
    struct sembuf enter[2] = { { WW, 0, 0 }, { AR, +1, SEM_UNDO } };
    semop(semid, enter, 2);

    /* ---- чтение (могут читать несколько Читателей одновременно) ---- */
    printf("%s [PID %d] читает файл (читателей сейчас: %d):\n",
           name, getpid(), semctl(semid, AR, GETVAL));
    FILE *f = fopen(RW_FILE, "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof line, f)) {
            printf("    | %s", line);
            usleep(100000);
        }
        fclose(f);
    } else
        printf("    (файл пока пуст)\n");

    /* Выход: AR -= 1 */
    struct sembuf leave = { AR, -1, SEM_UNDO };
    semop(semid, &leave, 1);
    printf("%s [PID %d] закончил чтение.\n", name, getpid());
    return 0;
}
