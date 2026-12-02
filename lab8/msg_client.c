/*
 * Лабораторная работа №8, задание 1. Вторая программа.
 *
 * Запуск: ./msg_client <новое_время_ожидания_сек>
 *
 * Работает, только если первая программа запущена (очередь существует).
 * Посылает в очередь новое время ожидания для первой программы.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include "msg_common.h"

int main(int argc, char *argv[])
{
    if (argc != 2 || atoi(argv[1]) <= 0) {
        fprintf(stderr, "Использование: %s <время_ожидания_сек>\n", argv[0]);
        return 1;
    }

    /* Без IPC_CREAT msgget только ищет существующую очередь.
       Если её нет, первая программа не работает, и мы выходим. */
    int qid = msgget(QUEUE_KEY, 0);
    if (qid == -1) {
        printf("[Клиент] Первая программа не запущена (очереди нет). Завершаю работу.\n");
        return 1;
    }

    struct timeout_msg m = { .mtype = MSG_TIMEOUT,
                             .seconds = atoi(argv[1]),
                             .sender = getpid() };
    if (msgsnd(qid, &m, TIMEOUT_MSG_SIZE, 0) == -1) {
        perror("msgsnd");
        return 1;
    }
    printf("[Клиент] PID=%d: отправлено новое время ожидания %d с в очередь id=%d\n",
           getpid(), m.seconds, qid);
    return 0;
}
