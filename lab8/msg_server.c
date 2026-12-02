/*
 * Лабораторная работа №8, задание 1. Первая программа.
 *
 * Запуск: ./msg_server <время_ожидания_сек>
 *
 * Создаёт очередь сообщений и ждёт сообщение от второй программы заданное
 * время. Если сообщение пришло, то в нём новое время ожидания, и программа
 * ждёт снова. Если за отведённое время ничего не пришло, программа
 * уничтожает очередь и завершается.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include "msg_common.h"

static void on_alarm(int sig) { (void)sig; }   /* нужен только чтобы прервать msgrcv */

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc != 2 || atoi(argv[1]) <= 0) {
        fprintf(stderr, "Использование: %s <время_ожидания_сек>\n", argv[0]);
        return 1;
    }
    int timeout = atoi(argv[1]);

    /* IPC_CREAT | IPC_EXCL — создать очередь; ошибка, если она уже есть
       (значит, первая программа уже запущена). 0600 — чтение и запись владельцу */
    int qid = msgget(QUEUE_KEY, IPC_CREAT | IPC_EXCL | 0600);
    if (qid == -1) {
        if (errno == EEXIST)
            fprintf(stderr, "Очередь уже существует: первая программа уже запущена?\n"
                            "Если нет, удалите очередь: ipcrm -Q 0x%X\n", QUEUE_KEY);
        else
            perror("msgget");
        return 1;
    }
    printf("[Сервер] PID=%d, очередь создана, id=%d\n", getpid(), qid);

    /* SIGALRM без SA_RESTART: когда будильник сработает, msgrcv прервётся
       и вернёт -1 с errno = EINTR. Так реализуется ожидание с тайм-аутом. */
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_alarm;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGALRM, &sa, NULL);

    struct timeout_msg m;
    for (;;) {
        printf("[Сервер] Жду сообщение %d с...\n", timeout);
        alarm((unsigned)timeout);
        ssize_t r = msgrcv(qid, &m, TIMEOUT_MSG_SIZE, MSG_TIMEOUT, 0);
        alarm(0);                              /* отменяем будильник */

        if (r == -1) {
            if (errno == EINTR) {
                printf("[Сервер] За %d с сообщений не было. Завершаю работу.\n", timeout);
                break;
            }
            perror("msgrcv");
            break;
        }
        printf("[Сервер] Получено сообщение от PID=%d: новое время ожидания %d с\n",
               m.sender, m.seconds);
        timeout = m.seconds;
    }

    /* Уничтожаем очередь */
    msgctl(qid, IPC_RMID, NULL);
    printf("[Сервер] Очередь уничтожена.\n");
    return 0;
}
