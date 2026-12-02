/*
 * Лабораторная работа №6, задание 3. Периодическая программа.
 *
 * Запуск:  ./periodic <период_сек> <количество_запусков>
 *
 * Интервальный таймер ITIMER_REAL каждые <период> секунд посылает SIGALRM.
 * По каждому сигналу программа порождает (fork) новый процесс, который
 * выводит свой PID, дату и время старта. Программа ждёт завершения потомка
 * и выводит время работы потомка и своё время работы.
 * Программа и её потомки не останавливаются по Ctrl+Z (SIGTSTP игнорируется).
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <sys/resource.h>

static volatile sig_atomic_t ticks = 0;     /* сколько раз сработал таймер */

static void on_alarm(int sig)
{
    (void)sig;
    ticks++;
}

/* Текущее время в секундах (монотонные часы — не зависят от перевода часов) */
static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static double tv_sec(struct timeval tv)
{
    return tv.tv_sec + tv.tv_usec / 1e6;
}

/* Работа потомка: напечатать PID и время старта, немного «поработать» */
static void child_work(int number)
{
    char stamp[64];
    struct timeval tv;
    gettimeofday(&tv, NULL);
    strftime(stamp, sizeof stamp, "%d.%m.%Y %H:%M:%S", localtime(&tv.tv_sec));
    printf("  [Потомок %d] PID=%d, PPID=%d, старт: %s.%03ld\n",
           number, getpid(), getppid(), stamp, (long)(tv.tv_usec / 1000));
    fflush(stdout);

    /* Немного вычислений, чтобы у потомка было ненулевое процессорное время */
    volatile double x = 0;
    for (long i = 0; i < 30000000L; i++)
        x += i * 0.5;

    _exit(0);
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Использование: %s <период_сек> <количество_запусков>\n", argv[0]);
        return 1;
    }
    double period = atof(argv[1]);
    int    count  = atoi(argv[2]);
    if (period <= 0 || count <= 0) {
        fprintf(stderr, "Период и количество должны быть > 0\n");
        return 1;
    }

    double t_start = now_sec();

    /* 1. Блокировка от Ctrl+Z: SIGTSTP игнорируется.
          Диспозиция SIG_IGN наследуется потомками при fork(). */
    signal(SIGTSTP, SIG_IGN);

    /* 2. Обработчик SIGALRM. SA_RESTART — чтобы waitpid не прерывался таймером */
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_alarm;
    sa.sa_flags = SA_RESTART;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGALRM, &sa, NULL);

    /* 3. Блокируем SIGALRM, чтобы не потерять сигнал между проверкой
          счётчика и засыпанием (ждать будем через sigsuspend) */
    sigset_t block, waitmask;
    sigemptyset(&block);
    sigaddset(&block, SIGALRM);
    sigprocmask(SIG_BLOCK, &block, &waitmask);   /* waitmask = старая маска */
    sigdelset(&waitmask, SIGALRM);

    /* 4. Запуск интервального таймера */
    struct itimerval it;
    it.it_value.tv_sec     = (time_t)period;                         /* первый сигнал */
    it.it_value.tv_usec    = (suseconds_t)((period - (time_t)period) * 1e6);
    it.it_interval         = it.it_value;                            /* период */
    setitimer(ITIMER_REAL, &it, NULL);

    printf("Родитель PID=%d. Период %.2f с, запусков: %d. Ctrl+Z игнорируется.\n",
           getpid(), period, count);
    fflush(stdout);

    for (int n = 1; n <= count; n++) {
        /* Пассивно ждём очередной сигнал таймера */
        while (ticks < n)
            sigsuspend(&waitmask);

        double t_fork = now_sec();
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            break;
        }
        if (pid == 0) {
            sigprocmask(SIG_SETMASK, &waitmask, NULL);
            child_work(n);
        }

        /* wait4 возвращает ещё и расход ресурсов потомка (rusage) */
        int status;
        struct rusage ru;
        while (wait4(pid, &status, 0, &ru) == -1 && errno == EINTR)
            ;
        double t_end = now_sec();

        printf("  [Родитель] потомок %d (PID=%d) завершён: работал %.3f с "
               "(user %.3f с, sys %.3f с)\n",
               n, pid, t_end - t_fork, tv_sec(ru.ru_utime), tv_sec(ru.ru_stime));
        printf("  [Родитель] время работы программы с момента запуска: %.3f с\n",
               t_end - t_start);
        fflush(stdout);
    }

    /* Останавливаем таймер */
    memset(&it, 0, sizeof it);
    setitimer(ITIMER_REAL, &it, NULL);

    struct rusage self, kids;
    getrusage(RUSAGE_SELF, &self);
    getrusage(RUSAGE_CHILDREN, &kids);
    printf("Итого: программа работала %.3f с (CPU user %.3f, sys %.3f); "
           "все потомки: CPU user %.3f, sys %.3f\n",
           now_sec() - t_start,
           tv_sec(self.ru_utime), tv_sec(self.ru_stime),
           tv_sec(kids.ru_utime), tv_sec(kids.ru_stime));
    return 0;
}
