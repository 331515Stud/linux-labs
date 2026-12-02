/*
 * Лабораторная работа №7, задание 2. Программа потомка.
 *
 * Запуск (через exec): char_reader <номер 1|2> <fd_чтения> <выходной_файл> <PID_партнёра|0>
 *
 * Потомки по очереди читают из канала по одному символу.
 *   Потомок 1 ждёт SIGUSR1 («твоя очередь»), читает символ, пишет его
 *   в свой файл и посылает SIGUSR2 потомку 2.
 *   Потомок 2 ждёт SIGUSR2, читает символ и посылает SIGUSR1 потомку 1.
 * Так потомку 1 достаются символы 1, 3, 5, ..., а потомку 2 — 2, 4, 6, ...
 * SIGQUIT от родителя означает «в канал больше ничего не будет записано».
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

static volatile sig_atomic_t my_turn = 0;     /* пришёл сигнал «твоя очередь» */
static volatile sig_atomic_t partner = 0;     /* PID партнёра */
static volatile sig_atomic_t writer_done = 0; /* пришёл SIGQUIT */

static void on_turn(int sig, siginfo_t *si, void *ctx)
{
    (void)sig; (void)ctx;
    my_turn = 1;
    if (partner == 0)
        partner = si->si_pid;   /* запоминаем, кто прислал сигнал */
}

static void on_quit(int sig)
{
    (void)sig;
    writer_done = 1;
}

int main(int argc, char *argv[])
{
    if (argc != 5) {
        fprintf(stderr, "Использование: %s <1|2> <fd> <файл> <pid_партнёра>\n", argv[0]);
        return 1;
    }
    int me       = atoi(argv[1]);
    int rfd      = atoi(argv[2]);
    partner      = atoi(argv[4]);
    int my_sig   = (me == 1) ? SIGUSR1 : SIGUSR2;   /* сигнал «моя очередь» */
    int next_sig = (me == 1) ? SIGUSR2 : SIGUSR1;   /* сигнал «очередь партнёра» */

    FILE *out = fopen(argv[3], "w");
    if (!out) { perror(argv[3]); return 1; }

    /* Чтение из канала делаем неблокирующим: если данных временно нет,
       read() вернёт -1/EAGAIN, а не зависнет навсегда. */
    fcntl(rfd, F_SETFL, fcntl(rfd, F_GETFL) | O_NONBLOCK);

    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_turn;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    sigaction(my_sig, &sa, NULL);

    struct sigaction sq;
    memset(&sq, 0, sizeof sq);
    sq.sa_handler = on_quit;
    sigemptyset(&sq.sa_mask);
    sigaction(SIGQUIT, &sq, NULL);

    /* SIGQUIT можно получать в любой момент — разблокируем его.
       Сигнал очереди оставляем заблокированным и ждём его через sigsuspend. */
    sigset_t q;
    sigemptyset(&q);
    sigaddset(&q, SIGQUIT);
    sigprocmask(SIG_UNBLOCK, &q, NULL);

    sigset_t waitmask;
    sigprocmask(SIG_BLOCK, NULL, &waitmask);
    sigdelset(&waitmask, my_sig);

    /* Потомок 2 стартует последним и даёт первый ход потомку 1 */
    if (me == 2)
        kill(partner, SIGUSR1);

    long count = 0;
    for (;;) {
        while (!my_turn)
            sigsuspend(&waitmask);        /* пассивное ожидание своей очереди */
        my_turn = 0;

        char c;
        ssize_t n;
        for (;;) {
            int done = writer_done;       /* читаем флаг ДО попытки чтения */
            n = read(rfd, &c, 1);
            if (n == 1) break;            /* символ получен */
            if (done) break;              /* запись закончена и канал пуст */
            usleep(1000);                 /* данных пока нет — подождём */
        }

        if (n == 1) {
            fputc(c, out);
            count++;
            kill(partner, next_sig);      /* передаём ход партнёру */
        } else {
            kill(partner, next_sig);      /* пусть партнёр тоже увидит конец */
            break;
        }
    }

    fclose(out);
    close(rfd);
    fprintf(stderr, "  [char_reader %d, PID=%d] символов записано в %s: %ld\n",
            me, getpid(), argv[3], count);
    return 0;
}
