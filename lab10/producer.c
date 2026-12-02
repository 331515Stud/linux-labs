/*
 * Лабораторная работа №10, задание 1. Поставщик.
 *
 * Запуск: ./producer <файл> [задержка_мс]
 *
 * Выделяет множественный семафор (3 простых) и разделяемый циклический
 * буфер, читает файл по одному символу и кладёт символы в буфер.
 * Если буфер полон, пассивно ждёт на семафоре SEM_EMPTY.
 * Завершается, когда прочитан последний символ и Потребитель его забрал.
 */
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <sys/shm.h>
#include "pc_common.h"

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc < 2) {
        fprintf(stderr, "Использование: %s <файл> [задержка_мс]\n", argv[0]);
        return 1;
    }
    int delay = (argc > 2) ? atoi(argv[2]) : 100;

    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 1; }

    /* 1. Создаём множественный семафор из 3 простых */
    int semid = semget(SEM_KEY, 3, IPC_CREAT | IPC_EXCL | 0600);
    if (semid == -1) {
        if (errno == EEXIST)
            fprintf(stderr, "Семафор уже существует. Удалите старый: make clean-ipc\n");
        else
            perror("semget");
        return 1;
    }
    /* Начальные значения: EMPTY = BUF_SIZE, FULL = 0, MUTEX = 1 */
    unsigned short init[3] = { BUF_SIZE, 0, 1 };
    union semun arg = { .array = init };
    semctl(semid, 0, SETALL, arg);

    /* 2. Создаём разделяемый буфер (после инициализации семафоров:
          Потребитель ждёт появления буфера, значит семафоры уже готовы) */
    int shmid = shmget(SHM_KEY, sizeof(struct ring), IPC_CREAT | IPC_EXCL | 0600);
    if (shmid == -1) { perror("shmget"); semctl(semid, 0, IPC_RMID); return 1; }
    struct ring *r = shmat(shmid, NULL, 0);
    r->in = r->out = r->done = 0;

    printf("[Поставщик] PID=%d, буфер на %d символов. Пишу:\n", getpid(), BUF_SIZE);

    int c;
    long total = 0;
    while ((c = fgetc(f)) != EOF) {
        P(semid, SEM_EMPTY);        /* ждём свободную ячейку (если буфер полон — спим) */
        P(semid, SEM_MUTEX);        /* монопольный доступ к буферу */
        r->buf[r->in] = (char)c;
        r->in = (r->in + 1) % BUF_SIZE;
        V(semid, SEM_MUTEX);
        V(semid, SEM_FULL);         /* стало на один занятый символ больше */
        putchar(c);
        total++;
        usleep((useconds_t)delay * 1000);
    }
    fclose(f);

    /* 3. Убеждаемся, что Потребитель прочитал всё: ждём, пока все BUF_SIZE
          ячеек станут свободными. Операция -BUF_SIZE блокирует процесс,
          пока значение семафора меньше BUF_SIZE. */
    printf("\n[Поставщик] Файл прочитан (%ld символов), жду, пока Потребитель всё заберёт...\n", total);
    sem_change(semid, SEM_EMPTY, -BUF_SIZE);
    sem_change(semid, SEM_EMPTY, +BUF_SIZE);

    /* 4. Сообщаем о завершении и будим Потребителя, если он ждёт на FULL */
    P(semid, SEM_MUTEX);
    r->done = 1;
    V(semid, SEM_MUTEX);
    V(semid, SEM_FULL);

    shmdt(r);
    printf("[Поставщик] Потребитель прочитал последний символ. Завершаю работу.\n");
    return 0;
}
