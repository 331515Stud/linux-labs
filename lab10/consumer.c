/*
 * Лабораторная работа №10, задание 1. Потребитель.
 *
 * Запуск: ./consumer [задержка_мс]
 *
 * Берёт символы из разделяемого циклического буфера по одному и выводит
 * на экран. Если буфер пуст, пассивно ждёт на семафоре SEM_FULL.
 * Завершается, когда буфер пуст и Поставщик закончил работу; после этого
 * удаляет семафоры и разделяемую память.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/shm.h>
#include "pc_common.h"

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    int delay = (argc > 1) ? atoi(argv[1]) : 100;

    /* Ждём, пока Поставщик выделит буфер */
    int shmid;
    while ((shmid = shmget(SHM_KEY, sizeof(struct ring), 0600)) == -1) {
        printf("[Потребитель] Буфера ещё нет, жду Поставщика...\n");
        sleep(1);
    }
    int semid = semget(SEM_KEY, 3, 0600);
    if (semid == -1) { perror("semget"); return 1; }
    struct ring *r = shmat(shmid, NULL, 0);

    printf("[Потребитель] PID=%d. Читаю:\n", getpid());

    long total = 0;
    for (;;) {
        P(semid, SEM_FULL);          /* ждём хотя бы один символ (или сигнал конца) */
        P(semid, SEM_MUTEX);
        if (r->done && r->in == r->out) {   /* буфер пуст и Поставщик закончил */
            V(semid, SEM_MUTEX);
            break;
        }
        char c = r->buf[r->out];
        r->out = (r->out + 1) % BUF_SIZE;
        V(semid, SEM_MUTEX);
        V(semid, SEM_EMPTY);         /* освободилась ячейка */
        putchar(c);
        total++;
        usleep((useconds_t)delay * 1000);
    }

    printf("\n[Потребитель] Получено символов: %ld. Поставщик закончил, буфер пуст.\n", total);

    /* Удаляем ресурсы IPC */
    shmdt(r);
    shmctl(shmid, IPC_RMID, NULL);
    semctl(semid, 0, IPC_RMID);
    printf("[Потребитель] Семафоры и разделяемая память удалены.\n");
    return 0;
}
