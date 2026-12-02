/*
 * Лабораторная работа №9, задание 3. Первая программа.
 *
 * Запуск: ./shm_sender [числа...]   (без аргументов — 10 случайных чисел)
 *
 * Через первую разделяемую область передаёт массив второй программе,
 * через вторую получает массив, где каждый элемент уменьшен на 1.
 * Синхронизация — общая переменная ready в разделяемой памяти.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include "shm_common.h"

static struct area *attach(int key, int *id)
{
    /* IPC_CREAT: какая программа стартует первой, та и создаёт область */
    *id = shmget(key, sizeof(struct area), IPC_CREAT | 0600);
    if (*id == -1) { perror("shmget"); exit(1); }
    struct area *a = shmat(*id, NULL, 0);
    if (a == (void *)-1) { perror("shmat"); exit(1); }
    return a;
}

static void print(const char *title, const struct area *a)
{
    printf("%s", title);
    for (int i = 0; i < a->n; i++) printf(" %d", a->data[i]);
    printf("\n");
}

int main(int argc, char *argv[])
{
    int id1, id2;
    struct area *fwd  = attach(KEY_FORWARD, &id1);
    struct area *back = attach(KEY_BACK, &id2);
    printf("[Программа 1] PID=%d, области id=%d и id=%d\n", getpid(), id1, id2);

    STORE(back->ready, 0);              /* ответа пока нет */

    /* Готовим массив */
    if (argc > 1) {
        fwd->n = (argc - 1 > MAXN) ? MAXN : argc - 1;
        for (int i = 0; i < fwd->n; i++) fwd->data[i] = atoi(argv[i + 1]);
    } else {
        srand((unsigned)time(NULL));
        fwd->n = 10;
        for (int i = 0; i < fwd->n; i++) fwd->data[i] = rand() % 100;
    }
    print("[Программа 1] Отправляю:", fwd);

    /* Сначала данные, потом флаг: барьер в STORE гарантирует этот порядок */
    STORE(fwd->ready, 1);

    printf("[Программа 1] Жду ответ от программы 2...\n");
    while (LOAD(back->ready) != 1)
        usleep(10000);

    print("[Программа 1] Получила обратно:", back);
    STORE(back->ready, 0);

    /* Отсоединяем и удаляем обе области */
    shmdt(fwd);
    shmdt(back);
    shmctl(id1, IPC_RMID, NULL);
    shmctl(id2, IPC_RMID, NULL);
    printf("[Программа 1] Разделяемые области удалены.\n");
    return 0;
}
