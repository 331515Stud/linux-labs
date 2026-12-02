/*
 * Лабораторная работа №9, задание 3. Вторая программа.
 *
 * Запуск: ./shm_receiver
 *
 * Ждёт массив в первой разделяемой области, выводит его, уменьшает каждый
 * элемент на 1 и возвращает через вторую область.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include "shm_common.h"

static struct area *attach(int key, int *id)
{
    *id = shmget(key, sizeof(struct area), IPC_CREAT | 0600);
    if (*id == -1) { perror("shmget"); exit(1); }
    struct area *a = shmat(*id, NULL, 0);
    if (a == (void *)-1) { perror("shmat"); exit(1); }
    return a;
}

int main(void)
{
    int id1, id2;
    struct area *fwd  = attach(KEY_FORWARD, &id1);
    struct area *back = attach(KEY_BACK, &id2);
    printf("[Программа 2] PID=%d, жду массив от программы 1...\n", getpid());

    while (LOAD(fwd->ready) != 1)        /* ждём, пока программа 1 запишет данные */
        usleep(10000);

    printf("[Программа 2] Получила:");
    for (int i = 0; i < fwd->n; i++) printf(" %d", fwd->data[i]);
    printf("\n");

    back->n = fwd->n;
    for (int i = 0; i < fwd->n; i++)
        back->data[i] = fwd->data[i] - 1;
    STORE(fwd->ready, 0);                /* данные из области 1 забраны */

    printf("[Программа 2] Отправляю обратно:");
    for (int i = 0; i < back->n; i++) printf(" %d", back->data[i]);
    printf("\n");
    STORE(back->ready, 1);               /* сигнализируем: ответ готов */

    shmdt(fwd);
    shmdt(back);
    printf("[Программа 2] Готово.\n");
    return 0;
}
