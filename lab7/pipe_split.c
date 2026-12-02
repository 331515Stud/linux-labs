/*
 * Лабораторная работа №7, задание 2. Программа-родитель.
 *
 * Запуск: ./pipe_split <вход> <выход_нечётные> <выход_чётные>
 *
 * Родитель построчно пишет входной файл в канал. Два потомка (программа
 * ./char_reader) поочерёдно читают из канала по одному символу:
 * первый — нечётные символы, второй — чётные. Очередь передаётся
 * напрямую между потомками сигналами SIGUSR1/SIGUSR2.
 * По окончании записи родитель посылает потомкам SIGQUIT, ждёт их
 * завершения и закрывает канал.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IOLBF, 0);   /* построчная буферизация вывода */
    if (argc != 4) {
        fprintf(stderr, "Использование: %s <вход> <выход_нечётные> <выход_чётные>\n", argv[0]);
        return 1;
    }
    FILE *in = fopen(argv[1], "r");
    if (!in) { perror(argv[1]); return 1; }

    int fd[2];
    if (pipe(fd) == -1) { perror("pipe"); return 1; }

    /* Блокируем SIGUSR1, SIGUSR2, SIGQUIT ДО порождения потомков.
       Маска наследуется через fork() и сохраняется через exec(), поэтому
       сигнал, пришедший потомку раньше, чем он установит обработчик,
       не убьёт его, а будет ждать (pending), пока потомок не готов. */
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGUSR1);
    sigaddset(&set, SIGUSR2);
    sigaddset(&set, SIGQUIT);
    sigprocmask(SIG_BLOCK, &set, NULL);

    char fdstr[16];
    snprintf(fdstr, sizeof fdstr, "%d", fd[0]);

    /* Потомок 1: нечётные символы. Ему не нужен PID партнёра —
       он узнает его из первого сигнала (siginfo.si_pid). */
    pid_t p1 = fork();
    if (p1 == 0) {
        close(fd[1]);
        execl("./char_reader", "char_reader", "1", fdstr, argv[2], "0", (char *)NULL);
        perror("execl"); _exit(127);
    }
    /* Потомок 2: чётные символы, получает PID первого потомка */
    char p1str[16];
    snprintf(p1str, sizeof p1str, "%d", p1);
    pid_t p2 = fork();
    if (p2 == 0) {
        close(fd[1]);
        execl("./char_reader", "char_reader", "2", fdstr, argv[3], p1str, (char *)NULL);
        perror("execl"); _exit(127);
    }
    printf("[Родитель] PID=%d, потомок1 PID=%d, потомок2 PID=%d\n", getpid(), p1, p2);

    /* Пишем файл в канал построчно */
    char line[1024];
    long total = 0;
    while (fgets(line, sizeof line, in)) {
        size_t len = strlen(line);
        write(fd[1], line, len);
        total += (long)len;
    }
    fclose(in);
    printf("[Родитель] В канал записано %ld байт. Посылаю SIGQUIT потомкам.\n", total);

    /* Оповещаем потомков об окончании записи */
    kill(p1, SIGQUIT);
    kill(p2, SIGQUIT);

    int st;
    waitpid(p1, &st, 0);
    printf("[Родитель] Потомок 1 завершился, код %d\n", WEXITSTATUS(st));
    waitpid(p2, &st, 0);
    printf("[Родитель] Потомок 2 завершился, код %d\n", WEXITSTATUS(st));

    /* Потомки завершились — закрываем канал */
    close(fd[0]);
    close(fd[1]);
    printf("[Родитель] Канал закрыт.\n");
    return 0;
}
