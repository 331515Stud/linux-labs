/*
 * Лабораторная работа №10, задание 2. Писатель.
 *
 * Запуск: ./writer <строка> <N> [период_мс]
 *
 * N раз дописывает строку в общий файл и выводит её на экран вместе с
 * именем программы. Пока Писатель пишет, никто другой к файлу не
 * обращается. Писатели имеют приоритет перед Читателями.
 */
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

    /* Файл открываем ОДИН раз до цикла. O_APPEND: каждая запись write()
       ядро само ставит в конец файла, даже если другие Писатели дописали
       в него, пока этот файл был открыт. */
    int fd = open(RW_FILE, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd == -1) { perror(RW_FILE); return 1; }

    for (int k = 1; k <= n; k++) {
        /* 1. Объявляем, что Писатель хочет писать: WW += 1.
              С этого момента новые Читатели не начнут чтение (приоритет). */
        struct sembuf want = { WW, +1, SEM_UNDO };
        semop(semid, &want, 1);

        /* 2. Одна атомарная операция над двумя простыми семафорами:
              захватить замок записи (WL -1) И дождаться, пока читающих нет (AR == 0).
              Процесс продолжится, только когда выполнимы обе команды сразу. */
        struct sembuf enter[2] = { { WL, -1, SEM_UNDO }, { AR, 0, 0 } };
        semop(semid, enter, 2);

        /* ---- критическая секция: пишем в файл ---- */
        char line[256];
        int len = snprintf(line, sizeof line, "%s [PID %d]: %s (%d/%d)\n",
                           name, getpid(), argv[1], k, n);
        write(fd, line, len);        /* системный вызов, без буфера stdio */
        printf("%s [PID %d] записал: %s (%d/%d)\n", name, getpid(), argv[1], k, n);
        usleep(300000);              /* запись «долгая», чтобы было видно ожидание */
        /* ---- конец критической секции ---- */

        /* 3. Освобождаем замок и снимаем заявку: WL += 1, WW -= 1 */
        struct sembuf leave[2] = { { WL, +1, SEM_UNDO }, { WW, -1, SEM_UNDO } };
        semop(semid, leave, 2);

        usleep((useconds_t)period * 1000);
    }
    close(fd);                       /* закрываем тоже один раз, после цикла */
    printf("%s [PID %d] закончил: %d записей.\n", name, getpid(), n);
    return 0;
}
